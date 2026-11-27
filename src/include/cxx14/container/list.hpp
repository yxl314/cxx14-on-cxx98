// ===========================================================================
// cxx14/container/list.hpp —— C++98 版 std::list（直接改造 GCC 6.4 libstdc++）
//
// 来源：src/third_party/gcc-6.4/include/c++/6/bits/stl_list.h（1964 行）
//       + bits/list.tcc（582 行），按本库「容器支撑层」约定改造：
//   * namespace std -> cxx14；关闭 C++11 ABI 分支（_GLIBCXX_USE_CXX11_ABI=0），
//     使用 C++98 兼容的 _List_node_base 布局（不缓存 size，size() 为 O(n)）；
//   * __gnu_cxx::__alloc_traits -> cxx14::__detail::__list_alloc_traits
//     （支撑层 allocator_traits + GCC 的 rebind/select_on_copy 兼容面）；
//   * C++11 的右值引用/可变参数/initializer_list/noexcept/constexpr 分支由
//     __cplusplus 条件屏蔽——GCC 2 头本就保留 C++98 分支，逐行沿用；
//   * 分配器 construct/destroy 改走 allocator_traits（C++17 已删成员不复刻）；
//   * C++11 的 move 构造/赋值/emplace 由文件末尾「C++98 扩展」区提供：
//     move -> cxx14::tag<list> 重载；emplace -> 0~8 元定长重载
//     （cxx14::variadic::construct）；
//   * splice/sort/merge/reverse 的控制流、迭代器稳定性语义与 GCC 源码一致。
// ===========================================================================
#ifndef _CXX14_CONTAINER_LIST_HPP
#define _CXX14_CONTAINER_LIST_HPP 1

#include <cstddef>
#include <new>

#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/variadic/variadic.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/detail/container/allocator.hpp>
#include <cxx14/detail/container/memory.hpp>
#include <cxx14/detail/container/iterator.hpp>
#include <cxx14/detail/container/algorithm.hpp>
#include <cxx14/detail/container/functional.hpp>

// GCC 异常宏（C++98 异常开启/关闭两种语义，与 libstdc++ exception_defines.h 一致）。
// 用 #ifndef __try 守卫：<exception> 的 exception_defines.h 会先定义同名宏
// （deque/vector 等容器头间接包含 <stdexcept>/<exception>），直接重定义会触发
// 双编译器 0 警告硬门禁；此处复用系统定义（语义相同）。
#ifndef __try
# ifdef __EXCEPTIONS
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

	// GCC: propagate_on_container_swap 恒 false —— 交换时不触碰分配器。
	static void _S_on_swap(_Alloc &, _Alloc &) { }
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


#if __cplusplus >= 201103L
#endif

namespace cxx14
{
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
#if __cplusplus >= 201103L
      __gnu_cxx::__aligned_membuf<_Tp> _M_storage;
      _Tp*       _M_valptr()       { return _M_storage._M_ptr(); }
      _Tp const* _M_valptr() const { return _M_storage._M_ptr(); }
#else
      _Tp _M_data;
      _Tp*       _M_valptr()       { return cxx14::addressof(_M_data); }
      _Tp const* _M_valptr() const { return cxx14::addressof(_M_data); }
#endif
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

#if __cplusplus >= 201103L
	_List_impl(_Node_alloc_type&& __a) noexcept
	: _Node_alloc_type(cxx14::move(__a)), _M_node()
	{ }
#endif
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

#if __cplusplus >= 201103L
      _List_base(_List_base&& __x) noexcept
      : _M_impl(cxx14::move(__x._M_get_Node_allocator()))
      { _M_move_nodes(cxx14::move(__x)); }

      _List_base(_List_base&& __x, _Node_alloc_type&& __a)
      : _M_impl(cxx14::move(__a))
      {
	if (__x._M_get_Node_allocator() == _M_get_Node_allocator())
	  _M_move_nodes(cxx14::move(__x));
	else
	  _M_init(); // Caller must move individual elements.
      }

