// ===========================================================================
// cxx14/container/list.hpp —— C++98 版 std::list（直接改造 GCC 6.4 libstdc++）
//
// 来源：third_party/gcc-6.4/include/c++/6/bits/stl_list.h（1964 行）
//       + bits/list.tcc（582 行），按本库「容器支撑层」约定改造：
//   * namespace std -> cxx14；关闭 C++11 ABI 分支（_GLIBCXX_USE_CXX11_ABI=0），
//     使用 C++98 兼容的 _List_node_base 布局（不缓存 size，size() 为 O(n)）；
//   * __gnu_cxx::__alloc_traits -> cxx14::__detail::__list_alloc_traits
//     （支撑层 allocator_traits + GCC 的 rebind/select_on_copy 兼容面）；
//   * 分支口径：按 __cplusplus == 201402L 求值 GCC 源中的每个 #if/#elif，
//     统一为 **C++14 选中分支**语义；C++11/14 分支用 cxx14 载体落地
//     （tag move、0~8 元定长 emplace、allocator_traits、aligned_storage 等），
//     C++98-only 回退与 C++17+ 分支跳过；initializer_list 不实现；
//     noexcept/constexpr/auto 等纯语法差异不模拟。逐分支裁定见
//     docs/cxx14差分-02-STL.md（44 处 __cplusplus 条件全覆盖）；
//   * 分配器 construct/destroy 改走 allocator_traits（C++17 已删成员不复刻）；
//   * C++14 的 move 构造/赋值/emplace 由「C++98 扩展」区提供：
//     move -> cxx14::tag<list> 重载；emplace -> 0~8 元定长重载
//     （cxx14::variadic::construct）；
//   * splice/sort/merge/reverse 的控制流、迭代器稳定性语义与 GCC 源码一致。
// ===========================================================================
//
// B 类边界（C++98 载体，必须按此使用才可移植）：
//   1) emplace 族变参上限 0~8 元（variadic::construct 定长展开），第 9 个
//      实参必须编译失败（负向用例固化）；超出请显式构造 value_type 再插入；
//   2) C++11 右值重载一律改为 cxx14::tag<T> 载体：调用点写 cxx14::move(x)
//      才会命中移动/载体重载，否则按 const T& 拷贝（运行时语义一致，无隐式
//      右值推导）；
//   3) 不提供 initializer_list 构造/插入、容器级 constexpr 求值（C 类）；
//      透明比较器查找需比较器自带 `is_transparent`（SFINAE，见有序关联容器）。
#ifndef CXX14_CONTAINER_LIST_HPP
#define CXX14_CONTAINER_LIST_HPP 1

#include <cstddef>
#include <new>

#include <cxx14/detail/platform/platform.hpp>
#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/variadic/variadic.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/detail/container/allocator.hpp>
#include <cxx14/detail/container/memory.hpp>
#include <cxx14/detail/container/iterator.hpp>
#include <cxx14/detail/container/algorithm.hpp>
#include <cxx14/detail/container/functional.hpp>

// GCC 词汇兼容宏（__try/__glibcxx_* 等；宿主非 libstdc++ 时自备）
#include <cxx14/container/detail/cxx98_vocab_include.hpp>

// GCC 异常宏（C++98 异常开启/关闭两种语义，与 libstdc++ exception_defines.h 一致）。
// 用 #ifndef __try 守卫：<exception> 的 exception_defines.h 会先定义同名宏
// （deque/vector 等容器头间接包含 <stdexcept>/<exception>），直接重定义会触发
// 双编译器 0 警告硬门禁；此处复用系统定义（语义相同）。
#ifndef __try
# if CXX14_COMPILER_HAS_EXCEPTIONS
#  define __try try
#  define __catch(X) catch (X)
#  define __throw_exception_again throw
# else
#  define __try if (true)
#  define __catch(X) if (false)
#  define __throw_exception_again
# endif
#endif

// ---- 本库补充：GCC 兼容设施（__true_type/__false_type、alloc_traits 包装、
//      __is_integer）。C++98 支撑层没有这些同名设施。 ----
namespace cxx14
{
typedef cxx14::true_type  __true_type;
typedef cxx14::false_type __false_type;

namespace __detail
{
template <typename _Alloc>
struct __list_alloc_traits
	: public cxx14::detail::container::allocator_traits<_Alloc>
{
	typedef cxx14::detail::container::allocator_traits<_Alloc> _Base;
	typedef typename _Base::pointer pointer;
	typedef typename _Base::const_pointer const_pointer;
	typedef typename _Base::size_type size_type;
	typedef typename _Base::difference_type difference_type;
	typedef typename _Base::value_type value_type;
	typedef value_type &reference;
	typedef const value_type &const_reference;

	template <typename _Up>
	struct rebind
	{
		typedef typename cxx14::detail::container::__alloc_rebind<_Alloc, _Up>::type other;
	};

	template <typename _Up>
	struct rebind_traits
	{
		typedef __list_alloc_traits<typename rebind<_Up>::other> other;
	};

	static _Alloc _S_select_on_copy(const _Alloc &__a)
	{
		return _Base::select_on_container_copy_construction(__a);
	}

	// C++14 _Alloc_traits::_S_on_swap 的等价钩子：POC-SW=true 时交换分配器
	// 实例（[container.requirements.general]；A-R5-ALLOC-002）。
	static void _S_on_swap(_Alloc &__one, _Alloc &__two)
	{
		::cxx14::detail::container::__alloc_on_swap(__one, __two);
	}

	// GCC 6.4 alloc_traits 的 C++11 判据访问面。本库分配器契约：
	// POC-CA/POC-SW 按分配器嵌套类型探测（未声明回退 false，见
	// detail/container/allocator.hpp）；POC-MA 恒 false（移动赋值按运行期
	// allocator 相等性分派），is_always_equal 用 is_empty 近似。
	static bool _S_propagate_on_copy_assign()
	{
		return _Base::propagate_on_container_copy_assignment::value;
	}

	static bool _S_propagate_on_move_assign()
	{
		return _Base::propagate_on_container_move_assignment::value;
	}

	static bool _S_always_equal() { return _Base::is_always_equal::value; }
};

template <typename _Tp>
struct __is_integer
{
	typedef cxx14::false_type __type;
};
#define CXX14_DETAIL_LIST_INTEGRAL(_Tp) \
	template <>                          \
	struct __is_integer<_Tp>             \
	{                                    \
		typedef cxx14::true_type __type; \
	};
CXX14_DETAIL_LIST_INTEGRAL(bool)
CXX14_DETAIL_LIST_INTEGRAL(char)
CXX14_DETAIL_LIST_INTEGRAL(signed char)
CXX14_DETAIL_LIST_INTEGRAL(unsigned char)
CXX14_DETAIL_LIST_INTEGRAL(wchar_t)
CXX14_DETAIL_LIST_INTEGRAL(short)
CXX14_DETAIL_LIST_INTEGRAL(unsigned short)
CXX14_DETAIL_LIST_INTEGRAL(int)
CXX14_DETAIL_LIST_INTEGRAL(unsigned int)
CXX14_DETAIL_LIST_INTEGRAL(long)
CXX14_DETAIL_LIST_INTEGRAL(unsigned long)
#undef CXX14_DETAIL_LIST_INTEGRAL
} // namespace __detail
} // namespace cxx14

// List implementation -*- C++ -*-

// Copyright (C) 2001-2016 Free Software Foundation, Inc.
//
// This file is part of the GNU ISO C++ Library.  This library is free
// software; you can redistribute it and/or modify it under the
// terms of the GNU General Public License as published by the
// Free Software Foundation; either version 3, or (at your option)
// any later version.

// This library is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.

// Under Section 7 of GPL version 3, you are granted additional
// permissions described in the GCC Runtime Library Exception, version
// 3.1, as published by the Free Software Foundation.

// You should have received a copy of the GNU General Public License and
// a copy of the GCC Runtime Library Exception along with this program;
// see the files COPYING3 and COPYING.RUNTIME respectively.  If not, see
// <http://www.gnu.org/licenses/>.

/*
 *
 * Copyright (c) 1994
 * Hewlett-Packard Company
 *
 * Permission to use, copy, modify, distribute and sell this software
 * and its documentation for any purpose is hereby granted without fee,
 * provided that the above copyright notice appear in all copies and
 * that both that copyright notice and this permission notice appear
 * in supporting documentation.  Hewlett-Packard Company makes no
 * representations about the suitability of this software for any
 * purpose.  It is provided "as is" without express or implied warranty.
 *
 *
 * Copyright (c) 1996,1997
 * Silicon Graphics Computer Systems, Inc.
 *
 * Permission to use, copy, modify, distribute and sell this software
 * and its documentation for any purpose is hereby granted without fee,
 * provided that the above copyright notice appear in all copies and
 * that both that copyright notice and this permission notice appear
 * in supporting documentation.  Silicon Graphics makes no
 * representations about the suitability of this software for any
 * purpose.  It is provided "as is" without express or implied warranty.
 */

/** @file bits/stl_list.h
 *  This is an internal header file, included by other library headers.
 *  Do not attempt to use it directly. @headername{list}
 */


// 源文件首部 #if __cplusplus >= 201103L 的 <initializer_list>/<bits/allocated_ptr.h>/
// <ext/aligned_buffer.h> 三个 include：本库不实现 initializer_list，allocated_ptr 由
// cxx14::variadic::construct + 异常回滚等价替代，aligned_buffer 由 cxx14::aligned_storage
// 替代，故该条件块整体跳过（见矩阵 #1）。

namespace cxx14
{
  namespace detail
  {
  namespace container
  {

  // tag<T> 移动载体的就地构造分派（C++14 T&& 入口的 C++98 载体）：
  //   * T 提供 tag<T> 移动构造 -> 直接以 tag 构造（真正转移）；
  //   * 否则（如 int 等标量/无 tag 构造类型）-> 以 tag 持有的对象拷贝构造，
  //     等价 C++14 的 T(std::move(x)) 对可拷贝类型退化为拷贝。
  template <typename _Alloc, typename _Tp>
  inline void
  __list_construct_tag_impl(_Alloc &__a, _Tp *__p,
			    const cxx14::tag<_Tp> &__x, cxx14::true_type)
  {
	allocator_traits<_Alloc>::construct(__a, __p, __x);
  }

  template <typename _Alloc, typename _Tp>
  inline void
  __list_construct_tag_impl(_Alloc &__a, _Tp *__p,
			    const cxx14::tag<_Tp> &__x, cxx14::false_type)
  {
	allocator_traits<_Alloc>::construct(__a, __p, __x.get());
  }

  template <typename _Alloc, typename _Tp>
  inline void
  __list_construct_tag(_Alloc &__a, _Tp *__p, const cxx14::tag<_Tp> &__x)
  {
	__list_construct_tag_impl(
		__a, __p, __x,
		cxx14::integral_constant<bool,
			cxx14::move_detail::has_tag_ctor<_Tp>::value != 0>());
  }

  } // namespace container
  } // namespace detail

  namespace __detail

  {


    // Supporting structures are split into common and templated
    // types; the latter publicly inherits from the former in an
    // effort to reduce code duplication.  This results in some
    // "needless" static_cast'ing later on, but it's all safe
    // downcasting.

    /// Common part of a node in the %list. 
    struct _List_node_base
    {
      _List_node_base* _M_next;
      _List_node_base* _M_prev;

      static void
      swap(_List_node_base& __x, _List_node_base& __y) ;

      void
      _M_transfer(_List_node_base* const __first,
		  _List_node_base* const __last) ;

      void
      _M_reverse() ;

      void
      _M_hook(_List_node_base* const __position) ;

      void
      _M_unhook() ;
    };


  } // namespace detail



  /// An actual node in the %list.
  template<typename _Tp>
    struct _List_node : public __detail::_List_node_base
    {
      // C++14 分支：__gnu_cxx::__aligned_membuf<_Tp> -> cxx14::aligned_storage
      // （与 forward_list.hpp 的 __aligned_buffer 替换一致：仅提供定长对齐存储，
      //  元素生命周期由 allocator_traits::construct/destroy 管理）。
      typedef typename cxx14::aligned_storage<
	sizeof(_Tp), cxx14::alignment_of<_Tp>::value>::type _Storage;
      _Storage _M_storage;
      _Tp*       _M_valptr()       { return reinterpret_cast<_Tp*>(&_M_storage); }
      _Tp const* _M_valptr() const { return reinterpret_cast<_Tp const*>(&_M_storage); }
    };

  /**
   *  @brief A list::iterator.
   *
   *  All the functions are op overloads.
  */
  template<typename _Tp>
    struct _List_iterator
    {
      typedef _List_iterator<_Tp>                _Self;
      typedef _List_node<_Tp>                    _Node;

      typedef ptrdiff_t                          difference_type;
      typedef cxx14::bidirectional_iterator_tag    iterator_category;
      typedef _Tp                                value_type;
      typedef _Tp*                               pointer;
      typedef _Tp&                               reference;

      _List_iterator() 
      : _M_node() { }

      explicit
      _List_iterator(__detail::_List_node_base* __x) 
      : _M_node(__x) { }

      _Self
      _M_const_cast() const 
      { return *this; }

      // Must downcast from _List_node_base to _List_node to get to value.
      reference
      operator*() const 
      { return *static_cast<_Node*>(_M_node)->_M_valptr(); }

      pointer
      operator->() const 
      { return static_cast<_Node*>(_M_node)->_M_valptr(); }

      _Self&
      operator++() 
      {
	_M_node = _M_node->_M_next;
	return *this;
      }

      _Self
      operator++(int) 
      {
	_Self __tmp = *this;
	_M_node = _M_node->_M_next;
	return __tmp;
      }

      _Self&
      operator--() 
      {
	_M_node = _M_node->_M_prev;
	return *this;
      }

      _Self
      operator--(int) 
      {
	_Self __tmp = *this;
	_M_node = _M_node->_M_prev;
	return __tmp;
      }