      void
      _M_move_nodes(_List_base&& __x)
      {
	auto* const __xnode = cxx14::addressof(__x._M_impl._M_node);
	if (__xnode->_M_next == __xnode)
	  _M_init();
	else
	  {
	    auto* const __node = cxx14::addressof(_M_impl._M_node);
	    __node->_M_next = __xnode->_M_next;
	    __node->_M_prev = __xnode->_M_prev;
	    __node->_M_next->_M_prev = __node->_M_prev->_M_next = __node;
	    _M_set_size(__x._M_get_size());
	    __x._M_init();
	  }
      }
#endif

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
       */
#if __cplusplus < 201103L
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
#else
      template<typename... _Args>
        _Node*
        _M_create_node(_Args&&... __args)
	{
	  auto __p = this->_M_get_node();
	  auto& __alloc = _M_get_Node_allocator();
	  __allocated_ptr<_Node_alloc_type> __guard{__alloc, __p};
	  _Node_alloc_traits::construct(__alloc, __p->_M_valptr(),
					cxx14::forward<_Args>(__args)...);
	  __guard = nullptr;
	  return __p;
	}
#endif


      // ===== C++98 扩展（私有）：按 tag / 0~8 个实参构造节点 =====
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
	    _Tp_alloc_traits::construct(__alloc, __p->_M_valptr(), __x);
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
#if __cplusplus >= 201103L
      noexcept(is_nothrow_default_constructible<_Node_alloc_type>::value)
#endif
      : _Base() { }

      /**
       *  @brief  Creates a %list with no elements.
       *  @param  __a  An allocator object.
       */
      explicit
      list(const allocator_type& __a) 
      : _Base(_Node_alloc_type(__a)) { }

#if __cplusplus >= 201103L
      /**
       *  @brief  Creates a %list with default constructed elements.
       *  @param  __n  The number of elements to initially create.
       *  @param  __a  An allocator object.
       *
       *  This constructor fills the %list with @a __n default
       *  constructed elements.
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
#else
      /**
       *  @brief  Creates a %list with copies of an exemplar element.
       *  @param  __n  The number of elements to initially create.
       *  @param  __value  An element to copy.
       *  @param  __a  An allocator object.
       *
       *  This constructor fills the %list with @a __n copies of @a __value.
       */
      explicit
      list(size_type __n, const value_type& __value = value_type(),
	   const allocator_type& __a = allocator_type())
      : _Base(_Node_alloc_type(__a))
      { _M_fill_initialize(__n, __value); }
#endif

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

#if __cplusplus >= 201103L
      /**
       *  @brief  %List move constructor.
       *  @param  __x  A %list of identical element and allocator types.
       *
       *  The newly-created %list contains the exact contents of @a __x.
       *  The contents of @a __x are a valid, but unspecified %list.
       */
      list(list&& __x) noexcept
      : _Base(cxx14::move(__x)) { }

      /**
       *  @brief  Builds a %list from an initializer_list
       *  @param  __l  An initializer_list of value_type.
       *  @param  __a  An allocator object.
       *
       *  Create a %list consisting of copies of the elements in the
       *  initializer_list @a __l.  This is linear in __l.size().
       */
      list(initializer_list<value_type> __l,
           const allocator_type& __a = allocator_type())
      : _Base(_Node_alloc_type(__a))
      { _M_initialize_dispatch(__l.begin(), __l.end(), __false_type()); }

      list(const list& __x, const allocator_type& __a)
      : _Base(_Node_alloc_type(__a))
      { _M_initialize_dispatch(__x.begin(), __x.end(), __false_type()); }

      list(list&& __x, const allocator_type& __a)
      noexcept(_Node_alloc_traits::_S_always_equal())
      : _Base(cxx14::move(__x), _Node_alloc_type(__a))
      {
	// If __x is not empty it means its allocator is not equal to __a,
	// so we need to move from each element individually.
	insert(begin(), cxx14::__make_move_if_noexcept_iterator(__x.begin()),
			cxx14::__make_move_if_noexcept_iterator(__x.end()));
      }
#endif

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
#if __cplusplus >= 201103L
      template<typename _InputIterator,
	       typename = cxx14::_RequireInputIter<_InputIterator>>
        list(_InputIterator __first, _InputIterator __last,
	     const allocator_type& __a = allocator_type())
	: _Base(_Node_alloc_type(__a))
        { _M_initialize_dispatch(__first, __last, __false_type()); }
#else
      template<typename _InputIterator>
        list(_InputIterator __first, _InputIterator __last,
	     const allocator_type& __a = allocator_type())
	: _Base(_Node_alloc_type(__a))
        { 
	  // Check whether it's an integral type.  If so, it's not an iterator.
	  typedef typename cxx14::__detail::__is_integer<_InputIterator>::__type _Integral;
	  _M_initialize_dispatch(__first, __last, _Integral());
	}
#endif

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

#if __cplusplus >= 201103L
      /**
       *  @brief  %List move assignment operator.
       *  @param  __x  A %list of identical element and allocator types.
       *
       *  The contents of @a __x are moved into this %list (without copying).
       *  @a __x is a valid, but unspecified %list
       */
      list&
      operator=(list&& __x)
      noexcept(_Node_alloc_traits::_S_nothrow_move())
      {
	constexpr bool __move_storage =
          _Node_alloc_traits::_S_propagate_on_move_assign()
          || _Node_alloc_traits::_S_always_equal();
        _M_move_assign(cxx14::move(__x), __bool_constant<__move_storage>());
	return *this;
      }