      bool
      operator==(const _Self& __x) const 
      { return _M_node == __x._M_node; }

      bool
      operator!=(const _Self& __x) const 
      { return _M_node != __x._M_node; }

      // The only member points to the %list element.
      __detail::_List_node_base* _M_node;
    };

  /**
   *  @brief A list::const_iterator.
   *
   *  All the functions are op overloads.
  */
  template<typename _Tp>
    struct _List_const_iterator
    {
      typedef _List_const_iterator<_Tp>          _Self;
      typedef const _List_node<_Tp>              _Node;
      typedef _List_iterator<_Tp>                iterator;

      typedef ptrdiff_t                          difference_type;
      typedef cxx14::bidirectional_iterator_tag    iterator_category;
      typedef _Tp                                value_type;
      typedef const _Tp*                         pointer;
      typedef const _Tp&                         reference;

      _List_const_iterator() 
      : _M_node() { }

      explicit
      _List_const_iterator(const __detail::_List_node_base* __x)
      
      : _M_node(__x) { }

      _List_const_iterator(const iterator& __x) 
      : _M_node(__x._M_node) { }

      iterator
      _M_const_cast() const 
      { return iterator(const_cast<__detail::_List_node_base*>(_M_node)); }

      // Must downcast from List_node_base to _List_node to get to value.
      reference
      operator*() const 
      { return *static_cast<_Node*>(_M_node)->_M_valptr(); }

      pointer
      operator->() const 
      { return static_cast<_Node*>(_M_node)->_M_valptr(); }

      _Self&
      operator++() 
      {
	_M_node = _M_node->_M_next;
	return *this;
      }

      _Self
      operator++(int) 
      {
	_Self __tmp = *this;
	_M_node = _M_node->_M_next;
	return __tmp;
      }

      _Self&
      operator--() 
      {
	_M_node = _M_node->_M_prev;
	return *this;
      }

      _Self
      operator--(int) 
      {
	_Self __tmp = *this;
	_M_node = _M_node->_M_prev;
	return __tmp;
      }

      bool
      operator==(const _Self& __x) const 
      { return _M_node == __x._M_node; }

      bool
      operator!=(const _Self& __x) const 
      { return _M_node != __x._M_node; }

      // The only member points to the %list element.
      const __detail::_List_node_base* _M_node;
    };

  template<typename _Val>
    inline bool
    operator==(const _List_iterator<_Val>& __x,
	       const _List_const_iterator<_Val>& __y) 
    { return __x._M_node == __y._M_node; }

  template<typename _Val>
    inline bool
    operator!=(const _List_iterator<_Val>& __x,
               const _List_const_iterator<_Val>& __y) 
    { return __x._M_node != __y._M_node; }


  /// See bits/stl_deque.h's _Deque_base for an explanation.
  template<typename _Tp, typename _Alloc>
    class _List_base
    {
    protected:
      typedef typename cxx14::__detail::__list_alloc_traits<_Alloc>::template
	rebind<_Tp>::other				_Tp_alloc_type;
      typedef cxx14::__detail::__list_alloc_traits<_Tp_alloc_type>	_Tp_alloc_traits;
      typedef typename _Tp_alloc_traits::template
	rebind<_List_node<_Tp> >::other _Node_alloc_type;
      typedef cxx14::__detail::__list_alloc_traits<_Node_alloc_type> _Node_alloc_traits;

      static size_t
      _S_distance(const __detail::_List_node_base* __first,
		  const __detail::_List_node_base* __last)
      {
	size_t __n = 0;
	while (__first != __last)
	  {
	    __first = __first->_M_next;
	    ++__n;
	  }
	return __n;
      }

      struct _List_impl
      : public _Node_alloc_type
      {
#if 0 // _GLIBCXX_USE_CXX11_ABI=0（C++98 老 ABI 布局）
	_List_node<size_t> _M_node;
#else
	__detail::_List_node_base _M_node;
#endif

	_List_impl() 
	: _Node_alloc_type(), _M_node()
	{ }

	_List_impl(const _Node_alloc_type& __a) 
	: _Node_alloc_type(__a), _M_node()
	{ }

	// C++14 分支的 _List_impl(_Node_alloc_type&&)（移动分配器构造）：本库分配器
	// 简化契约下移动分配器 == 拷贝分配器（无状态），故由上面的 const& 重载等价
	// 落地（矩阵 #3 标“等价/保留”，不重复定义以避免歧义）。
      };

      _List_impl _M_impl;

#if 0 // _GLIBCXX_USE_CXX11_ABI=0（C++98 老 ABI 布局）
      size_t _M_get_size() const { return *_M_impl._M_node._M_valptr(); }

      void _M_set_size(size_t __n) { *_M_impl._M_node._M_valptr() = __n; }

      void _M_inc_size(size_t __n) { *_M_impl._M_node._M_valptr() += __n; }

      void _M_dec_size(size_t __n) { *_M_impl._M_node._M_valptr() -= __n; }

      size_t
      _M_distance(const __detail::_List_node_base* __first,
		  const __detail::_List_node_base* __last) const
      { return _S_distance(__first, __last); }

      // return the stored size
      size_t _M_node_count() const { return *_M_impl._M_node._M_valptr(); }
#else
      // dummy implementations used when the size is not stored
      size_t _M_get_size() const { return 0; }
      void _M_set_size(size_t) { }
      void _M_inc_size(size_t) { }
      void _M_dec_size(size_t) { }
      size_t _M_distance(const void*, const void*) const { return 0; }

      // count the number of nodes
      size_t _M_node_count() const
      {
	return _S_distance(_M_impl._M_node._M_next,
			   cxx14::addressof(_M_impl._M_node));
      }
#endif

      typename _Node_alloc_traits::pointer
      _M_get_node()
      { return _Node_alloc_traits::allocate(_M_impl, 1); }

      void
      _M_put_node(typename _Node_alloc_traits::pointer __p) 
      { _Node_alloc_traits::deallocate(_M_impl, __p, 1); }

  public:
      typedef _Alloc allocator_type;

      _Node_alloc_type&
      _M_get_Node_allocator() 
      { return _M_impl; }

      const _Node_alloc_type&
      _M_get_Node_allocator() const 
      { return _M_impl; }

      _List_base()
      : _M_impl()
      { _M_init(); }

      _List_base(const _Node_alloc_type& __a) 
      : _M_impl(__a)
      { _M_init(); }

      // C++14 分支的 _List_base(_List_base&&)/_List_base(_List_base&&, _Node_alloc_type&&)/
      // _M_move_nodes：节点窃取语义由 list 侧的 cxx14::tag<list> 移动构造 +
      // _M_steal_nodes 等价落地（O(1) 接管节点、源表置空、分配器随源表拷贝），
      // 见矩阵 #4 → list(const tag<list>&) 与 _M_steal_nodes。

      // This is what actually destroys the list.
      ~_List_base() 
      { _M_clear(); }

      void
      _M_clear() ;

      void
      _M_init() 
      {
        this->_M_impl._M_node._M_next = &this->_M_impl._M_node;
        this->_M_impl._M_node._M_prev = &this->_M_impl._M_node;
	_M_set_size(0);
      }
    };

  /**
   *  @brief A standard container with linear time access to elements,
   *  and fixed time insertion/deletion at any point in the sequence.
   *
   *  @ingroup sequences
   *
   *  @tparam _Tp  Type of element.
   *  @tparam _Alloc  Allocator type, defaults to allocator<_Tp>.
   *
   *  Meets the requirements of a <a href="tables.html#65">container</a>, a
   *  <a href="tables.html#66">reversible container</a>, and a
   *  <a href="tables.html#67">sequence</a>, including the
   *  <a href="tables.html#68">optional sequence requirements</a> with the
   *  %exception of @c at and @c operator[].
   *
   *  This is a @e doubly @e linked %list.  Traversal up and down the
   *  %list requires linear time, but adding and removing elements (or
   *  @e nodes) is done in constant time, regardless of where the
   *  change takes place.  Unlike cxx14::vector and cxx14::deque,
   *  random-access iterators are not provided, so subscripting ( @c
   *  [] ) access is not allowed.  For algorithms which only need
   *  sequential access, this lack makes no difference.
   *
   *  Also unlike the other standard containers, cxx14::list provides
   *  specialized algorithms %unique to linked lists, such as
   *  splicing, sorting, and in-place reversal.
   *
   *  A couple points on memory allocation for list<Tp>:
   *
   *  First, we never actually allocate a Tp, we allocate
   *  List_node<Tp>'s and trust [20.1.5]/4 to DTRT.  This is to ensure
   *  that after elements from %list<X,Alloc1> are spliced into
   *  %list<X,Alloc2>, destroying the memory of the second %list is a
   *  valid operation, i.e., Alloc1 giveth and Alloc2 taketh away.
   *
   *  Second, a %list conceptually represented as
   *  @code
   *    A <---> B <---> C <---> D
   *  @endcode
   *  is actually circular; a link exists between A and D.  The %list
   *  class holds (as its only data member) a private list::iterator
   *  pointing to @e D, not to @e A!  To get to the head of the %list,
   *  we start at the tail and move forward by one.  When this member
   *  iterator's next/previous pointers refer to itself, the %list is
   *  %empty. 
  */
  template<typename _Tp, typename _Alloc = cxx14::detail::container::allocator<_Tp> >
    class list : protected _List_base<_Tp, _Alloc>
    {
      // concept requirements
      typedef typename _Alloc::value_type                _Alloc_value_type;



      typedef _List_base<_Tp, _Alloc>                    _Base;
      typedef typename _Base::_Tp_alloc_type		 _Tp_alloc_type;
      typedef typename _Base::_Tp_alloc_traits		 _Tp_alloc_traits;
      typedef typename _Base::_Node_alloc_type		 _Node_alloc_type;
      typedef typename _Base::_Node_alloc_traits	 _Node_alloc_traits;

    public:
      typedef _Tp                                        value_type;
      typedef typename _Tp_alloc_traits::pointer	 pointer;
      typedef typename _Tp_alloc_traits::const_pointer	 const_pointer;
      typedef typename _Tp_alloc_traits::reference	 reference;
      typedef typename _Tp_alloc_traits::const_reference const_reference;
      typedef _List_iterator<_Tp>			 iterator;
      typedef _List_const_iterator<_Tp>			 const_iterator;
      typedef cxx14::reverse_iterator<const_iterator>      const_reverse_iterator;
      typedef cxx14::reverse_iterator<iterator>            reverse_iterator;
      typedef size_t                                     size_type;
      typedef ptrdiff_t                                  difference_type;
      typedef _Alloc                                     allocator_type;

    protected:
      // Note that pointers-to-_Node's can be ctor-converted to
      // iterator types.
      typedef _List_node<_Tp>				 _Node;

      using _Base::_M_impl;
      using _Base::_M_put_node;
      using _Base::_M_get_node;
      using _Base::_M_get_Node_allocator;

      /**
       *  @param  __args  An instance of user data.
       *
       *  Allocates space for a new node and constructs a copy of
       *  @a __args in it.
       *
       *  C++14 分支的变参 _M_create_node(_Args&&...) 由下方「C++98 扩展：
       *  tag / 0~8 元实参构造」落地（0~8 元定长重载，走 allocator_traits::
       *  construct；异常时回收节点）；此处保留 1 元 const value_type& 直接
       *  重载，与 C++14 变参实例化的 1 元案例等价（矩阵 #5 → 改写）。
       */
      _Node*
      _M_create_node(const value_type& __x)
      {
	_Node* __p = this->_M_get_node();
	__try
	  {
	    _Tp_alloc_type __alloc(_M_get_Node_allocator());
	    _Tp_alloc_traits::construct(__alloc, __p->_M_valptr(), __x);
	  }
	__catch(...)
	  {
	    _M_put_node(__p);
	    __throw_exception_again;
	  }
	return __p;
      }


      // ===== C++98 扩展（私有）：按 tag / 0~8 个实参构造节点 =====
      // C++14 分支 _M_create_node(_Args&&...) 与 _M_insert(_Args&&...) 的落地：
      // 变参 → 0~8 元定长重载；tag<T> 重载承载 C++14 的 T&& 移动入口。
      _Node*
      _M_create_node()
      {
	_Node* __p = _M_get_node();
	__try
	  {
	    _Tp_alloc_type __alloc(this->_M_get_Node_allocator());
	    _Tp_alloc_traits::construct(__alloc, __p->_M_valptr());
	  }
	__catch(...)
	  {
	    this->_M_put_node(__p);
	    __throw_exception_again;
	  }
	return __p;
      }

      _Node*
      _M_create_node(const cxx14::tag<value_type>& __x)
      {
	_Node* __p = _M_get_node();
	__try
	  {
	    _Tp_alloc_type __alloc(this->_M_get_Node_allocator());
	    ::cxx14::detail::container::__list_construct_tag(
		__alloc, __p->_M_valptr(), __x);
	  }
	__catch(...)
	  {
	    this->_M_put_node(__p);
	    __throw_exception_again;
	  }
	return __p;
      }

#define CXX14_LIST_NODE_ARGS_1(_A1)                                                        \
      template <typename _A1>                                                              \
      _Node* _M_create_node(const _A1& __a1)                                               \
      {                                                                                    \
	_Node* __p = _M_get_node();                                                  \
	__try                                                                              \
	  {                                                                                \
	    _Tp_alloc_type __alloc(this->_M_get_Node_allocator());                               \
	    _Tp_alloc_traits::construct(__alloc, __p->_M_valptr(), __a1);                  \
	  }                                                                                \
	__catch(...)                                                                       \
	  {                                                                                \
	    this->_M_put_node(__p);                                                              \
	    __throw_exception_again;                                                       \
	  }                                                                                \
	return __p;                                                                        \
      }
#define CXX14_LIST_NODE_ARGS_2(_A1, _A2)                                                   \
      template <typename _A1, typename _A2>                                                \
      _Node* _M_create_node(const _A1& __a1, const _A2& __a2)                              \
      {                                                                                    \
	_Node* __p = _M_get_node();                                                  \
	__try                                                                              \
	  {                                                                                \
	    _Tp_alloc_type __alloc(this->_M_get_Node_allocator());                               \
	    _Tp_alloc_traits::construct(__alloc, __p->_M_valptr(), __a1, __a2);            \
	  }                                                                                \
	__catch(...)                                                                       \
	  {                                                                                \
	    this->_M_put_node(__p);                                                              \
	    __throw_exception_again;                                                       \
	  }                                                                                \
	return __p;                                                                        \
      }
#define CXX14_LIST_NODE_ARGS_3(_A1, _A2, _A3)                                              \
      template <typename _A1, typename _A2, typename _A3>                                  \
      _Node* _M_create_node(const _A1& __a1, const _A2& __a2, const _A3& __a3)             \
      {                                                                                    \
	_Node* __p = _M_get_node();                                                  \
	__try                                                                              \
	  {                                                                                \
	    _Tp_alloc_type __alloc(this->_M_get_Node_allocator());                               \
	    _Tp_alloc_traits::construct(__alloc, __p->_M_valptr(), __a1, __a2, __a3);      \
	  }                                                                                \
	__catch(...)                                                                       \
	  {                                                                                \
	    this->_M_put_node(__p);                                                              \
	    __throw_exception_again;                                                       \
	  }                                                                                \
	return __p;                                                                        \
      }
#define CXX14_LIST_NODE_ARGS_4(_A1, _A2, _A3, _A4)                                         \
      template <typename _A1, typename _A2, typename _A3, typename _A4>                    \
      _Node* _M_create_node(const _A1& __a1, const _A2& __a2, const _A3& __a3,             \
			    const _A4& __a4)                                               \
      {                                                                                    \
	_Node* __p = _M_get_node();                                                  \
	__try                                                                              \
	  {                                                                                \
	    _Tp_alloc_type __alloc(this->_M_get_Node_allocator());                               \
	    _Tp_alloc_traits::construct(__alloc, __p->_M_valptr(), __a1, __a2, __a3,       \
					__a4);                                             \
	  }                                                                                \
	__catch(...)                                                                       \
	  {                                                                                \
	    this->_M_put_node(__p);                                                              \
	    __throw_exception_again;                                                       \
	  }                                                                                \
	return __p;                                                                        \
      }
#define CXX14_LIST_NODE_ARGS_5(_A1, _A2, _A3, _A4, _A5)                                    \
      template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>      \
      _Node* _M_create_node(const _A1& __a1, const _A2& __a2, const _A3& __a3,             \
			    const _A4& __a4, const _A5& __a5)                              \
      {                                                                                    \
	_Node* __p = _M_get_node();                                                  \
	__try                                                                              \
	  {                                                                                \
	    _Tp_alloc_type __alloc(this->_M_get_Node_allocator());                               \
	    _Tp_alloc_traits::construct(__alloc, __p->_M_valptr(), __a1, __a2, __a3,       \
					__a4, __a5);                                       \
	  }                                                                                \
	__catch(...)                                                                       \
	  {                                                                                \
	    this->_M_put_node(__p);                                                              \
	    __throw_exception_again;                                                       \
	  }                                                                                \
	return __p;                                                                        \
      }
#define CXX14_LIST_NODE_ARGS_6(_A1, _A2, _A3, _A4, _A5, _A6)                               \
      template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5,      \
		typename _A6>                                                              \
      _Node* _M_create_node(const _A1& __a1, const _A2& __a2, const _A3& __a3,             \
			    const _A4& __a4, const _A5& __a5, const _A6& __a6)             \
      {                                                                                    \
	_Node* __p = _M_get_node();                                                  \
	__try                                                                              \
	  {                                                                                \
	    _Tp_alloc_type __alloc(this->_M_get_Node_allocator());                               \
	    _Tp_alloc_traits::construct(__alloc, __p->_M_valptr(), __a1, __a2, __a3,       \
					__a4, __a5, __a6);                                 \
	  }                                                                                \
	__catch(...)                                                                       \
	  {                                                                                \
	    this->_M_put_node(__p);                                                              \
	    __throw_exception_again;                                                       \
	  }                                                                                \
	return __p;                                                                        \
      }
#define CXX14_LIST_NODE_ARGS_7(_A1, _A2, _A3, _A4, _A5, _A6, _A7)                          \
      template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5,      \
		typename _A6, typename _A7>                                                \
      _Node* _M_create_node(const _A1& __a1, const _A2& __a2, const _A3& __a3,             \
			    const _A4& __a4, const _A5& __a5, const _A6& __a6,             \
			    const _A7& __a7)                                               \
      {                                                                                    \
	_Node* __p = _M_get_node();                                                  \
	__try                                                                              \
	  {                                                                                \
	    _Tp_alloc_type __alloc(this->_M_get_Node_allocator());                               \
	    _Tp_alloc_traits::construct(__alloc, __p->_M_valptr(), __a1, __a2, __a3,       \
					__a4, __a5, __a6, __a7);                           \
	  }                                                                                \
	__catch(...)                                                                       \
	  {                                                                                \
	    this->_M_put_node(__p);                                                              \
	    __throw_exception_again;                                                       \
	  }                                                                                \
	return __p;                                                                        \
      }
#define CXX14_LIST_NODE_ARGS_8(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8)                     \
      template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5,      \
		typename _A6, typename _A7, typename _A8>                                  \
      _Node* _M_create_node(const _A1& __a1, const _A2& __a2, const _A3& __a3,             \
			    const _A4& __a4, const _A5& __a5, const _A6& __a6,             \
			    const _A7& __a7, const _A8& __a8)                              \
      {                                                                                    \
	_Node* __p = _M_get_node();                                                  \
	__try                                                                              \
	  {                                                                                \
	    _Tp_alloc_type __alloc(this->_M_get_Node_allocator());                               \
	    _Tp_alloc_traits::construct(__alloc, __p->_M_valptr(), __a1, __a2, __a3,       \
					__a4, __a5, __a6, __a7, __a8);                     \
	  }                                                                                \
	__catch(...)                                                                       \
	  {                                                                                \
	    this->_M_put_node(__p);                                                              \
	    __throw_exception_again;                                                       \
	  }                                                                                \
	return __p;                                                                        \
      }
CXX14_LIST_NODE_ARGS_1(_A1)
CXX14_LIST_NODE_ARGS_2(_A1, _A2)
CXX14_LIST_NODE_ARGS_3(_A1, _A2, _A3)
CXX14_LIST_NODE_ARGS_4(_A1, _A2, _A3, _A4)
CXX14_LIST_NODE_ARGS_5(_A1, _A2, _A3, _A4, _A5)
CXX14_LIST_NODE_ARGS_6(_A1, _A2, _A3, _A4, _A5, _A6)
CXX14_LIST_NODE_ARGS_7(_A1, _A2, _A3, _A4, _A5, _A6, _A7)
CXX14_LIST_NODE_ARGS_8(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8)
#undef CXX14_LIST_NODE_ARGS_1
#undef CXX14_LIST_NODE_ARGS_2
#undef CXX14_LIST_NODE_ARGS_3
#undef CXX14_LIST_NODE_ARGS_4
#undef CXX14_LIST_NODE_ARGS_5
#undef CXX14_LIST_NODE_ARGS_6
#undef CXX14_LIST_NODE_ARGS_7
#undef CXX14_LIST_NODE_ARGS_8

      // 把 __src 的节点整体迁入本表（调用前本表必须为空）。
      void
      _M_steal_nodes(list& __src)
      {
	if (!__src.empty())
	  {
	    __detail::_List_node_base* __first = __src._M_impl._M_node._M_next;
	    __detail::_List_node_base* __last = __src._M_impl._M_node._M_prev;
	    this->_M_impl._M_node._M_next = __first;
	    this->_M_impl._M_node._M_prev = __last;
	    __first->_M_prev = &this->_M_impl._M_node;
	    __last->_M_next = &this->_M_impl._M_node;
	    this->_M_set_size(__src._M_get_size());
	    __src._M_init();
	  }
      }

    public:
      // [23.2.2.1] construct/copy/destroy
      // (assign() and get_allocator() are also listed in this section)

      /**
       *  @brief  Creates a %list with no elements.
       */
      list()
      // C++14 分支的 noexcept(is_nothrow_default_constructible<_Node_alloc_type>::value)
      // 是纯异常规格：C++98 无 noexcept，按语法差异跳过（矩阵 #6）。
      : _Base() { }

      /**
       *  @brief  Creates a %list with no elements.
       *  @param  __a  An allocator object.
       */
      explicit
      list(const allocator_type& __a) 
      : _Base(_Node_alloc_type(__a)) { }

      /**
       *  @brief  Creates a %list with default constructed elements.
       *  @param  __n  The number of elements to initially create.
       *  @param  __a  An allocator object.
       *
       *  This constructor fills the %list with @a __n default
       *  constructed elements.
       *
       *  C++14 口径（矩阵 #7）：list(n) 与 list(n, value) 拆成两个构造函数
       *  ——前者默认构造元素（走 _M_default_initialize，只要求 DefaultConstructible），
       *  后者拷贝 value；C++98 回退的 `list(size_type, const value_type& = value_type())`
       *  单构造函数已删除。
       */
      explicit
      list(size_type __n, const allocator_type& __a = allocator_type())
      : _Base(_Node_alloc_type(__a))
      { _M_default_initialize(__n); }

      /**
       *  @brief  Creates a %list with copies of an exemplar element.
       *  @param  __n  The number of elements to initially create.
       *  @param  __value  An element to copy.
       *  @param  __a  An allocator object.
       *
       *  This constructor fills the %list with @a __n copies of @a __value.
       */
      list(size_type __n, const value_type& __value,
	   const allocator_type& __a = allocator_type())
      : _Base(_Node_alloc_type(__a))
      { _M_fill_initialize(__n, __value); }

      /**
       *  @brief  %List copy constructor.
       *  @param  __x  A %list of identical element and allocator types.
       *
       *  The newly-created %list uses a copy of the allocation object used
       *  by @a __x.
       */
      list(const list& __x)
      : _Base(_Node_alloc_type(__x._M_get_Node_allocator()))
      { _M_initialize_dispatch(__x.begin(), __x.end(), __false_type()); }

      // ---- C++14 口径：分配器扩展构造函数（矩阵 #8）----
      // C++14 选中分支含 4 个构造函数：
      //   list(list&&)、list(initializer_list, alloc)、list(const list&, alloc)、
      //   list(list&&, alloc)。
      // 落地：move 构造 -> cxx14::tag<list> 重载（见下方「C++98 扩展」区）；
      // initializer_list 不实现（跳过）；另两个按 C++14 语义新增如下。

      /** @brief C++14 list(const list&, const allocator_type&)。 */
      list(const list& __x, const allocator_type& __a)
      : _Base(_Node_alloc_type(__a))
      { _M_initialize_dispatch(__x.begin(), __x.end(), __false_type()); }

      /** @brief C++14 list(list&&, const allocator_type&) 的 tag 载体形态：
       *  分配器相等时 O(1) 窃取节点；不等时逐元素移动（move_if_noexcept），
       *  与 GCC C++14 分支一致（源表保留被移走的元素，处于有效未指定状态）。 */
      list(const cxx14::tag<list>& __x, const allocator_type& __a)
      : _Base(_Node_alloc_type(__a))
      {
	list& __src = __x.get();
	if (this->_M_get_Node_allocator() == __src._M_get_Node_allocator())
	  _M_steal_nodes(__src);
	else
	  {
	    for (const_iterator __i = __src.begin(); __i != __src.end(); ++__i)
	      push_back(cxx14::move_if_noexcept(*__i));
	  }
      }

      /**
       *  @brief  Builds a %list from a range.
       *  @param  __first  An input iterator.
       *  @param  __last  An input iterator.
       *  @param  __a  An allocator object.
       *
       *  Create a %list consisting of copies of the elements from
       *  [@a __first,@a __last).  This is linear in N (where N is
       *  distance(@a __first,@a __last)).
       */
      template<typename _InputIterator>
        list(_InputIterator __first, _InputIterator __last,
	     const allocator_type& __a = allocator_type())
	: _Base(_Node_alloc_type(__a))
        { 
	  // C++14 分支用 std::_RequireInputIter SFINAE 排除整数实参；C++98 无
	  // SFINAE 约束，按 GCC C++98 分支的整数/迭代器标签分派实现同一可观察
	  // 语义（矩阵 #9 标“等价/保留”）。
	  typedef typename cxx14::__detail::__is_integer<_InputIterator>::__type _Integral;
	  _M_initialize_dispatch(__first, __last, _Integral());
	}

      /**
       *  No explicit dtor needed as the _Base dtor takes care of
       *  things.  The _Base dtor only erases the elements, and note
       *  that if the elements themselves are pointers, the pointed-to
       *  memory is not touched in any way.  Managing the pointer is
       *  the user's responsibility.
       */

      /**
       *  @brief  %List assignment operator.
       *  @param  __x  A %list of identical element and allocator types.
       *
       *  All the elements of @a __x are copied, but unlike the copy
       *  constructor, the allocator object is not copied.
       */
      list&
      operator=(const list& __x);

      // ---- C++14 口径：移动赋值 + initializer_list 赋值（矩阵 #10）----
      // C++14 选中分支：
      //   list& operator=(list&&) noexcept(_S_nothrow_move())  —— 用
      //     _M_move_assign(__x, integral_constant<bool, propagate||always_equal>()) 分派；
      //   list& operator=(initializer_list<value_type>)        —— initializer_list 不实现，跳过。
      // 落地：operator=(list&&) -> operator=(const cxx14::tag<list>&)，内部
      // _M_move_assign 按同一判据（_S_propagate_on_move_assign() ||
      // _S_always_equal()）选择 O(1) 窃取或逐元素移动；见「C++98 扩展」区。