      /**
       *  @brief  %List initializer list assignment operator.
       *  @param  __l  An initializer_list of value_type.
       *
       *  Replace the contents of the %list with copies of the elements
       *  in the initializer_list @a __l.  This is linear in l.size().
       */
      list&
      operator=(initializer_list<value_type> __l)
      {
	this->assign(__l.begin(), __l.end());
	return *this;
      }
#endif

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
#if __cplusplus >= 201103L
      template<typename _InputIterator,
	       typename = cxx14::_RequireInputIter<_InputIterator>>
        void
        assign(_InputIterator __first, _InputIterator __last)
        { _M_assign_dispatch(__first, __last, __false_type()); }
#else
      template<typename _InputIterator>
        void
        assign(_InputIterator __first, _InputIterator __last)
        {
	  // Check whether it's an integral type.  If so, it's not an iterator.
	  typedef typename cxx14::__detail::__is_integer<_InputIterator>::__type _Integral;
	  _M_assign_dispatch(__first, __last, _Integral());
	}
#endif

#if __cplusplus >= 201103L
      /**
       *  @brief  Assigns an initializer_list to a %list.
       *  @param  __l  An initializer_list of value_type.
       *
       *  Replace the contents of the %list with copies of the elements
       *  in the initializer_list @a __l.  This is linear in __l.size().
       */
      void
      assign(initializer_list<value_type> __l)
      { this->assign(__l.begin(), __l.end()); }
#endif

      /// Get a copy of the memory allocation object.
      allocator_type
      get_allocator() const 
      { return allocator_type(_Base::_M_get_Node_allocator()); }

      // ===== C++98 扩展（公开）：tag 移动入口 =====
      list(const cxx14::tag<list>& __x)
      : _Base(_Node_alloc_type(__x.get()._M_get_Node_allocator()))
      { _M_steal_nodes(__x.get()); }