      /**
       *  @brief  Assigns a given value to a %list.
       *  @param  __n  Number of elements to be assigned.
       *  @param  __val  Value to be assigned.
       *
       *  This function fills a %list with @a __n copies of the given
       *  value.  Note that the assignment completely changes the %list
       *  and that the resulting %list's size is the same as the number
       *  of elements assigned.  Old data may be lost.
       */
      void
      assign(size_type __n, const value_type& __val)
      { _M_fill_assign(__n, __val); }

      /**
       *  @brief  Assigns a range to a %list.
       *  @param  __first  An input iterator.
       *  @param  __last   An input iterator.
       *
       *  This function fills a %list with copies of the elements in the
       *  range [@a __first,@a __last).
       *
       *  Note that the assignment completely changes the %list and
       *  that the resulting %list's size is the same as the number of
       *  elements assigned.  Old data may be lost.
       */
      template<typename _InputIterator>
        void
        assign(_InputIterator __first, _InputIterator __last)
        {
	  // C++14 分支用 std::_RequireInputIter SFINAE；C++98 无 SFINAE 约束，
	  // 按整数/迭代器标签分派实现同一可观察语义（矩阵 #11 标“等价/保留”）。
	  typedef typename cxx14::__detail::__is_integer<_InputIterator>::__type _Integral;
	  _M_assign_dispatch(__first, __last, _Integral());
	}

      // C++14 分支的 assign(initializer_list<value_type>)：initializer_list 在
      // C++98 无法模拟，整体跳过（矩阵 #12）。

      /// Get a copy of the memory allocation object.
      allocator_type
      get_allocator() const 
      { return allocator_type(_Base::_M_get_Node_allocator()); }

      // ===== C++98 扩展（公开）：C++14 移动入口（tag 载体） =====
      // C++14 分支的 list(list&&) 与 operator=(list&&)：tag<list> 载体，
      // 分配器相等（或 propagate/always_equal）时 O(1) 窃取节点，否则逐元素移动。
      list(const cxx14::tag<list>& __x)
      : _Base(_Node_alloc_type(__x.get()._M_get_Node_allocator()))
      { _M_steal_nodes(__x.get()); }

      list&
      operator=(const cxx14::tag<list>& __x)
      {
	if (this != &__x.get())
	  {
	    // C++14 operator=(list&&)：__move_storage =
	    //   propagate_on_move_assign || is_always_equal；
	    // 翻译为运行期同一判据后调用 _M_move_assign 的双标签重载。
	    if (_Node_alloc_traits::_S_propagate_on_move_assign()
		|| _Node_alloc_traits::_S_always_equal())
	      _M_move_assign(__x.get(), cxx14::true_type());
	    else
	      _M_move_assign(__x.get(), cxx14::false_type());
	  }
	return *this;
      }

      void
      push_back(const cxx14::tag<value_type>& __x)
      {
	_Node* __p = _M_create_node(__x);
	__p->_M_hook(&this->_M_impl._M_node);
	this->_M_inc_size(1);
      }

      void
      push_front(const cxx14::tag<value_type>& __x)
      {
	_Node* __p = _M_create_node(__x);
	__p->_M_hook(this->_M_impl._M_node._M_next);
	this->_M_inc_size(1);
      }

      iterator
      insert(const_iterator __position, const cxx14::tag<value_type>& __x)
      {
	_Node* __p = _M_create_node(__x);
	__p->_M_hook(__position._M_const_cast()._M_node);
	this->_M_inc_size(1);
	return iterator(__p);
      }

      // ===== C++98 扩展（公开）：定长 emplace（0~8 元） =====
#define CXX14_LIST_EMPLACE_0()                                                             \
      iterator emplace(const_iterator __position)                                                \
      {                                                                                    \
	_Node* __p = _M_create_node();                                                     \
	__p->_M_hook(__position._M_const_cast()._M_node);                                  \
	this->_M_inc_size(1);                                                              \
	return iterator(__p);                                                              \
      }                                                                                    \
      void emplace_back()                                                                  \
      {                                                                                    \
	_Node* __p = _M_create_node();                                                     \
	__p->_M_hook(&this->_M_impl._M_node);                                              \
	this->_M_inc_size(1);                                                              \
      }                                                                                    \
      void emplace_front()                                                                 \
      {                                                                                    \
	_Node* __p = _M_create_node();                                                     \
	__p->_M_hook(this->_M_impl._M_node._M_next);                                       \
	this->_M_inc_size(1);                                                              \
      }
#define CXX14_LIST_EMPLACE_1(_A1)                                                          \
      template <typename _A1>                                                              \
      iterator emplace(const_iterator __position, const _A1& __a1)                               \
      {                                                                                    \
	_Node* __p = _M_create_node(__a1);                                                 \
	__p->_M_hook(__position._M_const_cast()._M_node);                                  \
	this->_M_inc_size(1);                                                              \
	return iterator(__p);                                                              \
      }                                                                                    \
      template <typename _A1>                                                              \
      void emplace_back(const _A1& __a1)                                                   \
      {                                                                                    \
	_Node* __p = _M_create_node(__a1);                                                 \
	__p->_M_hook(&this->_M_impl._M_node);                                              \
	this->_M_inc_size(1);                                                              \
      }                                                                                    \
      template <typename _A1>                                                              \
      void emplace_front(const _A1& __a1)                                                  \
      {                                                                                    \
	_Node* __p = _M_create_node(__a1);                                                 \
	__p->_M_hook(this->_M_impl._M_node._M_next);                                       \
	this->_M_inc_size(1);                                                              \
      }
#define CXX14_LIST_EMPLACE_2(_A1, _A2)                                                     \
      template <typename _A1, typename _A2>                                                \
      iterator emplace(const_iterator __position, const _A1& __a1, const _A2& __a2)             \
      {                                                                                    \
	_Node* __p = _M_create_node(__a1, __a2);                                           \
	__p->_M_hook(__position._M_const_cast()._M_node);                                  \
	this->_M_inc_size(1);                                                              \
	return iterator(__p);                                                              \
      }                                                                                    \
      template <typename _A1, typename _A2>                                                \
      void emplace_back(const _A1& __a1, const _A2& __a2)                                  \
      {                                                                                    \
	_Node* __p = _M_create_node(__a1, __a2);                                           \
	__p->_M_hook(&this->_M_impl._M_node);                                              \
	this->_M_inc_size(1);                                                              \
      }                                                                                    \
      template <typename _A1, typename _A2>                                                \
      void emplace_front(const _A1& __a1, const _A2& __a2)                                 \
      {                                                                                    \
	_Node* __p = _M_create_node(__a1, __a2);                                           \
	__p->_M_hook(this->_M_impl._M_node._M_next);                                       \
	this->_M_inc_size(1);                                                              \
      }
#define CXX14_LIST_EMPLACE_3(_A1, _A2, _A3)                                                \
      template <typename _A1, typename _A2, typename _A3>                                  \
      iterator emplace(const_iterator __position, const _A1& __a1, const _A2& __a2,              \
		       const _A3& __a3)                                                    \
      {                                                                                    \
	_Node* __p = _M_create_node(__a1, __a2, __a3);                                     \
	__p->_M_hook(__position._M_const_cast()._M_node);                                  \
	this->_M_inc_size(1);                                                              \
	return iterator(__p);                                                              \
      }                                                                                    \
      template <typename _A1, typename _A2, typename _A3>                                  \
      void emplace_back(const _A1& __a1, const _A2& __a2, const _A3& __a3)                 \
      {                                                                                    \
	_Node* __p = _M_create_node(__a1, __a2, __a3);                                     \
	__p->_M_hook(&this->_M_impl._M_node);                                              \
	this->_M_inc_size(1);                                                              \
      }                                                                                    \
      template <typename _A1, typename _A2, typename _A3>                                  \
      void emplace_front(const _A1& __a1, const _A2& __a2, const _A3& __a3)                \
      {                                                                                    \
	_Node* __p = _M_create_node(__a1, __a2, __a3);                                     \
	__p->_M_hook(this->_M_impl._M_node._M_next);                                       \
	this->_M_inc_size(1);                                                              \
      }
#define CXX14_LIST_EMPLACE_4(_A1, _A2, _A3, _A4)                                           \
      template <typename _A1, typename _A2, typename _A3, typename _A4>                    \
      iterator emplace(const_iterator __position, const _A1& __a1, const _A2& __a2,              \
		       const _A3& __a3, const _A4& __a4)                                  \
      {                                                                                    \
	_Node* __p = _M_create_node(__a1, __a2, __a3, __a4);                               \
	__p->_M_hook(__position._M_const_cast()._M_node);                                  \
	this->_M_inc_size(1);                                                              \
	return iterator(__p);                                                              \
      }                                                                                    \
      template <typename _A1, typename _A2, typename _A3, typename _A4>                    \
      void emplace_back(const _A1& __a1, const _A2& __a2, const _A3& __a3,                 \
			const _A4& __a4)                                                   \
      {                                                                                    \
	_Node* __p = _M_create_node(__a1, __a2, __a3, __a4);                               \
	__p->_M_hook(&this->_M_impl._M_node);                                              \
	this->_M_inc_size(1);                                                              \
      }                                                                                    \
      template <typename _A1, typename _A2, typename _A3, typename _A4>                    \
      void emplace_front(const _A1& __a1, const _A2& __a2, const _A3& __a3,                \
			 const _A4& __a4)                                                  \
      {                                                                                    \
	_Node* __p = _M_create_node(__a1, __a2, __a3, __a4);                               \
	__p->_M_hook(this->_M_impl._M_node._M_next);                                       \
	this->_M_inc_size(1);                                                              \
      }
#define CXX14_LIST_EMPLACE_5(_A1, _A2, _A3, _A4, _A5)                                      \
      template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>      \
      iterator emplace(const_iterator __position, const _A1& __a1, const _A2& __a2,              \
		       const _A3& __a3, const _A4& __a4, const _A5& __a5)                 \
      {                                                                                    \
	_Node* __p = _M_create_node(__a1, __a2, __a3, __a4, __a5);                         \
	__p->_M_hook(__position._M_const_cast()._M_node);                                  \
	this->_M_inc_size(1);                                                              \
	return iterator(__p);                                                              \
      }                                                                                    \
      template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>      \
      void emplace_back(const _A1& __a1, const _A2& __a2, const _A3& __a3,                 \
			const _A4& __a4, const _A5& __a5)                                  \
      {                                                                                    \
	_Node* __p = _M_create_node(__a1, __a2, __a3, __a4, __a5);                         \
	__p->_M_hook(&this->_M_impl._M_node);                                              \
	this->_M_inc_size(1);                                                              \
      }                                                                                    \
      template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>      \
      void emplace_front(const _A1& __a1, const _A2& __a2, const _A3& __a3,                \
			 const _A4& __a4, const _A5& __a5)                                 \
      {                                                                                    \
	_Node* __p = _M_create_node(__a1, __a2, __a3, __a4, __a5);                         \
	__p->_M_hook(this->_M_impl._M_node._M_next);                                       \
	this->_M_inc_size(1);                                                              \
      }
#define CXX14_LIST_EMPLACE_6(_A1, _A2, _A3, _A4, _A5, _A6)                                 \
      template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5,      \
		typename _A6>                                                              \
      iterator emplace(const_iterator __position, const _A1& __a1, const _A2& __a2,              \
		       const _A3& __a3, const _A4& __a4, const _A5& __a5,                 \
		       const _A6& __a6)                                                    \
      {                                                                                    \
	_Node* __p = _M_create_node(__a1, __a2, __a3, __a4, __a5, __a6);                   \
	__p->_M_hook(__position._M_const_cast()._M_node);                                  \
	this->_M_inc_size(1);                                                              \
	return iterator(__p);                                                              \
      }                                                                                    \
      template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5,      \
		typename _A6>                                                              \
      void emplace_back(const _A1& __a1, const _A2& __a2, const _A3& __a3,                 \
			const _A4& __a4, const _A5& __a5, const _A6& __a6)                 \
      {                                                                                    \
	_Node* __p = _M_create_node(__a1, __a2, __a3, __a4, __a5, __a6);                   \
	__p->_M_hook(&this->_M_impl._M_node);                                              \
	this->_M_inc_size(1);                                                              \
      }                                                                                    \
      template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5,      \
		typename _A6>                                                              \
      void emplace_front(const _A1& __a1, const _A2& __a2, const _A3& __a3,                \
			 const _A4& __a4, const _A5& __a5, const _A6& __a6)                \
      {                                                                                    \
	_Node* __p = _M_create_node(__a1, __a2, __a3, __a4, __a5, __a6);                   \
	__p->_M_hook(this->_M_impl._M_node._M_next);                                       \
	this->_M_inc_size(1);                                                              \
      }
#define CXX14_LIST_EMPLACE_7(_A1, _A2, _A3, _A4, _A5, _A6, _A7)                            \
      template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5,      \
		typename _A6, typename _A7>                                                \
      iterator emplace(const_iterator __position, const _A1& __a1, const _A2& __a2,              \
		       const _A3& __a3, const _A4& __a4, const _A5& __a5,                 \
		       const _A6& __a6, const _A7& __a7)                                  \
      {                                                                                    \
	_Node* __p = _M_create_node(__a1, __a2, __a3, __a4, __a5, __a6, __a7);             \
	__p->_M_hook(__position._M_const_cast()._M_node);                                  \
	this->_M_inc_size(1);                                                              \
	return iterator(__p);                                                              \
      }                                                                                    \
      template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5,      \
		typename _A6, typename _A7>                                                \
      void emplace_back(const _A1& __a1, const _A2& __a2, const _A3& __a3,                 \
			const _A4& __a4, const _A5& __a5, const _A6& __a6,                 \
			const _A7& __a7)                                                   \
      {                                                                                    \
	_Node* __p = _M_create_node(__a1, __a2, __a3, __a4, __a5, __a6, __a7);             \
	__p->_M_hook(&this->_M_impl._M_node);                                              \
	this->_M_inc_size(1);                                                              \
      }                                                                                    \
      template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5,      \
		typename _A6, typename _A7>                                                \
      void emplace_front(const _A1& __a1, const _A2& __a2, const _A3& __a3,                \
			 const _A4& __a4, const _A5& __a5, const _A6& __a6,                \
			 const _A7& __a7)                                                  \
      {                                                                                    \
	_Node* __p = _M_create_node(__a1, __a2, __a3, __a4, __a5, __a6, __a7);             \
	__p->_M_hook(this->_M_impl._M_node._M_next);                                       \
	this->_M_inc_size(1);                                                              \
      }
#define CXX14_LIST_EMPLACE_8(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8)                       \
      template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5,      \
		typename _A6, typename _A7, typename _A8>                                  \
      iterator emplace(const_iterator __position, const _A1& __a1, const _A2& __a2,              \
		       const _A3& __a3, const _A4& __a4, const _A5& __a5,                 \
		       const _A6& __a6, const _A7& __a7, const _A8& __a8)                 \
      {                                                                                    \
	_Node* __p = _M_create_node(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);       \
	__p->_M_hook(__position._M_const_cast()._M_node);                                  \
	this->_M_inc_size(1);                                                              \
	return iterator(__p);                                                              \
      }                                                                                    \
      template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5,      \
		typename _A6, typename _A7, typename _A8>                                  \
      void emplace_back(const _A1& __a1, const _A2& __a2, const _A3& __a3,                 \
			const _A4& __a4, const _A5& __a5, const _A6& __a6,                 \
			const _A7& __a7, const _A8& __a8)                                  \
      {                                                                                    \
	_Node* __p = _M_create_node(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);       \
	__p->_M_hook(&this->_M_impl._M_node);                                              \
	this->_M_inc_size(1);                                                              \
      }                                                                                    \
      template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5,      \
		typename _A6, typename _A7, typename _A8>                                  \
      void emplace_front(const _A1& __a1, const _A2& __a2, const _A3& __a3,                \
			 const _A4& __a4, const _A5& __a5, const _A6& __a6,                \
			 const _A7& __a7, const _A8& __a8)                                 \
      {                                                                                    \
	_Node* __p = _M_create_node(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);       \
	__p->_M_hook(this->_M_impl._M_node._M_next);                                       \
	this->_M_inc_size(1);                                                              \
      }
CXX14_LIST_EMPLACE_0()
CXX14_LIST_EMPLACE_1(_A1)
CXX14_LIST_EMPLACE_2(_A1, _A2)
CXX14_LIST_EMPLACE_3(_A1, _A2, _A3)
CXX14_LIST_EMPLACE_4(_A1, _A2, _A3, _A4)
CXX14_LIST_EMPLACE_5(_A1, _A2, _A3, _A4, _A5)
CXX14_LIST_EMPLACE_6(_A1, _A2, _A3, _A4, _A5, _A6)
CXX14_LIST_EMPLACE_7(_A1, _A2, _A3, _A4, _A5, _A6, _A7)
CXX14_LIST_EMPLACE_8(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8)
#undef CXX14_LIST_EMPLACE_0
#undef CXX14_LIST_EMPLACE_1
#undef CXX14_LIST_EMPLACE_2
#undef CXX14_LIST_EMPLACE_3
#undef CXX14_LIST_EMPLACE_4
#undef CXX14_LIST_EMPLACE_5
#undef CXX14_LIST_EMPLACE_6
#undef CXX14_LIST_EMPLACE_7
#undef CXX14_LIST_EMPLACE_8

      // ===== C++98 扩展（公开）：C++14 splice(list&&)/merge(list&&) 的 tag 载体 =====
      // C++14 分支的 splice(pos, list&&)/splice(pos, list&&, i)/
      // splice(pos, list&&, first, last) 与 merge(list&&)/merge(list&&, comp)
      // 在本库由 tag<list> 重载承载（走向 lvalue 真实体，节点重连、无元素移动）。
      void splice(const_iterator __position, const cxx14::tag<list>& __x)
      { splice(__position, __x.get()); }

      void splice(const_iterator __position, const cxx14::tag<list>& __x, const_iterator __i)
      { splice(__position, __x.get(), __i); }

      void splice(const_iterator __position, const cxx14::tag<list>& __x,
		  const_iterator __first, const_iterator __last)
      { splice(__position, __x.get(), __first, __last); }

      void merge(const cxx14::tag<list>& __x)
      { merge(__x.get()); }

      template <typename _StrictWeakOrdering>
      void merge(const cxx14::tag<list>& __x, _StrictWeakOrdering __comp)
      { merge(__x.get(), __comp); }

      // iterators
      /**
       *  Returns a read/write iterator that points to the first element in the
       *  %list.  Iteration is done in ordinary element order.
       */
      iterator
      begin() 
      { return iterator(this->_M_impl._M_node._M_next); }

      /**
       *  Returns a read-only (constant) iterator that points to the
       *  first element in the %list.  Iteration is done in ordinary
       *  element order.
       */
      const_iterator
      begin() const 
      { return const_iterator(this->_M_impl._M_node._M_next); }

      /**
       *  Returns a read/write iterator that points one past the last
       *  element in the %list.  Iteration is done in ordinary element
       *  order.
       */
      iterator
      end() 
      { return iterator(&this->_M_impl._M_node); }

      /**
       *  Returns a read-only (constant) iterator that points one past
       *  the last element in the %list.  Iteration is done in ordinary
       *  element order.
       */
      const_iterator
      end() const 
      { return const_iterator(&this->_M_impl._M_node); }

      /**
       *  Returns a read/write reverse iterator that points to the last
       *  element in the %list.  Iteration is done in reverse element
       *  order.
       */
      reverse_iterator
      rbegin() 
      { return reverse_iterator(end()); }

      /**
       *  Returns a read-only (constant) reverse iterator that points to
       *  the last element in the %list.  Iteration is done in reverse
       *  element order.
       */
      const_reverse_iterator
      rbegin() const 
      { return const_reverse_iterator(end()); }

      /**
       *  Returns a read/write reverse iterator that points to one
       *  before the first element in the %list.  Iteration is done in
       *  reverse element order.
       */
      reverse_iterator
      rend() 
      { return reverse_iterator(begin()); }

      /**
       *  Returns a read-only (constant) reverse iterator that points to one
       *  before the first element in the %list.  Iteration is done in reverse
       *  element order.
       */
      const_reverse_iterator
      rend() const 
      { return const_reverse_iterator(begin()); }

      // ---- C++14 口径（矩阵 #13）：cbegin/cend/crbegin/crend ----
      // C++14 选中分支保留；noexcept 为纯语法差异，不模拟。
      /**
       *  Returns a read-only (constant) iterator that points to the
       *  first element in the %list.  Iteration is done in ordinary
       *  element order.
       */
      const_iterator
      cbegin() const
      { return const_iterator(this->_M_impl._M_node._M_next); }

      /**
       *  Returns a read-only (constant) iterator that points one past
       *  the last element in the %list.  Iteration is done in ordinary
       *  element order.
       */
      const_iterator
      cend() const
      { return const_iterator(&this->_M_impl._M_node); }

      /**
       *  Returns a read-only (constant) reverse iterator that points to
       *  the last element in the %list.  Iteration is done in reverse
       *  element order.
       */
      const_reverse_iterator
      crbegin() const
      { return const_reverse_iterator(end()); }

      /**
       *  Returns a read-only (constant) reverse iterator that points to one
       *  before the first element in the %list.  Iteration is done in reverse
       *  element order.
       */
      const_reverse_iterator
      crend() const
      { return const_reverse_iterator(begin()); }

      // [23.2.2.2] capacity
      /**
       *  Returns true if the %list is empty.  (Thus begin() would equal
       *  end().)
       */
      bool
      empty() const 
      { return this->_M_impl._M_node._M_next == &this->_M_impl._M_node; }

      /**  Returns the number of elements in the %list.  */
      size_type
      size() const 
      { return this->_M_node_count(); }

      /**  Returns the size() of the largest possible %list.  */
      size_type
      max_size() const 
      { return _Node_alloc_traits::max_size(_M_get_Node_allocator()); }

      // ---- C++14 口径（矩阵 #14）：resize 拆成两个重载 ----
      // C++14 的 resize(n) 默认构造新增元素（只要求 DefaultInsertable）；
      // resize(n, x) 拷贝 x。C++98 回退的单函数 `resize(size_type, value_type = value_type())`
      // 已删除。
      /**
       *  @brief Resizes the %list to the specified number of elements.
       *  @param __new_size Number of elements the %list should contain.
       *
       *  This function will %resize the %list to the specified number
       *  of elements.  If the number is smaller than the %list's
       *  current size the %list is truncated, otherwise default
       *  constructed elements are appended.
       */
      void
      resize(size_type __new_size);

      /**
       *  @brief Resizes the %list to the specified number of elements.
       *  @param __new_size Number of elements the %list should contain.
       *  @param __x Data with which new elements should be populated.
       *
       *  This function will %resize the %list to the specified number
       *  of elements.  If the number is smaller than the %list's
       *  current size the %list is truncated, otherwise the %list is
       *  extended and new elements are populated with given data.
       */
      void
      resize(size_type __new_size, const value_type& __x);

      // element access
      /**
       *  Returns a read/write reference to the data at the first
       *  element of the %list.
       */
      reference
      front() 
      { return *begin(); }

      /**
       *  Returns a read-only (constant) reference to the data at the first
       *  element of the %list.
       */
      const_reference
      front() const 
      { return *begin(); }

      /**
       *  Returns a read/write reference to the data at the last element
       *  of the %list.
       */
      reference
      back() 
      { 
	iterator __tmp = end();
	--__tmp;
	return *__tmp;
      }

      /**
       *  Returns a read-only (constant) reference to the data at the last
       *  element of the %list.
       */
      const_reference
      back() const 
      { 
	const_iterator __tmp = end();
	--__tmp;
	return *__tmp;
      }

      // [23.2.2.3] modifiers
      /**
       *  @brief  Add data to the front of the %list.
       *  @param  __x  Data to be added.
       *
       *  This is a typical stack operation.  The function creates an
       *  element at the front of the %list and assigns the given data
       *  to it.  Due to the nature of a %list this operation can be
       *  done in constant time, and does not invalidate iterators and
       *  references.
       */
      void
      push_front(const value_type& __x)
      { this->_M_insert(begin(), __x); }

      // C++14 分支（矩阵 #15，push_front(value_type&&) + emplace_front(变参)）：
      // 由「C++98 扩展」区的 push_front(const tag<value_type>&) 与 0~8 元
      // 定长 emplace_front 落地，此处不重复定义。

      /**
       *  @brief  Removes first element.
       *
       *  This is a typical stack operation.  It shrinks the %list by
       *  one.  Due to the nature of a %list this operation can be done
       *  in constant time, and only invalidates iterators/references to
       *  the element being removed.
       *
       *  Note that no data is returned, and if the first element's data
       *  is needed, it should be retrieved before pop_front() is
       *  called.
       */
      void
      pop_front() 
      { this->_M_erase(begin()); }

      /**
       *  @brief  Add data to the end of the %list.
       *  @param  __x  Data to be added.
       *
       *  This is a typical stack operation.  The function creates an
       *  element at the end of the %list and assigns the given data to
       *  it.  Due to the nature of a %list this operation can be done
       *  in constant time, and does not invalidate iterators and
       *  references.
       */
      void
      push_back(const value_type& __x)
      { this->_M_insert(end(), __x); }

      // C++14 分支（矩阵 #16，push_back(value_type&&) + emplace_back(变参)）：
      // 由「C++98 扩展」区的 push_back(const tag<value_type>&) 与 0~8 元
      // 定长 emplace_back 落地，此处不重复定义。

      /**
       *  @brief  Removes last element.
       *
       *  This is a typical stack operation.  It shrinks the %list by
       *  one.  Due to the nature of a %list this operation can be done
       *  in constant time, and only invalidates iterators/references to
       *  the element being removed.
       *
       *  Note that no data is returned, and if the last element's data
       *  is needed, it should be retrieved before pop_back() is called.
       */
      void
      pop_back() 
      { this->_M_erase(iterator(this->_M_impl._M_node._M_prev)); }

      // ---- C++14 口径（矩阵 #17）：emplace/insert 的 const_iterator 签名 ----
      // C++14 选中分支：template<typename... _Args> iterator emplace(const_iterator, _Args&&...)
      // 与 iterator insert(const_iterator, const value_type&)。
      // 落地：变参 emplace -> 0~8 元定长重载（const_iterator 位置参数，见「C++98
      // 扩展」区）；insert 保留以下声明并由 out-of-line 定义（list.tcc 段）实现。
      /**
       *  @brief  Inserts given value into %list before specified iterator.
       *  @param  __position  A const_iterator into the %list.
       *  @param  __x  Data to be inserted.
       *  @return  An iterator that points to the inserted data.
       *
       *  This function will insert a copy of the given value before
       *  the specified location.  Due to the nature of a %list this
       *  operation can be done in constant time, and does not
       *  invalidate iterators and references.
       */
      iterator
      insert(const_iterator __position, const value_type& __x);

      // C++14 分支（矩阵 #18）的 insert(const_iterator, value_type&&) 与
      // insert(const_iterator, initializer_list)：前者由「C++98 扩展」区的
      // insert(const_iterator, const cxx14::tag<value_type>&) 落地；
      // initializer_list 版本跳过（不实现 initializer_list）。

      // ---- C++14 口径（矩阵 #19）：insert(const_iterator, n, value) 返回 iterator ----
      /**
       *  @brief  Inserts a number of copies of given data into the %list.
       *  @param  __position  A const_iterator into the %list.
       *  @param  __n  Number of elements to be inserted.
       *  @param  __x  Data to be inserted.
       *  @return  An iterator pointing to the first element inserted
       *           (or __position).
       *
       *  This function will insert a specified number of copies of the
       *  given data before the location specified by @a position.
       *
       *  This operation is linear in the number of elements inserted and
       *  does not invalidate iterators and references.
       */
      iterator
      insert(const_iterator __position, size_type __n, const value_type& __x);