      list&
      operator=(const cxx14::tag<list>& __x)
      {
	if (this != &__x.get())
	  {
	    this->_M_clear();
	    _M_steal_nodes(__x.get());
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
      insert(iterator __position, const cxx14::tag<value_type>& __x)
      {
	_Node* __p = _M_create_node(__x);
	__p->_M_hook(__position._M_node);
	this->_M_inc_size(1);
	return iterator(__p);
      }

      // ===== C++98 扩展（公开）：定长 emplace（0~8 元） =====
#define CXX14_LIST_EMPLACE_0()                                                             \
      iterator emplace(iterator __position)                                                \
      {                                                                                    \
	_Node* __p = _M_create_node();                                                     \
	__p->_M_hook(__position._M_node);                                                  \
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
      iterator emplace(iterator __position, const _A1& __a1)                               \
      {                                                                                    \
	_Node* __p = _M_create_node(__a1);                                                 \
	__p->_M_hook(__position._M_node);                                                  \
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
      iterator emplace(iterator __position, const _A1& __a1, const _A2& __a2)             \
      {                                                                                    \
	_Node* __p = _M_create_node(__a1, __a2);                                           \
	__p->_M_hook(__position._M_node);                                                  \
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
      iterator emplace(iterator __position, const _A1& __a1, const _A2& __a2,              \
		       const _A3& __a3)                                                    \
      {                                                                                    \
	_Node* __p = _M_create_node(__a1, __a2, __a3);                                     \
	__p->_M_hook(__position._M_node);                                                  \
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
      iterator emplace(iterator __position, const _A1& __a1, const _A2& __a2,              \
		       const _A3& __a3, const _A4& __a4)                                  \
      {                                                                                    \
	_Node* __p = _M_create_node(__a1, __a2, __a3, __a4);                               \
	__p->_M_hook(__position._M_node);                                                  \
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
      iterator emplace(iterator __position, const _A1& __a1, const _A2& __a2,              \
		       const _A3& __a3, const _A4& __a4, const _A5& __a5)                 \
      {                                                                                    \
	_Node* __p = _M_create_node(__a1, __a2, __a3, __a4, __a5);                         \
	__p->_M_hook(__position._M_node);                                                  \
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
      iterator emplace(iterator __position, const _A1& __a1, const _A2& __a2,              \
		       const _A3& __a3, const _A4& __a4, const _A5& __a5,                 \
		       const _A6& __a6)                                                    \
      {                                                                                    \
	_Node* __p = _M_create_node(__a1, __a2, __a3, __a4, __a5, __a6);                   \
	__p->_M_hook(__position._M_node);                                                  \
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
      iterator emplace(iterator __position, const _A1& __a1, const _A2& __a2,              \
		       const _A3& __a3, const _A4& __a4, const _A5& __a5,                 \
		       const _A6& __a6, const _A7& __a7)                                  \
      {                                                                                    \
	_Node* __p = _M_create_node(__a1, __a2, __a3, __a4, __a5, __a6, __a7);             \
	__p->_M_hook(__position._M_node);                                                  \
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
      iterator emplace(iterator __position, const _A1& __a1, const _A2& __a2,              \
		       const _A3& __a3, const _A4& __a4, const _A5& __a5,                 \
		       const _A6& __a6, const _A7& __a7, const _A8& __a8)                 \
      {                                                                                    \
	_Node* __p = _M_create_node(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);       \
	__p->_M_hook(__position._M_node);                                                  \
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

      // ===== C++98 扩展（公开）：tag 版 splice / merge 便捷入口 =====
      void splice(iterator __position, const cxx14::tag<list>& __x)
      { splice(__position, __x.get()); }

      void splice(iterator __position, const cxx14::tag<list>& __x, iterator __i)
      { splice(__position, __x.get(), __i); }

      void splice(iterator __position, const cxx14::tag<list>& __x,
		  iterator __first, iterator __last)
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

#if __cplusplus >= 201103L
      /**
       *  Returns a read-only (constant) iterator that points to the
       *  first element in the %list.  Iteration is done in ordinary
       *  element order.
       */
      const_iterator
      cbegin() const noexcept
      { return const_iterator(this->_M_impl._M_node._M_next); }

      /**
       *  Returns a read-only (constant) iterator that points one past
       *  the last element in the %list.  Iteration is done in ordinary
       *  element order.
       */
      const_iterator
      cend() const noexcept
      { return const_iterator(&this->_M_impl._M_node); }

      /**
       *  Returns a read-only (constant) reverse iterator that points to
       *  the last element in the %list.  Iteration is done in reverse
       *  element order.
       */
      const_reverse_iterator
      crbegin() const noexcept
      { return const_reverse_iterator(end()); }

      /**
       *  Returns a read-only (constant) reverse iterator that points to one
       *  before the first element in the %list.  Iteration is done in reverse
       *  element order.
       */
      const_reverse_iterator
      crend() const noexcept
      { return const_reverse_iterator(begin()); }
#endif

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

#if __cplusplus >= 201103L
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
#else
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
      resize(size_type __new_size, value_type __x = value_type());
#endif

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

#if __cplusplus >= 201103L
      void
      push_front(value_type&& __x)
      { this->_M_insert(begin(), cxx14::move(__x)); }

      template<typename... _Args>
        void
        emplace_front(_Args&&... __args)
        { this->_M_insert(begin(), cxx14::forward<_Args>(__args)...); }
#endif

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

#if __cplusplus >= 201103L
      void
      push_back(value_type&& __x)
      { this->_M_insert(end(), cxx14::move(__x)); }

      template<typename... _Args>
        void
        emplace_back(_Args&&... __args)
        { this->_M_insert(end(), cxx14::forward<_Args>(__args)...); }
#endif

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

#if __cplusplus >= 201103L
      /**
       *  @brief  Constructs object in %list before specified iterator.
       *  @param  __position  A const_iterator into the %list.
       *  @param  __args  Arguments.
       *  @return  An iterator that points to the inserted data.
       *
       *  This function will insert an object of type T constructed
       *  with T(cxx14::forward<Args>(args)...) before the specified
       *  location.  Due to the nature of a %list this operation can
       *  be done in constant time, and does not invalidate iterators
       *  and references.
       */
      template<typename... _Args>
        iterator
        emplace(const_iterator __position, _Args&&... __args);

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
#else
      /**
       *  @brief  Inserts given value into %list before specified iterator.
       *  @param  __position  An iterator into the %list.
       *  @param  __x  Data to be inserted.
       *  @return  An iterator that points to the inserted data.
       *
       *  This function will insert a copy of the given value before
       *  the specified location.  Due to the nature of a %list this
       *  operation can be done in constant time, and does not
       *  invalidate iterators and references.
       */
      iterator
      insert(iterator __position, const value_type& __x);
#endif

#if __cplusplus >= 201103L
      /**
       *  @brief  Inserts given rvalue into %list before specified iterator.
       *  @param  __position  A const_iterator into the %list.
       *  @param  __x  Data to be inserted.
       *  @return  An iterator that points to the inserted data.
       *
       *  This function will insert a copy of the given rvalue before
       *  the specified location.  Due to the nature of a %list this
       *  operation can be done in constant time, and does not
       *  invalidate iterators and references.
        */
      iterator
      insert(const_iterator __position, value_type&& __x)
      { return emplace(__position, cxx14::move(__x)); }

      /**
       *  @brief  Inserts the contents of an initializer_list into %list
       *          before specified const_iterator.
       *  @param  __p  A const_iterator into the %list.
       *  @param  __l  An initializer_list of value_type.
       *  @return  An iterator pointing to the first element inserted
       *           (or __position).
       *
       *  This function will insert copies of the data in the
       *  initializer_list @a l into the %list before the location
       *  specified by @a p.
       *
       *  This operation is linear in the number of elements inserted and
       *  does not invalidate iterators and references.
       */
      iterator
      insert(const_iterator __p, initializer_list<value_type> __l)
      { return this->insert(__p, __l.begin(), __l.end()); }
#endif

#if __cplusplus >= 201103L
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
#else
      /**
       *  @brief  Inserts a number of copies of given data into the %list.
       *  @param  __position  An iterator into the %list.
       *  @param  __n  Number of elements to be inserted.
       *  @param  __x  Data to be inserted.
       *
       *  This function will insert a specified number of copies of the
       *  given data before the location specified by @a position.
       *
       *  This operation is linear in the number of elements inserted and
       *  does not invalidate iterators and references.
       */
      void
      insert(iterator __position, size_type __n, const value_type& __x)
      {
	list __tmp(__n, __x, get_allocator());
	splice(__position, __tmp);
      }
#endif

#if __cplusplus >= 201103L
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
       */
      template<typename _InputIterator,
	       typename = cxx14::_RequireInputIter<_InputIterator>>
	iterator
	insert(const_iterator __position, _InputIterator __first,
	       _InputIterator __last);
#else
      /**
       *  @brief  Inserts a range into the %list.
       *  @param  __position  An iterator into the %list.
       *  @param  __first  An input iterator.
       *  @param  __last   An input iterator.
       *
       *  This function will insert copies of the data in the range [@a
       *  first,@a last) into the %list before the location specified by
       *  @a position.
       *
       *  This operation is linear in the number of elements inserted and
       *  does not invalidate iterators and references.
       */
      template<typename _InputIterator>
        void
        insert(iterator __position, _InputIterator __first,
	       _InputIterator __last)
        {
	  list __tmp(__first, __last, get_allocator());
	  splice(__position, __tmp);
	}
#endif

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
#if __cplusplus >= 201103L
      erase(const_iterator __position) noexcept;
#else
      erase(iterator __position);
#endif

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
#if __cplusplus >= 201103L
      erase(const_iterator __first, const_iterator __last) noexcept
#else
      erase(iterator __first, iterator __last)
#endif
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
      void
#if __cplusplus >= 201103L
      splice(const_iterator __position, list&& __x) noexcept
#else
      splice(iterator __position, list& __x)
#endif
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

#if __cplusplus >= 201103L
      void
      splice(const_iterator __position, list& __x) noexcept
      { splice(__position, cxx14::move(__x)); }
#endif

#if __cplusplus >= 201103L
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
      splice(const_iterator __position, list&& __x, const_iterator __i) noexcept
#else
      /**
       *  @brief  Insert element from another %list.
       *  @param  __position  Iterator referencing the element to insert before.
       *  @param  __x  Source list.
       *  @param  __i  Iterator referencing the element to move.
       *
       *  Removes the element in list @a __x referenced by @a __i and
       *  inserts it into the current list before @a __position.
       */
      void
      splice(iterator __position, list& __x, iterator __i)
#endif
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

#if __cplusplus >= 201103L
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
      splice(const_iterator __position, list& __x, const_iterator __i) noexcept
      { splice(__position, cxx14::move(__x), __i); }
#endif

#if __cplusplus >= 201103L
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
      splice(const_iterator __position, list&& __x, const_iterator __first,
	     const_iterator __last) noexcept
#else
      /**
       *  @brief  Insert range from another %list.
       *  @param  __position  Iterator referencing the element to insert before.
       *  @param  __x  Source list.
       *  @param  __first  Iterator referencing the start of range in x.
       *  @param  __last  Iterator referencing the end of range in x.
       *
       *  Removes elements in the range [__first,__last) and inserts them
       *  before @a __position in constant time.
       *
       *  Undefined if @a __position is in [__first,__last).
       */
      void
      splice(iterator __position, list& __x, iterator __first,
	     iterator __last)
#endif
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

#if __cplusplus >= 201103L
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
	     const_iterator __last) noexcept
      { splice(__position, cxx14::move(__x), __first, __last); }
#endif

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
#if __cplusplus >= 201103L
      void
      merge(list&& __x);

      void
      merge(list& __x)
      { merge(cxx14::move(__x)); }
#else
      void
      merge(list& __x);
#endif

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
#if __cplusplus >= 201103L
      template<typename _StrictWeakOrdering>
        void
        merge(list&& __x, _StrictWeakOrdering __comp);

      template<typename _StrictWeakOrdering>
        void
        merge(list& __x, _StrictWeakOrdering __comp)
        { merge(cxx14::move(__x), __comp); }
#else
      template<typename _StrictWeakOrdering>
        void
        merge(list& __x, _StrictWeakOrdering __comp);
#endif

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
#if __cplusplus >= 201103L
	    emplace_back(*__first);
#else
	    push_back(*__first);
#endif
	}

      // Called by list(n,v,a), and the range constructor when it turns out
      // to be the same thing.
      void
      _M_fill_initialize(size_type __n, const value_type& __x)
      {
	for (; __n; --__n)
	  push_back(__x);
      }

#if __cplusplus >= 201103L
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
#endif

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


      // Moves the elements from [first,last) before position.
      void
      _M_transfer(iterator __position, iterator __first, iterator __last)
      { __position._M_node->_M_transfer(__first._M_node, __last._M_node); }

      // Inserts new element at position given and with value given.
#if __cplusplus < 201103L
      void
      _M_insert(iterator __position, const value_type& __x)
      {
        _Node* __tmp = _M_create_node(__x);
        __tmp->_M_hook(__position._M_node);
	this->_M_inc_size(1);
      }
#else
     template<typename... _Args>
       void
       _M_insert(iterator __position, _Args&&... __args)
       {
	 _Node* __tmp = _M_create_node(cxx14::forward<_Args>(__args)...);
	 __tmp->_M_hook(__position._M_node);
	 this->_M_inc_size(1);
       }
#endif

      // Erases element at position given.
      void
      _M_erase(iterator __position) 
      {
	this->_M_dec_size(1);
        __position._M_node->_M_unhook();
        _Node* __n = static_cast<_Node*>(__position._M_node);
#if __cplusplus >= 201103L
	_Node_alloc_traits::destroy(_M_get_Node_allocator(), __n->_M_valptr());
#else
	cxx14::detail::container::_Destroy(__n->_M_valptr());
#endif

        _M_put_node(__n);
      }

      // To implement the splice (and merge) bits of N1599.
      void
      _M_check_equal_allocators(list& __x) 
      {
		// C++98 简化契约：默认分配器无状态；自定义分配器不等时节点交换为 UB。
	if (!(_M_get_Node_allocator() == __x._M_get_Node_allocator()))
	  __builtin_abort();
      }

      // Used to implement resize.
      const_iterator
      _M_resize_pos(size_type& __new_size) const;

#if __cplusplus >= 201103L
      void
      _M_move_assign(list&& __x, true_type) noexcept
      {
	this->_M_clear();
	if (__x.empty())
	  this->_M_init();
	else
	  {
	    this->_M_impl._M_node._M_next = __x._M_impl._M_node._M_next;
	    this->_M_impl._M_node._M_next->_M_prev = &this->_M_impl._M_node;
	    this->_M_impl._M_node._M_prev = __x._M_impl._M_node._M_prev;
	    this->_M_impl._M_node._M_prev->_M_next = &this->_M_impl._M_node;
	    this->_M_set_size(__x._M_get_size());
	    __x._M_init();
	  }
        cxx14::__alloc_on_move(this->_M_get_Node_allocator(),
                             __x._M_get_Node_allocator());
      }

      void
      _M_move_assign(list&& __x, false_type)
      {
	if (__x._M_get_Node_allocator() == this->_M_get_Node_allocator())
          _M_move_assign(cxx14::move(__x), true_type{});
        else
	  // The rvalue's allocator cannot be moved, or is not equal,
	  // so we need to individually move each element.
	  _M_assign_dispatch(cxx14::__make_move_if_noexcept_iterator(__x.begin()),
			     cxx14::__make_move_if_noexcept_iterator(__x.end()),
			     __false_type{});
      }
#endif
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
      if (__builtin_constant_p (__whole) && __whole)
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
#if __cplusplus >= 201103L
	  _Node_alloc_traits::destroy(_M_get_Node_allocator(), __val);
#else
	  cxx14::detail::container::_Destroy(__val);
#endif
	  _M_put_node(__tmp);
	}
    }

#if __cplusplus >= 201103L
  template<typename _Tp, typename _Alloc>
    template<typename... _Args>
      typename list<_Tp, _Alloc>::iterator
      list<_Tp, _Alloc>::
      emplace(const_iterator __position, _Args&&... __args)
      {
	_Node* __tmp = _M_create_node(cxx14::forward<_Args>(__args)...);
	__tmp->_M_hook(__position._M_const_cast()._M_node);
	this->_M_inc_size(1);
	return iterator(__tmp);
      }
#endif

  template<typename _Tp, typename _Alloc>
    typename list<_Tp, _Alloc>::iterator
    list<_Tp, _Alloc>::
#if __cplusplus >= 201103L
    insert(const_iterator __position, const value_type& __x)
#else
    insert(iterator __position, const value_type& __x)
#endif
    {
      _Node* __tmp = _M_create_node(__x);
      __tmp->_M_hook(__position._M_const_cast()._M_node);
      this->_M_inc_size(1);
      return iterator(__tmp);
    }

#if __cplusplus >= 201103L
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
    template<typename _InputIterator, typename>
      typename list<_Tp, _Alloc>::iterator
      list<_Tp, _Alloc>::
      insert(const_iterator __position, _InputIterator __first,
	     _InputIterator __last)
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
#endif

  template<typename _Tp, typename _Alloc>
    typename list<_Tp, _Alloc>::iterator
    list<_Tp, _Alloc>::
#if __cplusplus >= 201103L
    erase(const_iterator __position) noexcept
#else
    erase(iterator __position)
#endif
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

#if __cplusplus >= 201103L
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
#else
  template<typename _Tp, typename _Alloc>
    void
    list<_Tp, _Alloc>::
    resize(size_type __new_size, value_type __x)
    {
      const_iterator __i = _M_resize_pos(__new_size);
      if (__new_size)
        insert(end(), __new_size, __x);
      else
        erase(__i._M_const_cast(), end());
    }
#endif

  template<typename _Tp, typename _Alloc>
    list<_Tp, _Alloc>&
    list<_Tp, _Alloc>::
    operator=(const list& __x)
    {
      if (this != cxx14::addressof(__x))
	{
#if __cplusplus >= 201103L
	  if (_Node_alloc_traits::_S_propagate_on_copy_assign())
	    {
              auto& __this_alloc = this->_M_get_Node_allocator();
              auto& __that_alloc = __x._M_get_Node_allocator();
              if (!_Node_alloc_traits::_S_always_equal()
	          && __this_alloc != __that_alloc)
	        {
		  // replacement allocator cannot free existing storage
		  clear();
		}
	      cxx14::__alloc_on_copy(__this_alloc, __that_alloc);
            }
#endif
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
#if __cplusplus >= 201103L
    merge(list&& __x)
#else
    merge(list& __x)
#endif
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
#if __cplusplus >= 201103L
      merge(list&& __x, _StrictWeakOrdering __comp)
#else
      merge(list& __x, _StrictWeakOrdering __comp)
#endif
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

#endif // _CXX14_CONTAINER_LIST_HPP