      // ---- C++14 口径（矩阵 #20）：insert(const_iterator, first, last) 返回 iterator ----
      /**
       *  @brief  Inserts a range into the %list.
       *  @param  __position  A const_iterator into the %list.
       *  @param  __first  An input iterator.
       *  @param  __last   An input iterator.
       *  @return  An iterator pointing to the first element inserted
       *           (or __position).
       *
       *  This function will insert copies of the data in the range [@a
       *  first,@a last) into the %list before the location specified by
       *  @a position.
       *
       *  This operation is linear in the number of elements inserted and
       *  does not invalidate iterators and references.
       *
       *  C++14 分支用 std::_RequireInputIter SFINAE；C++98 无 SFINAE 约束，
       *  out-of-line 定义里按整数/迭代器标签分派实现同一可观察语义。
       */
      template<typename _InputIterator>
	iterator
	insert(const_iterator __position, _InputIterator __first,
	       _InputIterator __last);

      /**
       *  @brief  Remove element at given position.
       *  @param  __position  Iterator pointing to element to be erased.
       *  @return  An iterator pointing to the next element (or end()).
       *
       *  This function will erase the element at the given position and thus
       *  shorten the %list by one.
       *
       *  Due to the nature of a %list this operation can be done in
       *  constant time, and only invalidates iterators/references to
       *  the element being removed.  The user is also cautioned that
       *  this function only erases the element, and that if the element
       *  is itself a pointer, the pointed-to memory is not touched in
       *  any way.  Managing the pointer is the user's responsibility.
       */
      iterator
      // ---- C++14 口径（矩阵 #21/#22）：erase 接受 const_iterator ----
      erase(const_iterator __position);

      /**
       *  @brief  Remove a range of elements.
       *  @param  __first  Iterator pointing to the first element to be erased.
       *  @param  __last  Iterator pointing to one past the last element to be
       *                erased.
       *  @return  An iterator pointing to the element pointed to by @a last
       *           prior to erasing (or end()).
       *
       *  This function will erase the elements in the range @a
       *  [first,last) and shorten the %list accordingly.
       *
       *  This operation is linear time in the size of the range and only
       *  invalidates iterators/references to the element being removed.
       *  The user is also cautioned that this function only erases the
       *  elements, and that if the elements themselves are pointers, the
       *  pointed-to memory is not touched in any way.  Managing the pointer
       *  is the user's responsibility.
       */
      iterator
      erase(const_iterator __first, const_iterator __last)
      {
	while (__first != __last)
	  __first = erase(__first);
	return __last._M_const_cast();
      }

      /**
       *  @brief  Swaps data with another %list.
       *  @param  __x  A %list of the same element and allocator types.
       *
       *  This exchanges the elements between two lists in constant
       *  time.  Note that the global ::cxx14::swap() function is
       *  specialized such that ::cxx14::swap(l1,l2) will feed to this
       *  function.
       */
      void
      swap(list& __x) 
      {
	__detail::_List_node_base::swap(this->_M_impl._M_node,
				        __x._M_impl._M_node);

	size_t __xsize = __x._M_get_size();
	__x._M_set_size(this->_M_get_size());
	this->_M_set_size(__xsize);

	_Node_alloc_traits::_S_on_swap(this->_M_get_Node_allocator(),
                                       __x._M_get_Node_allocator());
      }

      /**
       *  Erases all the elements.  Note that this function only erases
       *  the elements, and that if the elements themselves are
       *  pointers, the pointed-to memory is not touched in any way.
       *  Managing the pointer is the user's responsibility.
       */
      void
      clear() 
      {
        _Base::_M_clear();
        _Base::_M_init();
      }

      // [23.2.2.4] list operations
      /**
       *  @brief  Insert contents of another %list.
       *  @param  __position  Iterator referencing the element to insert before.
       *  @param  __x  Source list.
       *
       *  The elements of @a __x are inserted in constant time in front of
       *  the element referenced by @a __position.  @a __x becomes an empty
       *  list.
       *
       *  Requires this != @a __x.
       */
      // ---- C++14 口径（矩阵 #23）：splice 的位置/迭代器参数改为 const_iterator ----
      // C++14 选中分支有 list&& 与 list& 两个重载；本库以 list& 真实体 + tag<list>
      // 载体承载 list&&（tag 便捷入口见「C++98 扩展」区）。
      void
      splice(const_iterator __position, list& __x)
      {
	// C++14 允许自 splice：整表自 splice 是 no-op（GCC C++98 分支要求
	// this != &__x，此处补上边界守卫以对齐 C++14）。
	if (this == &__x)
	  return;
	if (!__x.empty())
	  {
	    _M_check_equal_allocators(__x);

	    this->_M_transfer(__position._M_const_cast(),
			      __x.begin(), __x.end());

	    this->_M_inc_size(__x._M_get_size());
	    __x._M_set_size(0);
	  }
      }

      // C++14 分支（矩阵 #24）的 splice(const_iterator, list&&)：由「C++98 扩展」区
      // 的 tag<list> 重载落地。

      /**
       *  @brief  Insert element from another %list.
       *  @param  __position  Const_iterator referencing the element to
       *                      insert before.
       *  @param  __x  Source list.
       *  @param  __i  Const_iterator referencing the element to move.
       *
       *  Removes the element in list @a __x referenced by @a __i and
       *  inserts it into the current list before @a __position.
       */
      void
      splice(const_iterator __position, list& __x, const_iterator __i)
      {
	iterator __j = __i._M_const_cast();
	++__j;
	if (__position == __i || __position == __j)
	  return;

	if (this != cxx14::addressof(__x))
	  _M_check_equal_allocators(__x);

	this->_M_transfer(__position._M_const_cast(),
			  __i._M_const_cast(), __j);

	this->_M_inc_size(1);
	__x._M_dec_size(1);
      }

      // C++14 分支（矩阵 #26）的 splice(const_iterator, list&&, const_iterator)：
      // 由「C++98 扩展」区的 tag<list> 重载落地。

      /**
       *  @brief  Insert range from another %list.
       *  @param  __position  Const_iterator referencing the element to
       *                      insert before.
       *  @param  __x  Source list.
       *  @param  __first  Const_iterator referencing the start of range in x.
       *  @param  __last  Const_iterator referencing the end of range in x.
       *
       *  Removes elements in the range [__first,__last) and inserts them
       *  before @a __position in constant time.
       *
       *  Undefined if @a __position is in [__first,__last).
       */
      void
      splice(const_iterator __position, list& __x, const_iterator __first,
	     const_iterator __last)
      {
	if (__first != __last)
	  {
	    if (this != cxx14::addressof(__x))
	      _M_check_equal_allocators(__x);

	    size_t __n = this->_M_distance(__first._M_node, __last._M_node);
	    this->_M_inc_size(__n);
	    __x._M_dec_size(__n);

	    this->_M_transfer(__position._M_const_cast(),
			      __first._M_const_cast(),
			      __last._M_const_cast());
	  }
      }

      // C++14 分支（矩阵 #28）的 splice(const_iterator, list&&, const_iterator,
      // const_iterator)：由「C++98 扩展」区的 tag<list> 重载落地。

      /**
       *  @brief  Remove all elements equal to value.
       *  @param  __value  The value to remove.
       *
       *  Removes every element in the list equal to @a value.
       *  Remaining elements stay in list order.  Note that this
       *  function only erases the elements, and that if the elements
       *  themselves are pointers, the pointed-to memory is not
       *  touched in any way.  Managing the pointer is the user's
       *  responsibility.
       */
      void
      remove(const _Tp& __value);

      /**
       *  @brief  Remove all elements satisfying a predicate.
       *  @tparam  _Predicate  Unary predicate function or object.
       *
       *  Removes every element in the list for which the predicate
       *  returns true.  Remaining elements stay in list order.  Note
       *  that this function only erases the elements, and that if the
       *  elements themselves are pointers, the pointed-to memory is
       *  not touched in any way.  Managing the pointer is the user's
       *  responsibility.
       */
      template<typename _Predicate>
        void
        remove_if(_Predicate);

      /**
       *  @brief  Remove consecutive duplicate elements.
       *
       *  For each consecutive set of elements with the same value,
       *  remove all but the first one.  Remaining elements stay in
       *  list order.  Note that this function only erases the
       *  elements, and that if the elements themselves are pointers,
       *  the pointed-to memory is not touched in any way.  Managing
       *  the pointer is the user's responsibility.
       */
      void
      unique();

      /**
       *  @brief  Remove consecutive elements satisfying a predicate.
       *  @tparam _BinaryPredicate  Binary predicate function or object.
       *
       *  For each consecutive set of elements [first,last) that
       *  satisfy predicate(first,i) where i is an iterator in
       *  [first,last), remove all but the first one.  Remaining
       *  elements stay in list order.  Note that this function only
       *  erases the elements, and that if the elements themselves are
       *  pointers, the pointed-to memory is not touched in any way.
       *  Managing the pointer is the user's responsibility.
       */
      template<typename _BinaryPredicate>
        void
        unique(_BinaryPredicate);

      /**
       *  @brief  Merge sorted lists.
       *  @param  __x  Sorted list to merge.
       *
       *  Assumes that both @a __x and this list are sorted according to
       *  operator<().  Merges elements of @a __x into this list in
       *  sorted order, leaving @a __x empty when complete.  Elements in
       *  this list precede elements in @a __x that are equal.
       */
      // C++14 口径（矩阵 #29）：merge(list&) 为真实体；merge(list&&) 由
      // 「C++98 扩展」区的 tag<list> 重载落地。
      void
      merge(list& __x);

      /**
       *  @brief  Merge sorted lists according to comparison function.
       *  @tparam _StrictWeakOrdering Comparison function defining
       *  sort order.
       *  @param  __x  Sorted list to merge.
       *  @param  __comp  Comparison functor.
       *
       *  Assumes that both @a __x and this list are sorted according to
       *  StrictWeakOrdering.  Merges elements of @a __x into this list
       *  in sorted order, leaving @a __x empty when complete.  Elements
       *  in this list precede elements in @a __x that are equivalent
       *  according to StrictWeakOrdering().
       */
      // C++14 口径（矩阵 #30）：merge(list&, comp) 为真实体；merge(list&&, comp)
      // 由「C++98 扩展」区的 tag<list> 重载落地。
      template<typename _StrictWeakOrdering>
        void
        merge(list& __x, _StrictWeakOrdering __comp);

      /**
       *  @brief  Reverse the elements in list.
       *
       *  Reverse the order of elements in the list in linear time.
       */
      void
      reverse() 
      { this->_M_impl._M_node._M_reverse(); }

      /**
       *  @brief  Sort the elements.
       *
       *  Sorts the elements of this list in NlogN time.  Equivalent
       *  elements remain in list order.
       */
      void
      sort();

      /**
       *  @brief  Sort the elements according to comparison function.
       *
       *  Sorts the elements of this list in NlogN time.  Equivalent
       *  elements remain in list order.
       */
      template<typename _StrictWeakOrdering>
        void
        sort(_StrictWeakOrdering);

    protected:
      // Internal constructor functions follow.

      // Called by the range constructor to implement [23.1.1]/9

      // _GLIBCXX_RESOLVE_LIB_DEFECTS
      // 438. Ambiguity in the "do the right thing" clause
      template<typename _Integer>
        void
        _M_initialize_dispatch(_Integer __n, _Integer __x, __true_type)
        { _M_fill_initialize(static_cast<size_type>(__n), __x); }

      // Called by the range constructor to implement [23.1.1]/9
      template<typename _InputIterator>
        void
        _M_initialize_dispatch(_InputIterator __first, _InputIterator __last,
			       __false_type)
        {
	  for (; __first != __last; ++__first)
	    // C++14 分支用 emplace_back(*__first)；与 push_back(*__first) 在本处
	    // （*__first 为左值、经 const& 构造）语义等价，按选中分支保留 emplace 写法
	    // （矩阵 #31）。
	    emplace_back(*__first);
	}

      // Called by list(n,v,a), and the range constructor when it turns out
      // to be the same thing.
      void
      _M_fill_initialize(size_type __n, const value_type& __x)
      {
	for (; __n; --__n)
	  push_back(__x);
      }

      // ---- C++14 口径（矩阵 #32）：默认构造初始化 / resize 追加 ----
      // Called by list(n).
      void
      _M_default_initialize(size_type __n)
      {
	for (; __n; --__n)
	  emplace_back();
      }

      // Called by resize(sz).
      void
      _M_default_append(size_type __n);

      // Internal assign functions follow.

      // Called by the range assign to implement [23.1.1]/9

      // _GLIBCXX_RESOLVE_LIB_DEFECTS
      // 438. Ambiguity in the "do the right thing" clause
      template<typename _Integer>
        void
        _M_assign_dispatch(_Integer __n, _Integer __val, __true_type)
        { _M_fill_assign(__n, __val); }

      // Called by the range assign to implement [23.1.1]/9
      template<typename _InputIterator>
        void
        _M_assign_dispatch(_InputIterator __first, _InputIterator __last,
			   __false_type);

      // Called by assign(n,t), and the range assign when it turns out
      // to be the same thing.
      void
      _M_fill_assign(size_type __n, const value_type& __val);

      // insert(const_iterator, first, last) 的整数/迭代器标签分派
      // （替代 C++14 的 _RequireInputIter SFINAE 约束，可观察语义等价）。
      template<typename _Integer>
        iterator
        _M_insert_dispatch(const_iterator __position, _Integer __n,
			   _Integer __x, __true_type)
        {
	  return insert(__position, static_cast<size_type>(__n),
			static_cast<value_type>(__x));
	}

      template<typename _InputIterator>
        iterator
        _M_insert_dispatch(const_iterator __position,
			   _InputIterator __first, _InputIterator __last,
			   __false_type)
        {
	  list __tmp(__first, __last, get_allocator());
	  if (!__tmp.empty())
	    {
	      iterator __it = __tmp.begin();
	      splice(__position, __tmp);
	      return __it;
	    }
	  return __position._M_const_cast();
	}


      // Moves the elements from [first,last) before position.
      void
      _M_transfer(iterator __position, iterator __first, iterator __last)
      { __position._M_node->_M_transfer(__first._M_node, __last._M_node); }

      // Inserts new element at position given and with value given.
      // C++14 分支为 template<typename... _Args> _M_insert(iterator, _Args&&...)：
      // 下列 1 元 const value_type& 重载即其 1 元实例化（内部助手，仅用于 push_*
      // 的左值路径），等价/保留（矩阵 #33）；多元素 emplace 走 0~8 元
      // _M_create_node + 直接 hook（见「C++98 扩展」区）。
      void
      _M_insert(iterator __position, const value_type& __x)
      {
        _Node* __tmp = _M_create_node(__x);
        __tmp->_M_hook(__position._M_node);
	this->_M_inc_size(1);
      }

      // Erases element at position given.
      void
      _M_erase(iterator __position) 
      {
	this->_M_dec_size(1);
        __position._M_node->_M_unhook();
        _Node* __n = static_cast<_Node*>(__position._M_node);
	// C++14 分支：destroy 走 allocator_traits（自定义分配器的 destroy 钩子生效）；
	// C++98 回退的 _Destroy 直接 ~T() 已删除（矩阵 #34）。
	_Node_alloc_traits::destroy(_M_get_Node_allocator(), __n->_M_valptr());

        _M_put_node(__n);
      }

      // To implement the splice (and merge) bits of N1599.
      void
      _M_check_equal_allocators(list& __x) 
      {
		// C++98 简化契约：默认分配器无状态；自定义分配器不等时节点交换为 UB。
	if (!(_M_get_Node_allocator() == __x._M_get_Node_allocator()))
	  CXX14_BUILTIN_ABORT();
      }

      // Used to implement resize.
      const_iterator
      _M_resize_pos(size_type& __new_size) const;

      // ---- C++14 口径（矩阵 #35）：_M_move_assign 分派 ----
      // C++14 的 _M_move_assign(list&&, true_type/false_type)：
      //   true_type  —— 清空目标后 O(1) 接管源节点（__alloc_on_move 在
      //                 propagate_on_move_assign 恒 false 的契约下为 no-op）；
      //   false_type —— 分配器相等则退化为 true_type 路径；不等则逐元素移动
      //                 （move_if_noexcept 分派：有 tag 移动入口的类型走 tag，
      //                  否则拷贝回退），源表保留被移走的元素。
      void
      _M_move_assign(list& __x, cxx14::true_type)
      {
	this->_M_clear();
	_M_steal_nodes(__x);
      }

      void
      _M_move_assign(list& __x, cxx14::false_type)
      {
	if (this->_M_get_Node_allocator() == __x._M_get_Node_allocator())
	  _M_move_assign(__x, cxx14::true_type());
	else
	  {
	    // The rvalue's allocator cannot be moved, or is not equal,
	    // so we need to individually move each element.
	    iterator __first1 = begin();
	    iterator __last1 = end();
	    iterator __first2 = __x.begin();
	    iterator __last2 = __x.end();
	    for (; __first1 != __last1 && __first2 != __last2;
		 ++__first1, ++__first2)
	      *__first1 = cxx14::move_if_noexcept(*__first2);
	    if (__first2 == __last2)
	      erase(__first1, __last1);
	    else
	      for (; __first2 != __last2; ++__first2)
		push_back(cxx14::move_if_noexcept(*__first2));
	  }
      }
    };


  /**
   *  @brief  List equality comparison.
   *  @param  __x  A %list.
   *  @param  __y  A %list of the same type as @a __x.
   *  @return  True iff the size and elements of the lists are equal.
   *
   *  This is an equivalence relation.  It is linear in the size of
   *  the lists.  Lists are considered equivalent if their sizes are
   *  equal, and if corresponding elements compare equal.
  */
  template<typename _Tp, typename _Alloc>
    inline bool
    operator==(const list<_Tp, _Alloc>& __x, const list<_Tp, _Alloc>& __y)
    {
#if 0 // _GLIBCXX_USE_CXX11_ABI=0（C++98 老 ABI 布局）
      if (__x.size() != __y.size())
	return false;
#endif

      typedef typename list<_Tp, _Alloc>::const_iterator const_iterator;
      const_iterator __end1 = __x.end();
      const_iterator __end2 = __y.end();

      const_iterator __i1 = __x.begin();
      const_iterator __i2 = __y.begin();
      while (__i1 != __end1 && __i2 != __end2 && *__i1 == *__i2)
	{
	  ++__i1;
	  ++__i2;
	}
      return __i1 == __end1 && __i2 == __end2;
    }

  /**
   *  @brief  List ordering relation.
   *  @param  __x  A %list.
   *  @param  __y  A %list of the same type as @a __x.
   *  @return  True iff @a __x is lexicographically less than @a __y.
   *
   *  This is a total ordering relation.  It is linear in the size of the
   *  lists.  The elements must be comparable with @c <.
   *
   *  See cxx14::lexicographical_compare() for how the determination is made.
  */
  template<typename _Tp, typename _Alloc>
    inline bool
    operator<(const list<_Tp, _Alloc>& __x, const list<_Tp, _Alloc>& __y)
    { return cxx14::lexicographical_compare(__x.begin(), __x.end(),
					  __y.begin(), __y.end()); }

  /// Based on operator==
  template<typename _Tp, typename _Alloc>
    inline bool
    operator!=(const list<_Tp, _Alloc>& __x, const list<_Tp, _Alloc>& __y)
    { return !(__x == __y); }

  /// Based on operator<
  template<typename _Tp, typename _Alloc>
    inline bool
    operator>(const list<_Tp, _Alloc>& __x, const list<_Tp, _Alloc>& __y)
    { return __y < __x; }

  /// Based on operator<
  template<typename _Tp, typename _Alloc>
    inline bool
    operator<=(const list<_Tp, _Alloc>& __x, const list<_Tp, _Alloc>& __y)
    { return !(__y < __x); }

  /// Based on operator<
  template<typename _Tp, typename _Alloc>
    inline bool
    operator>=(const list<_Tp, _Alloc>& __x, const list<_Tp, _Alloc>& __y)
    { return !(__x < __y); }

  /// See cxx14::list::swap().
  template<typename _Tp, typename _Alloc>
    inline void
    swap(list<_Tp, _Alloc>& __x, list<_Tp, _Alloc>& __y)
    
    { __x.swap(__y); }



#if 0 // _GLIBCXX_USE_CXX11_ABI=0（C++98 老 ABI 布局）


  // Detect when distance is used to compute the size of the whole list.
  template<typename _Tp>
    inline ptrdiff_t
    __distance(cxx14::_List_iterator<_Tp> __first,
	       cxx14::_List_iterator<_Tp> __last,
	       input_iterator_tag __tag)
    {
      typedef cxx14::_List_const_iterator<_Tp> _CIter;
      return cxx14::__distance(_CIter(__first), _CIter(__last), __tag);
    }

  template<typename _Tp>
    inline ptrdiff_t
    __distance(cxx14::_List_const_iterator<_Tp> __first,
	       cxx14::_List_const_iterator<_Tp> __last,
	       input_iterator_tag)
    {
      typedef cxx14::_List_node<size_t> _Sentinel;
      cxx14::_List_const_iterator<_Tp> __beyond = __last;
      ++__beyond;
      bool __whole = __first == __beyond;
      if (CXX14_BUILTIN_CONSTANT_P (__whole) && __whole)
	return *static_cast<const _Sentinel*>(__last._M_node)->_M_valptr();

      ptrdiff_t __n = 0;
      while (__first != __last)
	{
	  ++__first;
	  ++__n;
	}
      return __n;
    }


#endif
} // namespace cxx14



// List implementation (out of line) -*- C++ -*-

// Copyright (C) 2001-2016 Free Software Foundation, Inc.
//
// This file is part of the GNU ISO C++ Library.  This library is free
// software; you can redistribute it and/or modify it under the
// terms of the GNU General Public License as published by the
// Free Software Foundation; either version 3, or (at your option)
// any later version.

// This library is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.

// Under Section 7 of GPL version 3, you are granted additional
// permissions described in the GCC Runtime Library Exception, version
// 3.1, as published by the Free Software Foundation.

// You should have received a copy of the GNU General Public License and
// a copy of the GCC Runtime Library Exception along with this program;
// see the files COPYING3 and COPYING.RUNTIME respectively.  If not, see
// <http://www.gnu.org/licenses/>.

/*
 *
 * Copyright (c) 1994
 * Hewlett-Packard Company
 *
 * Permission to use, copy, modify, distribute and sell this software
 * and its documentation for any purpose is hereby granted without fee,
 * provided that the above copyright notice appear in all copies and
 * that both that copyright notice and this permission notice appear
 * in supporting documentation.  Hewlett-Packard Company makes no
 * representations about the suitability of this software for any
 * purpose.  It is provided "as is" without express or implied warranty.
 *
 *
 * Copyright (c) 1996,1997
 * Silicon Graphics Computer Systems, Inc.
 *
 * Permission to use, copy, modify, distribute and sell this software
 * and its documentation for any purpose is hereby granted without fee,
 * provided that the above copyright notice appear in all copies and
 * that both that copyright notice and this permission notice appear
 * in supporting documentation.  Silicon Graphics makes no
 * representations about the suitability of this software for any
 * purpose.  It is provided "as is" without express or implied warranty.
 */

/** @file bits/list.tcc
 *  This is an internal header file, included by other library headers.
 *  Do not attempt to use it directly. @headername{list}
 */


namespace cxx14
{


  template<typename _Tp, typename _Alloc>
    void
    _List_base<_Tp, _Alloc>::
    _M_clear() 
    {
      typedef _List_node<_Tp>  _Node;
      __detail::_List_node_base* __cur = _M_impl._M_node._M_next;
      while (__cur != &_M_impl._M_node)
	{
	  _Node* __tmp = static_cast<_Node*>(__cur);
	  __cur = __tmp->_M_next;
	  _Tp* __val = __tmp->_M_valptr();
	  // C++14 分支走 allocator_traits::destroy（list.tcc 矩阵 #36）。
	  _Node_alloc_traits::destroy(_M_get_Node_allocator(), __val);
	  _M_put_node(__tmp);
	}
    }

  // C++14 分支（矩阵 #37）的变参 emplace(const_iterator, _Args&&...)：
  // 由类内 0~8 元定长 emplace 重载落地（见「C++98 扩展」区），此处不重复定义。

  template<typename _Tp, typename _Alloc>
    typename list<_Tp, _Alloc>::iterator
    list<_Tp, _Alloc>::
    insert(const_iterator __position, const value_type& __x)
    {
      _Node* __tmp = _M_create_node(__x);
      __tmp->_M_hook(__position._M_const_cast()._M_node);
      this->_M_inc_size(1);
      return iterator(__tmp);
    }

  // C++14 口径（list.tcc 矩阵 #38）：insert(const_iterator, n, value) 与
  // insert(const_iterator, first, last) 均返回 iterator；后者在 C++14 用
  // _RequireInputIter 约束，本库以整数/迭代器标签分派等价落地（见类内
  // _M_insert_dispatch）。
  template<typename _Tp, typename _Alloc>
    typename list<_Tp, _Alloc>::iterator
    list<_Tp, _Alloc>::
    insert(const_iterator __position, size_type __n, const value_type& __x)
    {
      if (__n)
	{
	  list __tmp(__n, __x, get_allocator());
	  iterator __it = __tmp.begin();
	  splice(__position, __tmp);
	  return __it;
	}
      return __position._M_const_cast();
    }

  template<typename _Tp, typename _Alloc>
    template<typename _InputIterator>
      typename list<_Tp, _Alloc>::iterator
      list<_Tp, _Alloc>::
      insert(const_iterator __position, _InputIterator __first,
	     _InputIterator __last)
      {
	typedef typename cxx14::__detail::__is_integer<_InputIterator>::__type _Integral;
	return _M_insert_dispatch(__position, __first, __last, _Integral());
      }

  template<typename _Tp, typename _Alloc>
    typename list<_Tp, _Alloc>::iterator
    list<_Tp, _Alloc>::
    erase(const_iterator __position)
    {
      iterator __ret = iterator(__position._M_node->_M_next);
      _M_erase(__position._M_const_cast());
      return __ret;
    }

  // Return a const_iterator indicating the position to start inserting or
  // erasing elements (depending whether the list is growing or shrinking),
  // and set __new_size to the number of new elements that must be appended.
  // Equivalent to the following, but performed optimally:
  // if (__new_size < size()) {
  //   __new_size = 0;
  //   return cxx14::next(begin(), __new_size);
  // } else {
  //   __newsize -= size();
  //   return end();
  // }
  template<typename _Tp, typename _Alloc>
    typename list<_Tp, _Alloc>::const_iterator
    list<_Tp, _Alloc>::
    _M_resize_pos(size_type& __new_size) const
    {
      const_iterator __i;
#if 0 // _GLIBCXX_USE_CXX11_ABI=0（C++98 老 ABI 布局）
      const size_type __len = size();
      if (__new_size < __len)
	{
	  if (__new_size <= __len / 2)
	    {
	      __i = begin();
	      cxx14::advance(__i, __new_size);
	    }
	  else
	    {
	      __i = end();
	      ptrdiff_t __num_erase = __len - __new_size;
	      cxx14::advance(__i, -__num_erase);
	    }
	  __new_size = 0;
	  return __i;
	}
      else
	__i = end();
#else
      size_type __len = 0;
      for (__i = begin(); __i != end() && __len < __new_size; ++__i, ++__len)
        ;
#endif
      __new_size -= __len;
      return __i;
    }

  // ---- C++14 口径（list.tcc 矩阵 #41）：_M_default_append + resize 两个重载 ----
  template<typename _Tp, typename _Alloc>
    void
    list<_Tp, _Alloc>::
    _M_default_append(size_type __n)
    {
      size_type __i = 0;
      __try
	{
	  for (; __i < __n; ++__i)
	    emplace_back();
	}
      __catch(...)
	{
	  for (; __i; --__i)
	    pop_back();
	  __throw_exception_again;
	}
    }

  template<typename _Tp, typename _Alloc>
    void
    list<_Tp, _Alloc>::
    resize(size_type __new_size)
    {
      const_iterator __i = _M_resize_pos(__new_size);
      if (__new_size)
	_M_default_append(__new_size);
      else
        erase(__i, end());
    }

  template<typename _Tp, typename _Alloc>
    void
    list<_Tp, _Alloc>::
    resize(size_type __new_size, const value_type& __x)
    {
      const_iterator __i = _M_resize_pos(__new_size);
      if (__new_size)
        insert(end(), __new_size, __x);
      else
        erase(__i, end());
    }

  template<typename _Tp, typename _Alloc>
    list<_Tp, _Alloc>&
    list<_Tp, _Alloc>::
    operator=(const list& __x)
    {
      if (this != cxx14::addressof(__x))
	{
	  // C++14 分支（list.tcc 矩阵 #42）：propagate_on_copy_assign 时先按
	  // “分配器不等则 clear()”处理并 __alloc_on_copy。本库分配器简化契约
	  // （propagate_on_container_copy_assignment 恒 false）下该分支恒为
	  // no-op，现版拷贝赋值行为即等价，故跳过（等价/保留）。
	  _M_assign_dispatch(__x.begin(), __x.end(), __false_type());
	}
      return *this;
    }

  template<typename _Tp, typename _Alloc>
    void
    list<_Tp, _Alloc>::
    _M_fill_assign(size_type __n, const value_type& __val)
    {
      iterator __i = begin();
      for (; __i != end() && __n > 0; ++__i, --__n)
        *__i = __val;
      if (__n > 0)
        insert(end(), __n, __val);
      else
        erase(__i, end());
    }

  template<typename _Tp, typename _Alloc>
    template <typename _InputIterator>
      void
      list<_Tp, _Alloc>::
      _M_assign_dispatch(_InputIterator __first2, _InputIterator __last2,
			 __false_type)
      {
        iterator __first1 = begin();
        iterator __last1 = end();
        for (; __first1 != __last1 && __first2 != __last2;
	     ++__first1, ++__first2)
          *__first1 = *__first2;
        if (__first2 == __last2)
          erase(__first1, __last1);
        else
          insert(__last1, __first2, __last2);
      }

  template<typename _Tp, typename _Alloc>
    void
    list<_Tp, _Alloc>::
    remove(const value_type& __value)
    {
      iterator __first = begin();
      iterator __last = end();
      iterator __extra = __last;
      while (__first != __last)
	{
	  iterator __next = __first;
	  ++__next;
	  if (*__first == __value)
	    {
	      // _GLIBCXX_RESOLVE_LIB_DEFECTS
	      // 526. Is it undefined if a function in the standard changes
	      // in parameters?
	      if (cxx14::addressof(*__first) != cxx14::addressof(__value))
		_M_erase(__first);
	      else
		__extra = __first;
	    }
	  __first = __next;
	}
      if (__extra != __last)
	_M_erase(__extra);
    }

  template<typename _Tp, typename _Alloc>
    void
    list<_Tp, _Alloc>::
    unique()
    {
      iterator __first = begin();
      iterator __last = end();
      if (__first == __last)
	return;
      iterator __next = __first;
      while (++__next != __last)
	{
	  if (*__first == *__next)
	    _M_erase(__next);
	  else
	    __first = __next;
	  __next = __first;
	}
    }

  template<typename _Tp, typename _Alloc>
    void
    list<_Tp, _Alloc>::
    merge(list& __x)
    {
      // _GLIBCXX_RESOLVE_LIB_DEFECTS
      // 300. list::merge() specification incomplete
      if (this != cxx14::addressof(__x))
	{
	  _M_check_equal_allocators(__x);

	  iterator __first1 = begin();
	  iterator __last1 = end();
	  iterator __first2 = __x.begin();
	  iterator __last2 = __x.end();
	  const size_t __orig_size = __x.size();
	  __try {
	    while (__first1 != __last1 && __first2 != __last2)
	      if (*__first2 < *__first1)
		{
		  iterator __next = __first2;
		  _M_transfer(__first1, __first2, ++__next);
		  __first2 = __next;
		}
	      else
		++__first1;
	    if (__first2 != __last2)
	      _M_transfer(__last1, __first2, __last2);

	    this->_M_inc_size(__x._M_get_size());
	    __x._M_set_size(0);
	  }
	  __catch(...)
	    {
	      const size_t __dist = cxx14::distance(__first2, __last2);
	      this->_M_inc_size(__orig_size - __dist);
	      __x._M_set_size(__dist);
	      __throw_exception_again;
	    }
	}
    }

  template<typename _Tp, typename _Alloc>
    template <typename _StrictWeakOrdering>
      void
      list<_Tp, _Alloc>::
      merge(list& __x, _StrictWeakOrdering __comp)
      {
	// _GLIBCXX_RESOLVE_LIB_DEFECTS
	// 300. list::merge() specification incomplete
	if (this != cxx14::addressof(__x))
	  {
	    _M_check_equal_allocators(__x);

	    iterator __first1 = begin();
	    iterator __last1 = end();
	    iterator __first2 = __x.begin();
	    iterator __last2 = __x.end();
	    const size_t __orig_size = __x.size();
	    __try
	      {
		while (__first1 != __last1 && __first2 != __last2)
		  if (__comp(*__first2, *__first1))
		    {
		      iterator __next = __first2;
		      _M_transfer(__first1, __first2, ++__next);
		      __first2 = __next;
		    }
		  else
		    ++__first1;
		if (__first2 != __last2)
		  _M_transfer(__last1, __first2, __last2);

		this->_M_inc_size(__x._M_get_size());
		__x._M_set_size(0);
	      }
	    __catch(...)
	      {
		const size_t __dist = cxx14::distance(__first2, __last2);
		this->_M_inc_size(__orig_size - __dist);
		__x._M_set_size(__dist);
		__throw_exception_again;
	      }
	  }
      }

  template<typename _Tp, typename _Alloc>
    void
    list<_Tp, _Alloc>::
    sort()
    {
      // Do nothing if the list has length 0 or 1.
      if (this->_M_impl._M_node._M_next != &this->_M_impl._M_node
	  && this->_M_impl._M_node._M_next->_M_next != &this->_M_impl._M_node)
      {
        list __carry;
        list __tmp[64];
        list * __fill = __tmp;
        list * __counter;

	// A-R5-EXC-001：排序中途元素被 splice 到 __carry/__tmp 之后，若
	// operator< 抛异常，栈展开会销毁这些临时表（连带销毁其中元素）→ 元素丢失。
	// 对齐上游 libstdc++（GCC 15 bits/list.tcc）的 catch-后-回接修复：
	// 失败时把临时表内全部节点 splice 回 *this（splice 只改指针、不分配、
	// 不比较、不抛），再原样重抛，保证基本异常保证（不丢元素、不泄漏）。
	__try
	  {
	    do
	      {
		__carry.splice(__carry.begin(), *this, begin());

		for(__counter = __tmp;
		    __counter != __fill && !__counter->empty();
		    ++__counter)
		  {
		    __counter->merge(__carry);
		    __carry.swap(*__counter);
		  }
		__carry.swap(*__counter);
		if (__counter == __fill)
		  ++__fill;
	      }
	    while ( !empty() );

	    for (__counter = __tmp + 1; __counter != __fill; ++__counter)
	      __counter->merge(*(__counter - 1));
	    swap( *(__fill - 1) );
	  }
	__catch(...)
	  {
	    // 64 个槽全部扫一遍（异常点不同，非空槽集合不同；空表 splice 为 no-op）。
	    for (__counter = __tmp;
		 __counter != __tmp + sizeof(__tmp) / sizeof(__tmp[0]);
		 ++__counter)
	      this->splice(this->end(), *__counter);
	    this->splice(this->end(), __carry);
	    __throw_exception_again;
	  }
      }
    }

  template<typename _Tp, typename _Alloc>
    template <typename _Predicate>
      void
      list<_Tp, _Alloc>::
      remove_if(_Predicate __pred)
      {
        iterator __first = begin();
        iterator __last = end();
        while (__first != __last)
	  {
	    iterator __next = __first;
	    ++__next;
	    if (__pred(*__first))
	      _M_erase(__first);
	    __first = __next;
	  }
      }

  template<typename _Tp, typename _Alloc>
    template <typename _BinaryPredicate>
      void
      list<_Tp, _Alloc>::
      unique(_BinaryPredicate __binary_pred)
      {
        iterator __first = begin();
        iterator __last = end();
        if (__first == __last)
	  return;
        iterator __next = __first;
        while (++__next != __last)
	  {
	    if (__binary_pred(*__first, *__next))
	      _M_erase(__next);
	    else
	      __first = __next;
	    __next = __first;
	  }
      }

  template<typename _Tp, typename _Alloc>
    template <typename _StrictWeakOrdering>
      void
      list<_Tp, _Alloc>::
      sort(_StrictWeakOrdering __comp)
      {
	// Do nothing if the list has length 0 or 1.
	if (this->_M_impl._M_node._M_next != &this->_M_impl._M_node
	    && this->_M_impl._M_node._M_next->_M_next != &this->_M_impl._M_node)
	  {
	    list __carry;
	    list __tmp[64];
	    list * __fill = __tmp;
	    list * __counter;

	    // A-R5-EXC-001：比较器抛异常时，已 splice 到 __carry/__tmp 的既有元素
	    // 会随临时表的析构被销毁（数据丢失）。对齐上游 libstdc++（GCC 15
	    // bits/list.tcc）的 catch-后-回接修复：失败时把临时表内全部节点
	    // splice 回 *this（只改指针、不分配、不比较、不抛），再原样重抛，
	    // 恢复基本异常保证（不丢元素、不泄漏）。
	    __try
	      {
		do
		  {
		    __carry.splice(__carry.begin(), *this, begin());

		    for(__counter = __tmp;
			__counter != __fill && !__counter->empty();
			++__counter)
		      {
			__counter->merge(__carry, __comp);
			__carry.swap(*__counter);
		      }
		    __carry.swap(*__counter);
		    if (__counter == __fill)
		      ++__fill;
		  }
		while ( !empty() );

		for (__counter = __tmp + 1; __counter != __fill; ++__counter)
		  __counter->merge(*(__counter - 1), __comp);
		swap(*(__fill - 1));
	      }
	    __catch(...)
	      {
		// 64 个槽全部扫一遍（异常点不同，非空槽集合不同；空表 splice 为 no-op）。
		for (__counter = __tmp;
		     __counter != __tmp + sizeof(__tmp) / sizeof(__tmp[0]);
		     ++__counter)
		  this->splice(this->end(), *__counter);
		this->splice(this->end(), __carry);
		__throw_exception_again;
	      }
	  }
      }


} // namespace cxx14



namespace cxx14
{
namespace __detail
{

inline void
_List_node_base::swap(_List_node_base& __x, _List_node_base& __y)
{
	if (__x._M_next != &__x)
	{
		if (__y._M_next != &__y)
		{
			// Both __x and __y are not empty.
			_List_node_base* __tmp_next = __x._M_next;
			__x._M_next = __y._M_next;
			__y._M_next = __tmp_next;
			_List_node_base* __tmp_prev = __x._M_prev;
			__x._M_prev = __y._M_prev;
			__y._M_prev = __tmp_prev;
			__x._M_next->_M_prev = __x._M_prev->_M_next = &__x;
			__y._M_next->_M_prev = __y._M_prev->_M_next = &__y;
		}
		else
		{
			// __x is not empty, __y is empty.
			__y._M_next = __x._M_next;
			__y._M_prev = __x._M_prev;
			__y._M_next->_M_prev = __y._M_prev->_M_next = &__y;
			__x._M_next = __x._M_prev = &__x;
		}
	}
	else if (__y._M_next != &__y)
	{
		// __x is empty, __y is not empty.
		__x._M_next = __y._M_next;
		__x._M_prev = __y._M_prev;
		__x._M_next->_M_prev = __x._M_prev->_M_next = &__x;
		__y._M_next = __y._M_prev = &__y;
	}
}

inline void
_List_node_base::_M_transfer(_List_node_base* const __first,
							 _List_node_base* const __last)
{
	if (__first != __last)
	{
		_List_node_base* const __first_prev = __first->_M_prev;
		_List_node_base* const __last_prev = __last->_M_prev;
		_List_node_base* const __this_prev = this->_M_prev;
		__first_prev->_M_next = __last;
		__last->_M_prev = __first_prev;
		__last_prev->_M_next = this;
		this->_M_prev = __last_prev;
		__this_prev->_M_next = __first;
		__first->_M_prev = __this_prev;
	}
}

inline void
_List_node_base::_M_reverse()
{
	_List_node_base* __tmp = this;
	do
	{
		_List_node_base* __save = __tmp->_M_next;
		__tmp->_M_next = __tmp->_M_prev;
		__tmp->_M_prev = __save;
		__tmp = __tmp->_M_prev; // old next
	}
	while (__tmp != this);
}

inline void
_List_node_base::_M_hook(_List_node_base* const __position)
{
	this->_M_next = __position;
	this->_M_prev = __position->_M_prev;
	__position->_M_prev->_M_next = this;
	__position->_M_prev = this;
}

inline void
_List_node_base::_M_unhook()
{
	_List_node_base* const __next_node = this->_M_next;
	_List_node_base* const __prev_node = this->_M_prev;
	__prev_node->_M_next = __next_node;
	__next_node->_M_prev = __prev_node;
}

} // namespace __detail
} // namespace cxx14

#endif // CXX14_CONTAINER_LIST_HPP
