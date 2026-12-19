// 版权与许可 —— 本文件改造自 GCC 6.4 libstdc++ <对应 GCC 6.4 libstdc++ 头>（third_party 只读参考），
// 属 GNU ISO C++ Library 的衍生作品，版权与许可随原文件：
//
// Copyright (C) 2001-2016 Free Software Foundation, Inc.
//
// This file is part of the GNU ISO C++ Library.  This library is free
// software; you can redistribute it and/or modify it under the terms of the
// GNU General Public License as published by the Free Software Foundation;
// either version 3, or (at your option) any later version.
//
// This library is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// Under Section 7 of GPL version 3, you are granted additional permissions
// described in the GCC Runtime Library Exception, version 3.1, as published
// by the Free Software Foundation.
//
// You should have received a copy of the GNU General Public License and
// a copy of the GCC Runtime Library Exception along with this program;
// see the files COPYING3 and COPYING.RUNTIME respectively.  If not, see
// <http://www.gnu.org/licenses/>.
//
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
//
// cxx14/container/forward_list.hpp —— C++98 版 std::forward_list
//
// 来源：third_party/gcc-6.4/include/c++/6/bits/forward_list.h +
// bits/forward_list.tcc。GCC 6.4 该头是 C++14 专用实现（无 C++98 回退版本）：
// 本文件**逐段拷贝 C++14 实现**后做设施替换，保留 GCC 的类名/成员/注释/控制流
// （_Fwd_list_node_base/_Fwd_list_node/_Fwd_list_iterator/_Fwd_list_const_iterator/
// _Fwd_list_base/_Fwd_list_impl/forward_list 及全部 Doxygen 注释）。
//
// C++11/14 设施 -> 本库 C++98 等效能力：
//   * 右值引用/移动：move 构造/赋值、push_front(_Tp&&)、insert_after(pos,_Tp&&)、
//     splice_after/merge 的 rvalue 重载 -> cxx14::tag<T> 重载；std::move/std::forward
//     -> cxx14::move/fwd；move+allocator 构造在分配器不等时逐元素 tag 移动；
//   * 变参模板 emplace_front/emplace_after/_M_create_node/_M_insert_after
//     -> 0~8 元定长重载（底层 cxx14::variadic::construct，经
//     allocator_traits::construct 定长接口）；
//   * noexcept/constexpr/= default/= delete/using/auto/decltype 清除或改写；
//   * initializer_list 接口不实现（C++98 无法模拟）；C++17 废弃接口不实现；
//   * allocator_traits/uninitialized_* -> detail/container 支撑层；
//     GCC 的 __aligned_buffer -> cxx14::aligned_storage；
//   * 区间构造/assign/insert_after 用整数/迭代器标签分派替代 _RequireInputIter
//     与 is_assignable 表达式 SFINAE（C++98 无表达式 SFINAE，与 list 一致）。
//
// B 类边界（C++98 载体，必须按此使用才可移植）：
//   1) emplace 族变参上限 0~8 元（variadic::construct 定长展开），第 9 个
//      实参必须编译失败（负向用例固化）；超出请显式构造 value_type 再插入；
//   2) C++11 右值重载一律改为 cxx14::tag<T> 载体：调用点写 cxx14::move(x)
//      才会命中移动/载体重载，否则按 const T& 拷贝（运行时语义一致，无隐式
//      右值推导）；
//   3) 不提供 initializer_list 构造/插入、容器级 constexpr 求值（C 类）；
//      透明比较器查找需比较器自带 `is_transparent`（SFINAE，见有序关联容器）。
#ifndef CXX14_CONTAINER_FORWARD_LIST_HPP
#define CXX14_CONTAINER_FORWARD_LIST_HPP 1


#include <cxx14/detail/platform/compiler/noexcept_spec.hpp>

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

namespace cxx14
{
  namespace detail
  {
  namespace container
  {

  // tag<T> 移动载体的就地构造分派（forward_list 版；与 list.hpp 同规则）：
  //   * T 提供 tag<T> 移动构造 -> 直接以 tag 构造（真正转移）；
  //   * 否则 -> 以 tag 持有的对象拷贝构造（C++14 T(std::move(x)) 的退化形态）。
  template <typename _Alloc, typename _Tp>
  inline void
  __fwd_list_construct_tag_impl(_Alloc &__a, _Tp *__p,
				const cxx14::tag<_Tp> &__x, cxx14::true_type)
  {
	allocator_traits<_Alloc>::construct(__a, __p, __x);
  }

  template <typename _Alloc, typename _Tp>
  inline void
  __fwd_list_construct_tag_impl(_Alloc &__a, _Tp *__p,
				const cxx14::tag<_Tp> &__x, cxx14::false_type)
  {
	allocator_traits<_Alloc>::construct(__a, __p, __x.get());
  }

  template <typename _Alloc, typename _Tp>
  inline void
  __fwd_list_construct_tag(_Alloc &__a, _Tp *__p, const cxx14::tag<_Tp> &__x)
  {
	__fwd_list_construct_tag_impl(
		__a, __p, __x,
		cxx14::integral_constant<bool,
			cxx14::move_detail::has_tag_ctor<_Tp>::value != 0>());
  }

  } // namespace container
  } // namespace detail

namespace __detail
{

// 支撑层 allocator_traits 补 GCC __alloc_traits 的兼容面（rebind 等）。
template <typename _Alloc>
struct __fwd_list_alloc_traits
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

	static _Alloc _S_select_on_copy(const _Alloc &__a)
	{
		return _Base::select_on_container_copy_construction(__a);
	}

	// C++14 _Alloc_traits::_S_on_swap 的等价钩子：交换分配器实例
	// （[container.requirements.general]）。
	static void _S_on_swap(_Alloc &__one, _Alloc &__two)
	{
		::cxx14::detail::container::__alloc_on_swap(__one, __two);
	}

	// GCC 6.4 __alloc_traits 的分配器传播判据/钩子：容器拷贝赋值据此传播
	// 分配器实例（[container.requirements.general]/9）。
	static bool _S_propagate_on_copy_assign()
	{
		return _Base::propagate_on_container_copy_assignment::value;
	}

	static bool _S_always_equal() { return _Base::is_always_equal::value; }

	static void _S_on_copy(_Alloc &__one, const _Alloc &__two)
	{
		::cxx14::detail::container::__alloc_on_copy(__one, __two);
	}
};

template <typename _Tp>
struct __fwd_is_integer
{
	typedef cxx14::false_type __type;
};
#define CXX14_DETAIL_FWD_INTEGRAL(_Tp) \
	template <>                         \
	struct __fwd_is_integer<_Tp>        \
	{                                   \
		typedef cxx14::true_type __type; \
	};
CXX14_DETAIL_FWD_INTEGRAL(bool)
CXX14_DETAIL_FWD_INTEGRAL(char)
CXX14_DETAIL_FWD_INTEGRAL(signed char)
CXX14_DETAIL_FWD_INTEGRAL(unsigned char)
CXX14_DETAIL_FWD_INTEGRAL(wchar_t)
CXX14_DETAIL_FWD_INTEGRAL(short)
CXX14_DETAIL_FWD_INTEGRAL(unsigned short)
CXX14_DETAIL_FWD_INTEGRAL(int)
CXX14_DETAIL_FWD_INTEGRAL(unsigned int)
CXX14_DETAIL_FWD_INTEGRAL(long)
CXX14_DETAIL_FWD_INTEGRAL(unsigned long)
#undef CXX14_DETAIL_FWD_INTEGRAL

} // namespace __detail
} // namespace cxx14

// <forward_list.h> -*- C++ -*-

// Copyright (C) 2008-2016 Free Software Foundation, Inc.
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

/** @file bits/forward_list.h
 *  This is an internal header file, included by other library headers.
 *  Do not attempt to use it directly. @headername{forward_list}
 */




namespace cxx14
{

  /**
   *  @brief  A helper basic node class for %forward_list.
   *          This is just a linked list with nothing inside it.
   *          There are purely list shuffling utility methods here.
   */
  struct _Fwd_list_node_base
  {
    _Fwd_list_node_base() : _M_next(0) { }

    _Fwd_list_node_base* _M_next;

    _Fwd_list_node_base*
    _M_transfer_after(_Fwd_list_node_base* __begin,
		      _Fwd_list_node_base* __end) 
    {
      _Fwd_list_node_base* __keep = __begin->_M_next;
      if (__end)
	{
	  __begin->_M_next = __end->_M_next;
	  __end->_M_next = _M_next;
	}
      else
	__begin->_M_next = 0;
      _M_next = __keep;
      return __end;
    }

    void
    _M_reverse_after() 
    {
      _Fwd_list_node_base* __tail = _M_next;
      if (!__tail)
	return;
      while (_Fwd_list_node_base* __temp = __tail->_M_next)
	{
	  _Fwd_list_node_base* __keep = _M_next;
	  _M_next = __temp;
	  __tail->_M_next = __temp->_M_next;
	  _M_next->_M_next = __keep;
	}
    }
  };

  /**
   *  @brief  A helper node class for %forward_list.
   *          This is just a linked list with uninitialized storage for a
   *          data value in each node.
   *          There is a sorting utility method.
   */
  template<typename _Tp>
    struct _Fwd_list_node
    : public _Fwd_list_node_base
    {
      _Fwd_list_node() : _Fwd_list_node_base() { }

      // GCC 6.4 用 __aligned_buffer<_Tp>；本库用 aligned_storage。
      typedef typename cxx14::aligned_storage<
	sizeof(_Tp), cxx14::alignment_of<_Tp>::value>::type _Storage;
      _Storage _M_storage;

      _Tp*
      _M_valptr()
      { return reinterpret_cast<_Tp*>(&_M_storage); }

      const _Tp*
      _M_valptr() const
      { return reinterpret_cast<const _Tp*>(&_M_storage); }
    };

  /**
   *   @brief A forward_list::iterator.
   * 
   *   All the functions are op overloads.
   */
  template<typename _Tp>
    struct _Fwd_list_iterator
    {
      typedef _Fwd_list_iterator<_Tp>            _Self;
      typedef _Fwd_list_node<_Tp>                _Node;

      typedef _Tp                                value_type;
      typedef _Tp*                               pointer;
      typedef _Tp&                               reference;
      typedef ptrdiff_t                          difference_type;
      typedef cxx14::forward_iterator_tag          iterator_category;

      _Fwd_list_iterator() 
      : _M_node() { }

      explicit
      _Fwd_list_iterator(_Fwd_list_node_base* __n) 
      : _M_node(__n) { }

      reference
      operator*() const 
      { return *static_cast<_Node*>(this->_M_node)->_M_valptr(); }

      pointer
      operator->() const 
      { return static_cast<_Node*>(this->_M_node)->_M_valptr(); }

      _Self&
      operator++() 
      {
        _M_node = _M_node->_M_next;
        return *this;
      }

      _Self
      operator++(int) 
      {
        _Self __tmp(*this);
        _M_node = _M_node->_M_next;
        return __tmp;
      }

      bool
      operator==(const _Self& __x) const 
      { return _M_node == __x._M_node; }

      bool
      operator!=(const _Self& __x) const 
      { return _M_node != __x._M_node; }

      _Self
      _M_next() const 
      {
        if (_M_node)
          return _Fwd_list_iterator(_M_node->_M_next);
        else
          return _Fwd_list_iterator(0);
      }

      _Fwd_list_node_base* _M_node;
    };

  /**
   *   @brief A forward_list::const_iterator.
   * 
   *   All the functions are op overloads.
   */
  template<typename _Tp>
    struct _Fwd_list_const_iterator
    {
      typedef _Fwd_list_const_iterator<_Tp>      _Self;
      typedef const _Fwd_list_node<_Tp>          _Node;
      typedef _Fwd_list_iterator<_Tp>            iterator;

      typedef _Tp                                value_type;
      typedef const _Tp*                         pointer;
      typedef const _Tp&                         reference;
      typedef ptrdiff_t                          difference_type;
      typedef cxx14::forward_iterator_tag          iterator_category;

      _Fwd_list_const_iterator() 
      : _M_node() { }

      explicit
      _Fwd_list_const_iterator(const _Fwd_list_node_base* __n)  
      : _M_node(__n) { }

      _Fwd_list_const_iterator(const iterator& __iter) 
      : _M_node(__iter._M_node) { }

      reference
      operator*() const 
      { return *static_cast<_Node*>(this->_M_node)->_M_valptr(); }

      pointer
      operator->() const 
      { return static_cast<_Node*>(this->_M_node)->_M_valptr(); }

      _Self&
      operator++() 
      {
        _M_node = _M_node->_M_next;
        return *this;
      }

      _Self
      operator++(int) 
      {
        _Self __tmp(*this);
        _M_node = _M_node->_M_next;
        return __tmp;
      }

      bool
      operator==(const _Self& __x) const 
      { return _M_node == __x._M_node; }

      bool
      operator!=(const _Self& __x) const 
      { return _M_node != __x._M_node; }

      _Self
      _M_next() const 
      {
        if (this->_M_node)
          return _Fwd_list_const_iterator(_M_node->_M_next);
        else
          return _Fwd_list_const_iterator(0);
      }

      const _Fwd_list_node_base* _M_node;
    };

  /**
   *  @brief  Forward list iterator equality comparison.
   */
  template<typename _Tp>
    inline bool
    operator==(const _Fwd_list_iterator<_Tp>& __x,
               const _Fwd_list_const_iterator<_Tp>& __y) 
    { return __x._M_node == __y._M_node; }

  /**
   *  @brief  Forward list iterator inequality comparison.
   */
  template<typename _Tp>
    inline bool
    operator!=(const _Fwd_list_iterator<_Tp>& __x,
               const _Fwd_list_const_iterator<_Tp>& __y) 
    { return __x._M_node != __y._M_node; }

  /**
   *  @brief  Base class for %forward_list.
   */
  template<typename _Tp, typename _Alloc>
    struct _Fwd_list_base
    {
    protected:
      typedef typename cxx14::detail::container::__alloc_rebind<_Alloc, _Tp>::type _Tp_alloc_type;
      typedef typename cxx14::detail::container::__alloc_rebind<
	_Alloc, _Fwd_list_node<_Tp> >::type _Node_alloc_type;
      typedef cxx14::__detail::__fwd_list_alloc_traits<_Node_alloc_type> _Node_alloc_traits;
      typedef cxx14::__detail::__fwd_list_alloc_traits<typename cxx14::detail::container::__alloc_rebind<_Alloc, _Tp>::type>
	_Tp_alloc_traits;

      struct _Fwd_list_impl 
      : public _Node_alloc_type
      {
        _Fwd_list_node_base _M_head;

        _Fwd_list_impl()
        : _Node_alloc_type(), _M_head()
        { }

        _Fwd_list_impl(const _Node_alloc_type& __a)
        : _Node_alloc_type(__a), _M_head()
        { }


      };

      _Fwd_list_impl _M_impl;

    public:
      typedef _Fwd_list_iterator<_Tp>                 iterator;
      typedef _Fwd_list_const_iterator<_Tp>           const_iterator;
      typedef _Fwd_list_node<_Tp>                     _Node;

      _Node_alloc_type&
      _M_get_Node_allocator() 
      { return this->_M_impl; }

      const _Node_alloc_type&
      _M_get_Node_allocator() const 
      { return this->_M_impl; }

      _Fwd_list_base()
      : _M_impl() { }

      _Fwd_list_base(const _Node_alloc_type& __a)
      : _M_impl(__a) { }






      ~_Fwd_list_base()
      { _M_erase_after(&_M_impl._M_head, 0); }

    protected:

      _Node*
      _M_get_node()
      {
	typename _Node_alloc_traits::pointer __ptr =
	  _Node_alloc_traits::allocate(_M_get_Node_allocator(), 1);
	return cxx14::addressof(*__ptr);
      }

#define CXX14_FWD_NODE_1(_A1)                                                          \
	template <typename _A1>                                                            \
	_Node *_M_create_node(_A1 &__a1)                                             \
	{                                                                                  \
		_Node *__node = this->_M_get_node();                                           \
		try                                                                          \
		{                                                                              \
			_Tp_alloc_type __a(this->_M_get_Node_allocator());                         \
			::new (static_cast<void *>(__node)) _Node;                                 \
			_Tp_alloc_traits::construct(__a, __node->_M_valptr(), __a1);               \
		}                                                                              \
		catch(...)                                                                   \
		{                                                                              \
			this->_M_put_node(__node);                                                 \
			throw;                                                   \
		}                                                                              \
		return __node;                                                                 \
	}
#define CXX14_FWD_NODE_2(_A1, _A2)                                                     \
	template <typename _A1, typename _A2>                                              \
	_Node *_M_create_node(_A1 &__a1, _A2 &__a2)                            \
	{                                                                                  \
		_Node *__node = this->_M_get_node();                                           \
		try                                                                          \
		{                                                                              \
			_Tp_alloc_type __a(this->_M_get_Node_allocator());                         \
			::new (static_cast<void *>(__node)) _Node;                                 \
			_Tp_alloc_traits::construct(__a, __node->_M_valptr(), __a1, __a2);         \
		}                                                                              \
		catch(...)                                                                   \
		{                                                                              \
			this->_M_put_node(__node);                                                 \
			throw;                                                   \
		}                                                                              \
		return __node;                                                                 \
	}
#define CXX14_FWD_NODE_3(_A1, _A2, _A3)                                                \
	template <typename _A1, typename _A2, typename _A3>                                \
	_Node *_M_create_node(_A1 &__a1, _A2 &__a2, _A3 &__a3)           \
	{                                                                                  \
		_Node *__node = this->_M_get_node();                                           \
		try                                                                          \
		{                                                                              \
			_Tp_alloc_type __a(this->_M_get_Node_allocator());                         \
			::new (static_cast<void *>(__node)) _Node;                                 \
			_Tp_alloc_traits::construct(__a, __node->_M_valptr(), __a1, __a2, __a3);   \
		}                                                                              \
		catch(...)                                                                   \
		{                                                                              \
			this->_M_put_node(__node);                                                 \
			throw;                                                   \
		}                                                                              \
		return __node;                                                                 \
	}
#define CXX14_FWD_NODE_4(_A1, _A2, _A3, _A4)                                           \
	template <typename _A1, typename _A2, typename _A3, typename _A4>                  \
	_Node *_M_create_node(_A1 &__a1, _A2 &__a2, _A3 &__a3,           \
						  _A4 &__a4)                                         \
	{                                                                                  \
		_Node *__node = this->_M_get_node();                                           \
		try                                                                          \
		{                                                                              \
			_Tp_alloc_type __a(this->_M_get_Node_allocator());                         \
			::new (static_cast<void *>(__node)) _Node;                                 \
			_Tp_alloc_traits::construct(__a, __node->_M_valptr(), __a1, __a2, __a3,    \
										__a4);                                             \
		}                                                                              \
		catch(...)                                                                   \
		{                                                                              \
			this->_M_put_node(__node);                                                 \
			throw;                                                   \
		}                                                                              \
		return __node;                                                                 \
	}
#define CXX14_FWD_NODE_5(_A1, _A2, _A3, _A4, _A5)                                      \
	template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>    \
	_Node *_M_create_node(_A1 &__a1, _A2 &__a2, _A3 &__a3,           \
						  _A4 &__a4, _A5 &__a5)                        \
	{                                                                                  \
		_Node *__node = this->_M_get_node();                                           \
		try                                                                          \
		{                                                                              \
			_Tp_alloc_type __a(this->_M_get_Node_allocator());                         \
			::new (static_cast<void *>(__node)) _Node;                                 \
			_Tp_alloc_traits::construct(__a, __node->_M_valptr(), __a1, __a2, __a3,    \
										__a4, __a5);                                       \
		}                                                                              \
		catch(...)                                                                   \
		{                                                                              \
			this->_M_put_node(__node);                                                 \
			throw;                                                   \
		}                                                                              \
		return __node;                                                                 \
	}
#define CXX14_FWD_NODE_6(_A1, _A2, _A3, _A4, _A5, _A6)                                 \
	template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5,    \
			  typename _A6>                                                            \
	_Node *_M_create_node(_A1 &__a1, _A2 &__a2, _A3 &__a3,           \
						  _A4 &__a4, _A5 &__a5, _A6 &__a6)       \
	{                                                                                  \
		_Node *__node = this->_M_get_node();                                           \
		try                                                                          \
		{                                                                              \
			_Tp_alloc_type __a(this->_M_get_Node_allocator());                         \
			::new (static_cast<void *>(__node)) _Node;                                 \
			_Tp_alloc_traits::construct(__a, __node->_M_valptr(), __a1, __a2, __a3,    \
										__a4, __a5, __a6);                                 \
		}                                                                              \
		catch(...)                                                                   \
		{                                                                              \
			this->_M_put_node(__node);                                                 \
			throw;                                                   \
		}                                                                              \
		return __node;                                                                 \
	}
#define CXX14_FWD_NODE_7(_A1, _A2, _A3, _A4, _A5, _A6, _A7)                            \
	template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5,    \
			  typename _A6, typename _A7>                                              \
	_Node *_M_create_node(_A1 &__a1, _A2 &__a2, _A3 &__a3,           \
						  _A4 &__a4, _A5 &__a5, _A6 &__a6,       \
						  _A7 &__a7)                                         \
	{                                                                                  \
		_Node *__node = this->_M_get_node();                                           \
		try                                                                          \
		{                                                                              \
			_Tp_alloc_type __a(this->_M_get_Node_allocator());                         \
			::new (static_cast<void *>(__node)) _Node;                                 \
			_Tp_alloc_traits::construct(__a, __node->_M_valptr(), __a1, __a2, __a3,    \
										__a4, __a5, __a6, __a7);                           \
		}                                                                              \
		catch(...)                                                                   \
		{                                                                              \
			this->_M_put_node(__node);                                                 \
			throw;                                                   \
		}                                                                              \
		return __node;                                                                 \
	}
#define CXX14_FWD_NODE_8(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8)                       \
	template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5,    \
			  typename _A6, typename _A7, typename _A8>                                \
	_Node *_M_create_node(_A1 &__a1, _A2 &__a2, _A3 &__a3,           \
						  _A4 &__a4, _A5 &__a5, _A6 &__a6,       \
						  _A7 &__a7, _A8 &__a8)                        \
	{                                                                                  \
		_Node *__node = this->_M_get_node();                                           \
		try                                                                          \
		{                                                                              \
			_Tp_alloc_type __a(this->_M_get_Node_allocator());                         \
			::new (static_cast<void *>(__node)) _Node;                                 \
			_Tp_alloc_traits::construct(__a, __node->_M_valptr(), __a1, __a2, __a3,    \
										__a4, __a5, __a6, __a7, __a8);                     \
		}                                                                              \
		catch(...)                                                                   \
		{                                                                              \
			this->_M_put_node(__node);                                                 \
			throw;                                                   \
		}                                                                              \
		return __node;                                                                 \
	}
CXX14_FWD_NODE_1(_A1)
CXX14_FWD_NODE_2(_A1, _A2)
CXX14_FWD_NODE_3(_A1, _A2, _A3)
CXX14_FWD_NODE_4(_A1, _A2, _A3, _A4)
CXX14_FWD_NODE_5(_A1, _A2, _A3, _A4, _A5)
CXX14_FWD_NODE_6(_A1, _A2, _A3, _A4, _A5, _A6)
CXX14_FWD_NODE_7(_A1, _A2, _A3, _A4, _A5, _A6, _A7)
CXX14_FWD_NODE_8(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8)
#undef CXX14_FWD_NODE_1
#undef CXX14_FWD_NODE_2
#undef CXX14_FWD_NODE_3
#undef CXX14_FWD_NODE_4
#undef CXX14_FWD_NODE_5
#undef CXX14_FWD_NODE_6
#undef CXX14_FWD_NODE_7
#undef CXX14_FWD_NODE_8

	_Node *
	_M_create_node()
	{
		_Node *__node = this->_M_get_node();
		try
		{
			_Tp_alloc_type __a(this->_M_get_Node_allocator());
			::new (static_cast<void *>(__node)) _Node;
			_Tp_alloc_traits::construct(__a, __node->_M_valptr());
		}
		catch(...)
		{
			this->_M_put_node(__node);
			throw;
		}
		return __node;
	}

	_Node *
	_M_create_node(const cxx14::tag<_Tp> &__x)
	{
		_Node *__node = this->_M_get_node();
		try
		{
			_Tp_alloc_type __a(this->_M_get_Node_allocator());
			::new (static_cast<void *>(__node)) _Node;
			::cxx14::detail::container::__fwd_list_construct_tag(
				__a, __node->_M_valptr(), __x);
		}
		catch(...)
		{
			this->_M_put_node(__node);
			throw;
		}
		return __node;
	}



#define CXX14_FWD_INSERT_1(_A1)                                                        \
	template <typename _A1>                                                            \
	_Fwd_list_node_base *_M_insert_after(const_iterator __pos, _A1 &__a1)        \
	{                                                                                  \
		_Fwd_list_node_base *__to = const_cast<_Fwd_list_node_base *>(__pos._M_node);  \
		_Node *__thing = this->_M_create_node(__a1);                                   \
		__thing->_M_next = __to->_M_next;                                              \
		__to->_M_next = __thing;                                                       \
		return __to->_M_next;                                                          \
	}
#define CXX14_FWD_INSERT_2(_A1, _A2)                                                   \
	template <typename _A1, typename _A2>                                              \
	_Fwd_list_node_base *_M_insert_after(const_iterator __pos, _A1 &__a1,        \
										 _A2 &__a2)                              \
	{                                                                                  \
		_Fwd_list_node_base *__to = const_cast<_Fwd_list_node_base *>(__pos._M_node);  \
		_Node *__thing = this->_M_create_node(__a1, __a2);                             \
		__thing->_M_next = __to->_M_next;                                              \
		__to->_M_next = __thing;                                                       \
		return __to->_M_next;                                                          \
	}
#define CXX14_FWD_INSERT_3(_A1, _A2, _A3)                                              \
	template <typename _A1, typename _A2, typename _A3>                                \
	_Fwd_list_node_base *_M_insert_after(const_iterator __pos, _A1 &__a1,        \
										 _A2 &__a2, _A3 &__a3)              \
	{                                                                                  \
		_Fwd_list_node_base *__to = const_cast<_Fwd_list_node_base *>(__pos._M_node);  \
		_Node *__thing = this->_M_create_node(__a1, __a2, __a3);                       \
		__thing->_M_next = __to->_M_next;                                              \
		__to->_M_next = __thing;                                                       \
		return __to->_M_next;                                                          \
	}
#define CXX14_FWD_INSERT_4(_A1, _A2, _A3, _A4)                                         \
	template <typename _A1, typename _A2, typename _A3, typename _A4>                  \
	_Fwd_list_node_base *_M_insert_after(const_iterator __pos, _A1 &__a1,        \
										 _A2 &__a2, _A3 &__a3,              \
										 _A4 &__a4)                               \
	{                                                                                  \
		_Fwd_list_node_base *__to = const_cast<_Fwd_list_node_base *>(__pos._M_node);  \
		_Node *__thing = this->_M_create_node(__a1, __a2, __a3, __a4);                 \
		__thing->_M_next = __to->_M_next;                                              \
		__to->_M_next = __thing;                                                       \
		return __to->_M_next;                                                          \
	}
#define CXX14_FWD_INSERT_5(_A1, _A2, _A3, _A4, _A5)                                    \
	template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>    \
	_Fwd_list_node_base *_M_insert_after(const_iterator __pos, _A1 &__a1,        \
										 _A2 &__a2, _A3 &__a3,              \
										 _A4 &__a4, _A5 &__a5)              \
	{                                                                                  \
		_Fwd_list_node_base *__to = const_cast<_Fwd_list_node_base *>(__pos._M_node);  \
		_Node *__thing = this->_M_create_node(__a1, __a2, __a3, __a4, __a5);           \
		__thing->_M_next = __to->_M_next;                                              \
		__to->_M_next = __thing;                                                       \
		return __to->_M_next;                                                          \
	}
#define CXX14_FWD_INSERT_6(_A1, _A2, _A3, _A4, _A5, _A6)                               \
	template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5,    \
			  typename _A6>                                                            \
	_Fwd_list_node_base *_M_insert_after(const_iterator __pos, _A1 &__a1,        \
										 _A2 &__a2, _A3 &__a3,              \
										 _A4 &__a4, _A5 &__a5,              \
										 _A6 &__a6)                               \
	{                                                                                  \
		_Fwd_list_node_base *__to = const_cast<_Fwd_list_node_base *>(__pos._M_node);  \
		_Node *__thing = this->_M_create_node(__a1, __a2, __a3, __a4, __a5, __a6);    \
		__thing->_M_next = __to->_M_next;                                              \
		__to->_M_next = __thing;                                                       \
		return __to->_M_next;                                                          \
	}
#define CXX14_FWD_INSERT_7(_A1, _A2, _A3, _A4, _A5, _A6, _A7)                          \
	template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5,    \
			  typename _A6, typename _A7>                                              \
	_Fwd_list_node_base *_M_insert_after(const_iterator __pos, _A1 &__a1,        \
										 _A2 &__a2, _A3 &__a3,              \
										 _A4 &__a4, _A5 &__a5,              \
										 _A6 &__a6, _A7 &__a7)              \
	{                                                                                  \
		_Fwd_list_node_base *__to = const_cast<_Fwd_list_node_base *>(__pos._M_node);  \
		_Node *__thing = this->_M_create_node(__a1, __a2, __a3, __a4, __a5, __a6,      \
											  __a7);                                   \
		__thing->_M_next = __to->_M_next;                                              \
		__to->_M_next = __thing;                                                       \
		return __to->_M_next;                                                          \
	}
#define CXX14_FWD_INSERT_8(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8)                     \
	template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5,    \
			  typename _A6, typename _A7, typename _A8>                                \
	_Fwd_list_node_base *_M_insert_after(const_iterator __pos, _A1 &__a1,        \
										 _A2 &__a2, _A3 &__a3,              \
										 _A4 &__a4, _A5 &__a5,              \
										 _A6 &__a6, _A7 &__a7,              \
										 _A8 &__a8)                               \
	{                                                                                  \
		_Fwd_list_node_base *__to = const_cast<_Fwd_list_node_base *>(__pos._M_node);  \
		_Node *__thing = this->_M_create_node(__a1, __a2, __a3, __a4, __a5, __a6,      \
											  __a7, __a8);                             \
		__thing->_M_next = __to->_M_next;                                              \
		__to->_M_next = __thing;                                                       \
		return __to->_M_next;                                                          \
	}
CXX14_FWD_INSERT_1(_A1)
CXX14_FWD_INSERT_2(_A1, _A2)
CXX14_FWD_INSERT_3(_A1, _A2, _A3)
CXX14_FWD_INSERT_4(_A1, _A2, _A3, _A4)
CXX14_FWD_INSERT_5(_A1, _A2, _A3, _A4, _A5)
CXX14_FWD_INSERT_6(_A1, _A2, _A3, _A4, _A5, _A6)
CXX14_FWD_INSERT_7(_A1, _A2, _A3, _A4, _A5, _A6, _A7)
CXX14_FWD_INSERT_8(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8)
#undef CXX14_FWD_INSERT_1
#undef CXX14_FWD_INSERT_2
#undef CXX14_FWD_INSERT_3
#undef CXX14_FWD_INSERT_4
#undef CXX14_FWD_INSERT_5
#undef CXX14_FWD_INSERT_6
#undef CXX14_FWD_INSERT_7
#undef CXX14_FWD_INSERT_8

	_Fwd_list_node_base *
	_M_insert_after(const_iterator __pos)
	{
		_Fwd_list_node_base *__to = const_cast<_Fwd_list_node_base *>(__pos._M_node);
		_Node *__thing = this->_M_create_node();
		__thing->_M_next = __to->_M_next;
		__to->_M_next = __thing;
		return __to->_M_next;
	}

	_Fwd_list_node_base *
	_M_insert_after(const_iterator __pos, const cxx14::tag<_Tp> &__x)
	{
		_Fwd_list_node_base *__to = const_cast<_Fwd_list_node_base *>(__pos._M_node);
		_Node *__thing = this->_M_create_node(__x);
		__thing->_M_next = __to->_M_next;
		__to->_M_next = __thing;
		return __to->_M_next;
	}


      void
      _M_put_node(_Node* __p)
      {
	typedef typename _Node_alloc_traits::pointer _Ptr;
	_Ptr __ptr = static_cast<_Ptr>(__p);
	_Node_alloc_traits::deallocate(_M_get_Node_allocator(), __ptr, 1);
      }

      _Fwd_list_node_base*
      _M_erase_after(_Fwd_list_node_base* __pos);

      _Fwd_list_node_base*
      _M_erase_after(_Fwd_list_node_base* __pos, 
                     _Fwd_list_node_base* __last);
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
   *  <a href="tables.html#67">sequence</a>, including the
   *  <a href="tables.html#68">optional sequence requirements</a> with the
   *  %exception of @c at and @c operator[].
   *
   *  This is a @e singly @e linked %list.  Traversal up the
   *  %list requires linear time, but adding and removing elements (or
   *  @e nodes) is done in constant time, regardless of where the
   *  change takes place.  Unlike cxx14::vector and cxx14::deque,
   *  random-access iterators are not provided, so subscripting ( @c
   *  [] ) access is not allowed.  For algorithms which only need
   *  sequential access, this lack makes no difference.
   *
   *  Also unlike the other standard containers, cxx14::forward_list provides
   *  specialized algorithms %unique to linked lists, such as
   *  splicing, sorting, and in-place reversal.
   */
  template<typename _Tp, typename _Alloc = cxx14::detail::container::allocator<_Tp> >
    class forward_list : private _Fwd_list_base<_Tp, _Alloc>
    {
    private:
      typedef _Fwd_list_base<_Tp, _Alloc>                  _Base;
      typedef _Fwd_list_node<_Tp>                          _Node;
      typedef _Fwd_list_node_base                          _Node_base;
      typedef typename _Base::_Tp_alloc_type               _Tp_alloc_type;
      typedef typename _Base::_Node_alloc_type             _Node_alloc_type;
      typedef typename _Base::_Node_alloc_traits           _Node_alloc_traits;
      typedef cxx14::__detail::__fwd_list_alloc_traits<_Tp_alloc_type>    _Alloc_traits;

    public:
      // types:
      typedef _Tp                                          value_type;
      typedef typename _Alloc_traits::pointer              pointer;
      typedef typename _Alloc_traits::const_pointer        const_pointer;
      typedef value_type&				   reference;
      typedef const value_type&				   const_reference;
 
      typedef _Fwd_list_iterator<_Tp>                      iterator;
      typedef _Fwd_list_const_iterator<_Tp>                const_iterator;
      typedef size_t                                  size_type;
      typedef ptrdiff_t                               difference_type;
      typedef _Alloc                                       allocator_type;

      // 23.3.4.2 construct/copy/destroy:

      /**
       *  @brief  Creates a %forward_list with no elements.
       */
      forward_list()
      
      : _Base()
      { }

      /**
       *  @brief  Creates a %forward_list with no elements.
       *  @param  __al  An allocator object.
       */
      explicit
      forward_list(const _Alloc& __al) CXX14_DETAIL_NOEXCEPT
      : _Base(_Node_alloc_type(__al))
      { }


      /**
       *  @brief  Copy constructor with allocator argument.
       *  @param  __list  Input list to copy.
       *  @param  __al    An allocator object.
       */
      forward_list(const forward_list& __list, const _Alloc& __al)
      : _Base(_Node_alloc_type(__al))
      { _M_range_initialize(__list.begin(), __list.end()); }

      /**
       *  @brief  C++98 扩展：GCC move+allocator 构造（右值引用）-> tag 重载。
       *  @param  __list  Input list to move.
       *  @param  __al    An allocator object.
       *
       *  分配器相等时 O(1) 窃取节点；不等时逐元素 tag 移动（与 GCC C++14 语义
       *  一致：元素逐个移动后清空源表）。
       */
      forward_list(const cxx14::tag<forward_list>& __list, const _Alloc& __al)
      : _Base(_Node_alloc_type(__al))
      {
	forward_list& __src = __list.get();
	if (this->_M_get_Node_allocator() == __src._M_get_Node_allocator())
	  {
	    this->_M_impl._M_head._M_next = __src._M_impl._M_head._M_next;
	    __src._M_impl._M_head._M_next = 0;
	  }
	else
	  {
	    iterator __pos = before_begin();
	    for (iterator __it = __src.begin(); __it != __src.end(); ++__it)
	      __pos = insert_after(__pos, cxx14::move(*__it));
	    __src.clear();
	  }
      }

      /**
       *  @brief  Creates a %forward_list with default constructed elements.
       *  @param  __n   The number of elements to initially create.
       *  @param  __al  An allocator object.
       *
       *  This constructor creates the %forward_list with @a __n default
       *  constructed elements.
       */
      explicit
      forward_list(size_type __n, const _Alloc& __al = _Alloc())
      : _Base(_Node_alloc_type(__al))
      { _M_default_initialize(__n); }

      /**
       *  @brief  Creates a %forward_list with copies of an exemplar element.
       *  @param  __n      The number of elements to initially create.
       *  @param  __value  An element to copy.
       *  @param  __al     An allocator object.
       *
       *  This constructor fills the %forward_list with @a __n copies of
       *  @a __value.
       */
      forward_list(size_type __n, const _Tp& __value,
                   const _Alloc& __al = _Alloc())
      : _Base(_Node_alloc_type(__al))
      { _M_fill_initialize(__n, __value); }

      /**
       *  @brief  Builds a %forward_list from a range.
       *  @param  __first  An input iterator.
       *  @param  __last   An input iterator.
       *  @param  __al     An allocator object.
       *
       *  Create a %forward_list consisting of copies of the elements from
       *  [@a __first,@a __last).  This is linear in N (where N is
       *  distance(@a __first,@a __last)).
       */
      template<typename _InputIterator>
        forward_list(_InputIterator __first, _InputIterator __last,
                     const _Alloc& __al = _Alloc())
	: _Base(_Node_alloc_type(__al))
        {
	  // C++98 无 _RequireInputIter SFINAE：用整数/迭代器标签分派（与 list 一致）。
	  _M_initialize_dispatch(__first, __last,
		typename cxx14::__detail::__fwd_is_integer<_InputIterator>::__type());
	}

      /**
       *  @brief  The %forward_list copy constructor.
       *  @param  __list  A %forward_list of identical element and allocator
       *                  types.
       */
      forward_list(const forward_list& __list)
      : _Base(_Node_alloc_traits::_S_select_on_copy(
                __list._M_get_Node_allocator()))
      { _M_range_initialize(__list.begin(), __list.end()); }

      /**
       *  @brief  C++98 扩展：GCC move 构造（右值引用）-> tag 重载（O(1) 窃取）。
       *  @param  __list  A %forward_list of identical element and allocator types.
       */
      forward_list(const cxx14::tag<forward_list>& __list) CXX14_DETAIL_NOEXCEPT
      : _Base(_Node_alloc_type(__list.get()._M_get_Node_allocator()))
      {
	this->_M_impl._M_head._M_next = __list.get()._M_impl._M_head._M_next;
	__list.get()._M_impl._M_head._M_next = 0;
      }



      /**
       *  @brief  The forward_list dtor.
       */
      ~forward_list() 
      { }

      /**
       *  @brief  The %forward_list assignment operator.
       *  @param  __list  A %forward_list of identical element and allocator
       *                types.
       *
       *  All the elements of @a __list are copied, but unlike the copy
       *  constructor, the allocator object is not copied.
       */
      forward_list&
      operator=(const forward_list& __list);

      /**
       *  @brief  C++98 扩展：GCC move 赋值（右值引用）-> tag 重载。
       *  @param  __list  A %forward_list of identical element and allocator types.
       */
      forward_list&
      operator=(const cxx14::tag<forward_list>& __list)
      {
        if (this != &__list.get())
          {
            if (this->_M_get_Node_allocator()
                == __list.get()._M_get_Node_allocator())
              {
                clear();
                this->_M_impl._M_head._M_next
                  = __list.get()._M_impl._M_head._M_next;
                __list.get()._M_impl._M_head._M_next = 0;
              }
            else
              {
                // 分配器不等：逐元素 move_if_noexcept 到自身 allocator 的节点；
                // 源保持有效（元素被移出，节点不释放）——与 std 可观察语义一致。
                clear();
                iterator __prev = before_begin();
                for (iterator __i = __list.get().begin();
                     __i != __list.get().end(); ++__i)
                  __prev = insert_after(__prev,
                                        cxx14::move_if_noexcept(*__i));
              }
          }
	return *this;
      }



      /**
       *  @brief  Assigns a range to a %forward_list.
       *  @param  __first  An input iterator.
       *  @param  __last   An input iterator.
       *
       *  This function fills a %forward_list with copies of the elements
       *  in the range [@a __first,@a __last).
       *
       *  Note that the assignment completely changes the %forward_list and
       *  that the number of elements of the resulting %forward_list is the
       *  same as the number of elements assigned.  Old data is lost.
       */
      template<typename _InputIterator>
	void
        assign(_InputIterator __first, _InputIterator __last)
        {
	  _M_assign_dispatch(__first, __last,
		typename cxx14::__detail::__fwd_is_integer<_InputIterator>::__type());
	}

      /**
       *  @brief  Assigns a given value to a %forward_list.
       *  @param  __n  Number of elements to be assigned.
       *  @param  __val  Value to be assigned.
       *
       *  This function fills a %forward_list with @a __n copies of the
       *  given value.  Note that the assignment completely changes the
       *  %forward_list, and that the resulting %forward_list has __n
       *  elements.  Old data is lost.
       */
      void
      assign(size_type __n, const _Tp& __val)
      { _M_assign_n(__n, __val, cxx14::true_type()); }



      /// Get a copy of the memory allocation object.
      allocator_type
      get_allocator() const CXX14_DETAIL_NOEXCEPT
      { return allocator_type(this->_M_get_Node_allocator()); }

      // 23.3.4.3 iterators:

      /**
       *  Returns a read/write iterator that points before the first element
       *  in the %forward_list.  Iteration is done in ordinary element order.
       */
      iterator
      before_begin() CXX14_DETAIL_NOEXCEPT
      { return iterator(&this->_M_impl._M_head); }

      /**
       *  Returns a read-only (constant) iterator that points before the
       *  first element in the %forward_list.  Iteration is done in ordinary
       *  element order.
       */
      const_iterator
      before_begin() const CXX14_DETAIL_NOEXCEPT
      { return const_iterator(&this->_M_impl._M_head); }

      /**
       *  Returns a read/write iterator that points to the first element
       *  in the %forward_list.  Iteration is done in ordinary element order.
       */
      iterator
      begin() CXX14_DETAIL_NOEXCEPT
      { return iterator(this->_M_impl._M_head._M_next); }

      /**
       *  Returns a read-only (constant) iterator that points to the first
       *  element in the %forward_list.  Iteration is done in ordinary
       *  element order.
       */
      const_iterator
      begin() const CXX14_DETAIL_NOEXCEPT
      { return const_iterator(this->_M_impl._M_head._M_next); }

      /**
       *  Returns a read/write iterator that points one past the last
       *  element in the %forward_list.  Iteration is done in ordinary
       *  element order.
       */
      iterator
      end() CXX14_DETAIL_NOEXCEPT
      { return iterator(0); }

      /**
       *  Returns a read-only iterator that points one past the last
       *  element in the %forward_list.  Iteration is done in ordinary
       *  element order.
       */
      const_iterator
      end() const CXX14_DETAIL_NOEXCEPT
      { return const_iterator(0); }

      /**
       *  Returns a read-only (constant) iterator that points to the
       *  first element in the %forward_list.  Iteration is done in ordinary
       *  element order.
       */
      const_iterator
      cbegin() const CXX14_DETAIL_NOEXCEPT
      { return const_iterator(this->_M_impl._M_head._M_next); }

      /**
       *  Returns a read-only (constant) iterator that points before the
       *  first element in the %forward_list.  Iteration is done in ordinary
       *  element order.
       */
      const_iterator
      cbefore_begin() const CXX14_DETAIL_NOEXCEPT
      { return const_iterator(&this->_M_impl._M_head); }

      /**
       *  Returns a read-only (constant) iterator that points one past
       *  the last element in the %forward_list.  Iteration is done in
       *  ordinary element order.
       */
      const_iterator
      cend() const CXX14_DETAIL_NOEXCEPT
      { return const_iterator(0); }

      /**
       *  Returns true if the %forward_list is empty.  (Thus begin() would
       *  equal end().)
       */
      bool
      empty() const CXX14_DETAIL_NOEXCEPT
      { return this->_M_impl._M_head._M_next == 0; }

      /**
       *  Returns the largest possible number of elements of %forward_list.
       */
      size_type
      max_size() const CXX14_DETAIL_NOEXCEPT
      { return _Node_alloc_traits::max_size(this->_M_get_Node_allocator()); }

      // 23.3.4.4 element access:

      /**
       *  Returns a read/write reference to the data at the first
       *  element of the %forward_list.
       */
      reference
      front()
      {
        _Node* __front = static_cast<_Node*>(this->_M_impl._M_head._M_next);
        return *__front->_M_valptr();
      }

      /**
       *  Returns a read-only (constant) reference to the data at the first
       *  element of the %forward_list.
       */
      const_reference
      front() const
      {
        _Node* __front = static_cast<_Node*>(this->_M_impl._M_head._M_next);
        return *__front->_M_valptr();
      }

      // 23.3.4.5 modiﬁers:

      /**
       *  @brief  Constructs object in %forward_list at the front of the
       *          list.
       *  @param  __args  Arguments.
       *
       *  This function will insert an object of type Tp constructed
       *  with Tp(cxx14::forward<Args>(args)...) at the front of the list
       *  Due to the nature of a %forward_list this operation can
       *  be done in constant time, and does not invalidate iterators
       *  and references.
       */
#define CXX14_FWD_EMPLACE_FRONT_0()                                                    \
	void emplace_front()                                                               \
	{                                                                                  \
		this->_M_insert_after(cbefore_begin());                                        \
	}
#define CXX14_FWD_EMPLACE_FRONT_1(_CV, _A1)                                                 \
	template <typename _A1>                                                            \
	void emplace_front(_CV _A1 &__a1)                                                \
	{                                                                                  \
		this->_M_insert_after(cbefore_begin(), __a1);                                  \
	}
#define CXX14_FWD_EMPLACE_FRONT_2(_CV, _A1, _A2)                                            \
	template <typename _A1, typename _A2>                                              \
	void emplace_front(_CV _A1 &__a1, _CV _A2 &__a2)                               \
	{                                                                                  \
		this->_M_insert_after(cbefore_begin(), __a1, __a2);                            \
	}
#define CXX14_FWD_EMPLACE_FRONT_3(_CV, _A1, _A2, _A3)                                       \
	template <typename _A1, typename _A2, typename _A3>                                \
	void emplace_front(_CV _A1 &__a1, _CV _A2 &__a2, _CV _A3 &__a3)              \
	{                                                                                  \
		this->_M_insert_after(cbefore_begin(), __a1, __a2, __a3);                      \
	}
#define CXX14_FWD_EMPLACE_FRONT_4(_CV, _A1, _A2, _A3, _A4)                                  \
	template <typename _A1, typename _A2, typename _A3, typename _A4>                  \
	void emplace_front(_CV _A1 &__a1, _CV _A2 &__a2, _CV _A3 &__a3,              \
					   _CV _A4 &__a4)                                                 \
	{                                                                                  \
		this->_M_insert_after(cbefore_begin(), __a1, __a2, __a3, __a4);                \
	}
#define CXX14_FWD_EMPLACE_FRONT_5(_CV, _A1, _A2, _A3, _A4, _A5)                             \
	template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>    \
	void emplace_front(_CV _A1 &__a1, _CV _A2 &__a2, _CV _A3 &__a3,              \
					   _CV _A4 &__a4, _CV _A5 &__a5)                                \
	{                                                                                  \
		this->_M_insert_after(cbefore_begin(), __a1, __a2, __a3, __a4, __a5);          \
	}
#define CXX14_FWD_EMPLACE_FRONT_6(_CV, _A1, _A2, _A3, _A4, _A5, _A6)                        \
	template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5,    \
			  typename _A6>                                                            \
	void emplace_front(_CV _A1 &__a1, _CV _A2 &__a2, _CV _A3 &__a3,              \
					   _CV _A4 &__a4, _CV _A5 &__a5, _CV _A6 &__a6)               \
	{                                                                                  \
		this->_M_insert_after(cbefore_begin(), __a1, __a2, __a3, __a4, __a5, __a6);   \
	}
#define CXX14_FWD_EMPLACE_FRONT_7(_CV, _A1, _A2, _A3, _A4, _A5, _A6, _A7)                   \
	template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5,    \
			  typename _A6, typename _A7>                                              \
	void emplace_front(_CV _A1 &__a1, _CV _A2 &__a2, _CV _A3 &__a3,              \
					   _CV _A4 &__a4, _CV _A5 &__a5, _CV _A6 &__a6,               \
					   _CV _A7 &__a7)                                                 \
	{                                                                                  \
		this->_M_insert_after(cbefore_begin(), __a1, __a2, __a3, __a4, __a5, __a6,     \
							  __a7);                                                   \
	}
#define CXX14_FWD_EMPLACE_FRONT_8(_CV, _A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8)              \
	template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5,    \
			  typename _A6, typename _A7, typename _A8>                                \
	void emplace_front(_CV _A1 &__a1, _CV _A2 &__a2, _CV _A3 &__a3,              \
					   _CV _A4 &__a4, _CV _A5 &__a5, _CV _A6 &__a6,               \
					   _CV _A7 &__a7, _CV _A8 &__a8)                                \
	{                                                                                  \
		this->_M_insert_after(cbefore_begin(), __a1, __a2, __a3, __a4, __a5, __a6,     \
							  __a7, __a8);                                             \
	}
CXX14_FWD_EMPLACE_FRONT_0()
CXX14_FWD_EMPLACE_FRONT_1(const, _A1)
#define CXX14_EMPLACE_NC
CXX14_FWD_EMPLACE_FRONT_1(CXX14_EMPLACE_NC, _A1)
CXX14_FWD_EMPLACE_FRONT_2(const, _A1, _A2)
CXX14_FWD_EMPLACE_FRONT_2(CXX14_EMPLACE_NC, _A1, _A2)
CXX14_FWD_EMPLACE_FRONT_3(const, _A1, _A2, _A3)
CXX14_FWD_EMPLACE_FRONT_3(CXX14_EMPLACE_NC, _A1, _A2, _A3)
CXX14_FWD_EMPLACE_FRONT_4(const, _A1, _A2, _A3, _A4)
CXX14_FWD_EMPLACE_FRONT_4(CXX14_EMPLACE_NC, _A1, _A2, _A3, _A4)
CXX14_FWD_EMPLACE_FRONT_5(const, _A1, _A2, _A3, _A4, _A5)
CXX14_FWD_EMPLACE_FRONT_5(CXX14_EMPLACE_NC, _A1, _A2, _A3, _A4, _A5)
CXX14_FWD_EMPLACE_FRONT_6(const, _A1, _A2, _A3, _A4, _A5, _A6)
CXX14_FWD_EMPLACE_FRONT_6(CXX14_EMPLACE_NC, _A1, _A2, _A3, _A4, _A5, _A6)
CXX14_FWD_EMPLACE_FRONT_7(const, _A1, _A2, _A3, _A4, _A5, _A6, _A7)
CXX14_FWD_EMPLACE_FRONT_7(CXX14_EMPLACE_NC, _A1, _A2, _A3, _A4, _A5, _A6, _A7)
CXX14_FWD_EMPLACE_FRONT_8(const, _A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8)
CXX14_FWD_EMPLACE_FRONT_8(CXX14_EMPLACE_NC, _A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8)
#undef CXX14_FWD_EMPLACE_FRONT_0
#undef CXX14_FWD_EMPLACE_FRONT_1
#undef CXX14_FWD_EMPLACE_FRONT_2
#undef CXX14_FWD_EMPLACE_FRONT_3
#undef CXX14_FWD_EMPLACE_FRONT_4
#undef CXX14_FWD_EMPLACE_FRONT_5
#undef CXX14_FWD_EMPLACE_FRONT_6
#undef CXX14_FWD_EMPLACE_FRONT_7
#undef CXX14_FWD_EMPLACE_FRONT_8


      /**
       *  @brief  Add data to the front of the %forward_list.
       *  @param  __val  Data to be added.
       *
       *  This is a typical stack operation.  The function creates an
       *  element at the front of the %forward_list and assigns the given
       *  data to it.  Due to the nature of a %forward_list this operation
       *  can be done in constant time, and does not invalidate iterators
       *  and references.
       */
      void
      push_front(const _Tp& __val)
      { this->_M_insert_after(cbefore_begin(), __val); }

      /**
       *  @brief  C++98 扩展：tag 版 push_front（移动构造元素）。
       *  @param  __val  Data to be added.
       */
      void
      push_front(const cxx14::tag<_Tp>& __val)
      { this->_M_insert_after(cbefore_begin(), __val); }

      /**
       *  @brief  Removes first element.
       *
       *  This is a typical stack operation.  It shrinks the %forward_list
       *  by one.  Due to the nature of a %forward_list this operation can
       *  be done in constant time, and only invalidates iterators/references
       *  to the element being removed.
       *
       *  Note that no data is returned, and if the first element's data
       *  is needed, it should be retrieved before pop_front() is
       *  called.
       */
      void
      pop_front()
      { this->_M_erase_after(&this->_M_impl._M_head); }

      /**
       *  @brief  Constructs object in %forward_list after the specified
       *          iterator.
       *  @param  __pos  A const_iterator into the %forward_list.
       *  @param  __args  Arguments.
       *  @return  An iterator that points to the inserted data.
       *
       *  This function will insert an object of type T constructed
       *  with T(cxx14::forward<Args>(args)...) after the specified
       *  location.  Due to the nature of a %forward_list this operation can
       *  be done in constant time, and does not invalidate iterators
       *  and references.
       */
#define CXX14_FWD_EMPLACE_AFTER_0()                                                    \
	iterator emplace_after(const_iterator __pos)                                       \
	{                                                                                  \
		return iterator(this->_M_insert_after(__pos));                                 \
	}
#define CXX14_FWD_EMPLACE_AFTER_1(_CV, _A1)                                                 \
	template <typename _A1>                                                            \
	iterator emplace_after(const_iterator __pos, _CV _A1 &__a1)                      \
	{                                                                                  \
		return iterator(this->_M_insert_after(__pos, __a1));                           \
	}
#define CXX14_FWD_EMPLACE_AFTER_2(_CV, _A1, _A2)                                            \
	template <typename _A1, typename _A2>                                              \
	iterator emplace_after(const_iterator __pos, _CV _A1 &__a1, _CV _A2 &__a2)     \
	{                                                                                  \
		return iterator(this->_M_insert_after(__pos, __a1, __a2));                     \
	}
#define CXX14_FWD_EMPLACE_AFTER_3(_CV, _A1, _A2, _A3)                                       \
	template <typename _A1, typename _A2, typename _A3>                                \
	iterator emplace_after(const_iterator __pos, _CV _A1 &__a1, _CV _A2 &__a2,     \
						   _CV _A3 &__a3)                                             \
	{                                                                                  \
		return iterator(this->_M_insert_after(__pos, __a1, __a2, __a3));               \
	}
#define CXX14_FWD_EMPLACE_AFTER_4(_CV, _A1, _A2, _A3, _A4)                                  \
	template <typename _A1, typename _A2, typename _A3, typename _A4>                  \
	iterator emplace_after(const_iterator __pos, _CV _A1 &__a1, _CV _A2 &__a2,     \
						   _CV _A3 &__a3, _CV _A4 &__a4)                            \
	{                                                                                  \
		return iterator(this->_M_insert_after(__pos, __a1, __a2, __a3, __a4));         \
	}
#define CXX14_FWD_EMPLACE_AFTER_5(_CV, _A1, _A2, _A3, _A4, _A5)                             \
	template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>    \
	iterator emplace_after(const_iterator __pos, _CV _A1 &__a1, _CV _A2 &__a2,     \
						   _CV _A3 &__a3, _CV _A4 &__a4, _CV _A5 &__a5)           \
	{                                                                                  \
		return iterator(this->_M_insert_after(__pos, __a1, __a2, __a3, __a4, __a5));   \
	}
#define CXX14_FWD_EMPLACE_AFTER_6(_CV, _A1, _A2, _A3, _A4, _A5, _A6)                        \
	template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5,    \
			  typename _A6>                                                            \
	iterator emplace_after(const_iterator __pos, _CV _A1 &__a1, _CV _A2 &__a2,     \
						   _CV _A3 &__a3, _CV _A4 &__a4, _CV _A5 &__a5,           \
						   _CV _A6 &__a6)                                             \
	{                                                                                  \
		return iterator(this->_M_insert_after(__pos, __a1, __a2, __a3, __a4, __a5,     \
											  __a6));                                          \
	}
#define CXX14_FWD_EMPLACE_AFTER_7(_CV, _A1, _A2, _A3, _A4, _A5, _A6, _A7)                   \
	template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5,    \
			  typename _A6, typename _A7>                                              \
	iterator emplace_after(const_iterator __pos, _CV _A1 &__a1, _CV _A2 &__a2,     \
						   _CV _A3 &__a3, _CV _A4 &__a4, _CV _A5 &__a5,           \
						   _CV _A6 &__a6, _CV _A7 &__a7)                             \
	{                                                                                  \
		return iterator(this->_M_insert_after(__pos, __a1, __a2, __a3, __a4, __a5,     \
											  __a6, __a7));                                    \
	}
#define CXX14_FWD_EMPLACE_AFTER_8(_CV, _A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8)              \
	template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5,    \
			  typename _A6, typename _A7, typename _A8>                                \
	iterator emplace_after(const_iterator __pos, _CV _A1 &__a1, _CV _A2 &__a2,     \
						   _CV _A3 &__a3, _CV _A4 &__a4, _CV _A5 &__a5,           \
						   _CV _A6 &__a6, _CV _A7 &__a7, _CV _A8 &__a8)           \
	{                                                                                  \
		return iterator(this->_M_insert_after(__pos, __a1, __a2, __a3, __a4, __a5,     \
											  __a6, __a7, __a8));                               \
	}
CXX14_FWD_EMPLACE_AFTER_0()
CXX14_FWD_EMPLACE_AFTER_1(const, _A1)
CXX14_FWD_EMPLACE_AFTER_1(CXX14_EMPLACE_NC, _A1)
CXX14_FWD_EMPLACE_AFTER_2(const, _A1, _A2)
CXX14_FWD_EMPLACE_AFTER_2(CXX14_EMPLACE_NC, _A1, _A2)
CXX14_FWD_EMPLACE_AFTER_3(const, _A1, _A2, _A3)
CXX14_FWD_EMPLACE_AFTER_3(CXX14_EMPLACE_NC, _A1, _A2, _A3)
CXX14_FWD_EMPLACE_AFTER_4(const, _A1, _A2, _A3, _A4)
CXX14_FWD_EMPLACE_AFTER_4(CXX14_EMPLACE_NC, _A1, _A2, _A3, _A4)
CXX14_FWD_EMPLACE_AFTER_5(const, _A1, _A2, _A3, _A4, _A5)
CXX14_FWD_EMPLACE_AFTER_5(CXX14_EMPLACE_NC, _A1, _A2, _A3, _A4, _A5)
CXX14_FWD_EMPLACE_AFTER_6(const, _A1, _A2, _A3, _A4, _A5, _A6)
CXX14_FWD_EMPLACE_AFTER_6(CXX14_EMPLACE_NC, _A1, _A2, _A3, _A4, _A5, _A6)
CXX14_FWD_EMPLACE_AFTER_7(const, _A1, _A2, _A3, _A4, _A5, _A6, _A7)
CXX14_FWD_EMPLACE_AFTER_7(CXX14_EMPLACE_NC, _A1, _A2, _A3, _A4, _A5, _A6, _A7)
CXX14_FWD_EMPLACE_AFTER_8(const, _A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8)
CXX14_FWD_EMPLACE_AFTER_8(CXX14_EMPLACE_NC, _A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8)
#undef CXX14_EMPLACE_NC
#undef CXX14_FWD_EMPLACE_AFTER_0
#undef CXX14_FWD_EMPLACE_AFTER_1
#undef CXX14_FWD_EMPLACE_AFTER_2
#undef CXX14_FWD_EMPLACE_AFTER_3
#undef CXX14_FWD_EMPLACE_AFTER_4
#undef CXX14_FWD_EMPLACE_AFTER_5
#undef CXX14_FWD_EMPLACE_AFTER_6
#undef CXX14_FWD_EMPLACE_AFTER_7
#undef CXX14_FWD_EMPLACE_AFTER_8


      /**
       *  @brief  Inserts given value into %forward_list after specified
       *          iterator.
       *  @param  __pos  An iterator into the %forward_list.
       *  @param  __val  Data to be inserted.
       *  @return  An iterator that points to the inserted data.
       *
       *  This function will insert a copy of the given value after
       *  the specified location.  Due to the nature of a %forward_list this
       *  operation can be done in constant time, and does not
       *  invalidate iterators and references.
       */
      iterator
      insert_after(const_iterator __pos, const _Tp& __val)
      { return iterator(this->_M_insert_after(__pos, __val)); }

      /**
       *  @brief  C++98 扩展：tag 版 insert_after（移动构造元素）。
       *  @param  __pos  An iterator into the %forward_list.
       *  @param  __val  Data to be inserted.
       */
      iterator
      insert_after(const_iterator __pos, const cxx14::tag<_Tp>& __val)
      { return iterator(this->_M_insert_after(__pos, __val)); }

      /**
       *  @brief  Inserts a number of copies of given data into the
       *          %forward_list.
       *  @param  __pos  An iterator into the %forward_list.
       *  @param  __n  Number of elements to be inserted.
       *  @param  __val  Data to be inserted.
       *  @return  An iterator pointing to the last inserted copy of
       *           @a val or @a pos if @a n == 0.
       *
       *  This function will insert a specified number of copies of the
       *  given data after the location specified by @a pos.
       *
       *  This operation is linear in the number of elements inserted and
       *  does not invalidate iterators and references.
       */
      iterator
      insert_after(const_iterator __pos, size_type __n, const _Tp& __val);

      /**
       *  @brief  Inserts a range into the %forward_list.
       *  @param  __pos  An iterator into the %forward_list.
       *  @param  __first  An input iterator.
       *  @param  __last   An input iterator.
       *  @return  An iterator pointing to the last inserted element or
       *           @a __pos if @a __first == @a __last.
       *
       *  This function will insert copies of the data in the range
       *  [@a __first,@a __last) into the %forward_list after the
       *  location specified by @a __pos.
       *
       *  This operation is linear in the number of elements inserted and
       *  does not invalidate iterators and references.
       */
      template<typename _InputIterator>
        iterator
        insert_after(const_iterator __pos,
                     _InputIterator __first, _InputIterator __last);



      /**
       *  @brief  Removes the element pointed to by the iterator following
       *          @c pos.
       *  @param  __pos  Iterator pointing before element to be erased.
       *  @return  An iterator pointing to the element following the one
       *           that was erased, or end() if no such element exists.
       *
       *  This function will erase the element at the given position and
       *  thus shorten the %forward_list by one.
       *
       *  Due to the nature of a %forward_list this operation can be done
       *  in constant time, and only invalidates iterators/references to
       *  the element being removed.  The user is also cautioned that
       *  this function only erases the element, and that if the element
       *  is itself a pointer, the pointed-to memory is not touched in
       *  any way.  Managing the pointer is the user's responsibility.
       */
      iterator
      erase_after(const_iterator __pos)
      { return iterator(this->_M_erase_after(const_cast<_Node_base*>
					     (__pos._M_node))); }

      /**
       *  @brief  Remove a range of elements.
       *  @param  __pos  Iterator pointing before the first element to be
       *                 erased.
       *  @param  __last  Iterator pointing to one past the last element to be
       *                  erased.
       *  @return  @ __last.
       *
       *  This function will erase the elements in the range
       *  @a (__pos,__last) and shorten the %forward_list accordingly.
       *
       *  This operation is linear time in the size of the range and only
       *  invalidates iterators/references to the element being removed.
       *  The user is also cautioned that this function only erases the
       *  elements, and that if the elements themselves are pointers, the
       *  pointed-to memory is not touched in any way.  Managing the pointer
       *  is the user's responsibility.
       */
      iterator
      erase_after(const_iterator __pos, const_iterator __last)
      { return iterator(this->_M_erase_after(const_cast<_Node_base*>
					     (__pos._M_node),
					     const_cast<_Node_base*>
					     (__last._M_node))); }

      /**
       *  @brief  Swaps data with another %forward_list.
       *  @param  __list  A %forward_list of the same element and allocator
       *                  types.
       *
       *  This exchanges the elements between two lists in constant
       *  time.  Note that the global cxx14::swap() function is
       *  specialized such that cxx14::swap(l1,l2) will feed to this
       *  function.
       */
      void
      swap(forward_list& __list) CXX14_DETAIL_NOEXCEPT
      {
        _Node_base* __tmp_next = this->_M_impl._M_head._M_next;
        this->_M_impl._M_head._M_next = __list._M_impl._M_head._M_next;
        __list._M_impl._M_head._M_next = __tmp_next;
	_Node_alloc_traits::_S_on_swap(this->_M_get_Node_allocator(),
                                       __list._M_get_Node_allocator());
      }

      /**
       *  @brief Resizes the %forward_list to the specified number of
       *         elements.
       *  @param __sz Number of elements the %forward_list should contain.
       *
       *  This function will %resize the %forward_list to the specified
       *  number of elements.  If the number is smaller than the
       *  %forward_list's current number of elements the %forward_list
       *  is truncated, otherwise the %forward_list is extended and the
       *  new elements are default constructed.
       */
      void
      resize(size_type __sz);

      /**
       *  @brief Resizes the %forward_list to the specified number of
       *         elements.
       *  @param __sz Number of elements the %forward_list should contain.
       *  @param __val Data with which new elements should be populated.
       *
       *  This function will %resize the %forward_list to the specified
       *  number of elements.  If the number is smaller than the
       *  %forward_list's current number of elements the %forward_list
       *  is truncated, otherwise the %forward_list is extended and new
       *  elements are populated with given data.
       */
      void
      resize(size_type __sz, const value_type& __val);

      /**
       *  @brief  Erases all the elements.
       *
       *  Note that this function only erases
       *  the elements, and that if the elements themselves are
       *  pointers, the pointed-to memory is not touched in any way.
       *  Managing the pointer is the user's responsibility.
       */
      void
      clear() CXX14_DETAIL_NOEXCEPT
      { this->_M_erase_after(&this->_M_impl._M_head, 0); }

      // 23.3.4.6 forward_list operations:

      /**
       *  @brief  Insert contents of another %forward_list.
       *  @param  __pos  Iterator referencing the element to insert after.
       *  @param  __list  Source list.
       *
       *  The elements of @a list are inserted in constant time after
       *  the element referenced by @a pos.  @a list becomes an empty
       *  list.
       *
       *  Requires this != @a x.
       */
      void
      splice_after(const_iterator __pos, forward_list& __list) CXX14_DETAIL_NOEXCEPT
      {
	if (!__list.empty())
	  _M_splice_after(__pos, __list.before_begin(), __list.end());
      }

      void
      splice_after(const_iterator __pos, const cxx14::tag<forward_list>& __list) CXX14_DETAIL_NOEXCEPT
      { splice_after(__pos, __list.get()); }

      /**
       *  @brief  Insert element from another %forward_list.
       *  @param  __pos  Iterator referencing the element to insert after.
       *  @param  __list  Source list.
       *  @param  __i   Iterator referencing the element before the element
       *                to move.
       *
       *  Removes the element in list @a list referenced by @a i and
       *  inserts it into the current list after @a pos.
       */
      void
      splice_after(const_iterator __pos, forward_list&, const_iterator __i) CXX14_DETAIL_NOEXCEPT;

      void
      splice_after(const_iterator __pos, const cxx14::tag<forward_list>& __list,
                   const_iterator __i) CXX14_DETAIL_NOEXCEPT
      { splice_after(__pos, __list.get(), __i); }

      /**
       *  @brief  Insert range from another %forward_list.
       *  @param  __pos  Iterator referencing the element to insert after.
       *  @param  __list  Source list.
       *  @param  __before  Iterator referencing before the start of range
       *                    in list.
       *  @param  __last  Iterator referencing the end of range in list.
       *
       *  Removes elements in the range (__before,__last) and inserts them
       *  after @a __pos in constant time.
       *
       *  Undefined if @a __pos is in (__before,__last).
       *  @{
       */
      void
      splice_after(const_iterator __pos, forward_list&,
                   const_iterator __before, const_iterator __last) CXX14_DETAIL_NOEXCEPT
      { _M_splice_after(__pos, __before, __last); }

      void
      splice_after(const_iterator __pos, const cxx14::tag<forward_list>&,
                   const_iterator __before, const_iterator __last) CXX14_DETAIL_NOEXCEPT
      { _M_splice_after(__pos, __before, __last); }
      // @}

      /**
       *  @brief  Remove all elements equal to value.
       *  @param  __val  The value to remove.
       *
       *  Removes every element in the list equal to @a __val.
       *  Remaining elements stay in list order.  Note that this
       *  function only erases the elements, and that if the elements
       *  themselves are pointers, the pointed-to memory is not
       *  touched in any way.  Managing the pointer is the user's
       *  responsibility.
       */
      void
      remove(const _Tp& __val);

      /**
       *  @brief  Remove all elements satisfying a predicate.
       *  @param  __pred  Unary predicate function or object.
       *
       *  Removes every element in the list for which the predicate
       *  returns true.  Remaining elements stay in list order.  Note
       *  that this function only erases the elements, and that if the
       *  elements themselves are pointers, the pointed-to memory is
       *  not touched in any way.  Managing the pointer is the user's
       *  responsibility.
       */
      template<typename _Pred>
        void
        remove_if(_Pred __pred);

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
      unique()
      { unique(cxx14::detail::container::equal_to<_Tp>()); }

      /**
       *  @brief  Remove consecutive elements satisfying a predicate.
       *  @param  __binary_pred  Binary predicate function or object.
       *
       *  For each consecutive set of elements [first,last) that
       *  satisfy predicate(first,i) where i is an iterator in
       *  [first,last), remove all but the first one.  Remaining
       *  elements stay in list order.  Note that this function only
       *  erases the elements, and that if the elements themselves are
       *  pointers, the pointed-to memory is not touched in any way.
       *  Managing the pointer is the user's responsibility.
       */
      template<typename _BinPred>
        void
        unique(_BinPred __binary_pred);

      /**
       *  @brief  Merge sorted lists.
       *  @param  __list  Sorted list to merge.
       *
       *  Assumes that both @a list and this list are sorted according to
       *  operator<().  Merges elements of @a __list into this list in
       *  sorted order, leaving @a __list empty when complete.  Elements in
       *  this list precede elements in @a __list that are equal.
       */
      void
      merge(forward_list& __list)
      { merge(__list, cxx14::detail::container::less<_Tp>()); }

      void
      merge(const cxx14::tag<forward_list>& __list)
      { merge(__list.get()); }

      /**
       *  @brief  Merge sorted lists according to comparison function.
       *  @param  __list  Sorted list to merge.
       *  @param  __comp Comparison function defining sort order.
       *
       *  Assumes that both @a __list and this list are sorted according to
       *  comp.  Merges elements of @a __list into this list
       *  in sorted order, leaving @a __list empty when complete.  Elements
       *  in this list precede elements in @a __list that are equivalent
       *  according to comp().
       */
      template<typename _Comp>
        void
        merge(forward_list& __list, _Comp __comp);

      template<typename _Comp>
        void
        merge(const cxx14::tag<forward_list>& __list, _Comp __comp)
        { merge(__list.get(), __comp); }

      /**
       *  @brief  Sort the elements of the list.
       *
       *  Sorts the elements of this list in NlogN time.  Equivalent
       *  elements remain in list order.
       */
      void
      sort()
      { sort(cxx14::detail::container::less<_Tp>()); }

      /**
       *  @brief  Sort the forward_list using a comparison function.
       *
       *  Sorts the elements of this list in NlogN time.  Equivalent
       *  elements remain in list order.
       */
      template<typename _Comp>
        void
        sort(_Comp __comp);

      /**
       *  @brief  Reverse the elements in list.
       *
       *  Reverse the order of elements in the list in linear time.
       */
      void
      reverse() CXX14_DETAIL_NOEXCEPT
      { this->_M_impl._M_head._M_reverse_after(); }

    private:

      // C++98 扩展：整数/迭代器标签分派（替代 GCC C++14 的 _RequireInputIter 与
      // is_assignable/is_copy_assignable 表达式 SFINAE；无表达式 SFINAE 的等价手段）。
      void
      _M_initialize_dispatch(size_type __n, const _Tp& __value, cxx14::true_type)
      { _M_fill_initialize(__n, __value); }

      template<typename _InputIterator>
        void
        _M_initialize_dispatch(_InputIterator __first, _InputIterator __last,
			       cxx14::false_type)
        { _M_range_initialize(__first, __last); }

      void
      _M_assign_dispatch(size_type __n, const _Tp& __val, cxx14::true_type)
      { _M_assign_n(__n, __val, cxx14::true_type()); }

      template<typename _InputIterator>
        void
        _M_assign_dispatch(_InputIterator __first, _InputIterator __last,
			   cxx14::false_type)
        { _M_assign(__first, __last, cxx14::true_type()); }

      iterator
      _M_insert_after_dispatch(const_iterator __pos, size_type __n,
			       const _Tp& __val, cxx14::true_type)
      { return insert_after(__pos, __n, __val); }

      template<typename _InputIterator>
        iterator
        _M_insert_after_dispatch(const_iterator __pos, _InputIterator __first,
				 _InputIterator __last, cxx14::false_type)
        {
	  forward_list __tmp(__first, __last, get_allocator());
	  if (!__tmp.empty())
	    return _M_splice_after(__pos, __tmp.before_begin(), __tmp.end());
	  return iterator(const_cast<_Node_base*>(__pos._M_node));
        }

      // Called by the range constructor to implement [23.3.4.2]/9
      template<typename _InputIterator>
        void
        _M_range_initialize(_InputIterator __first, _InputIterator __last);

      // Called by forward_list(n,v,a), and the range constructor when it
      // turns out to be the same thing.
      void
      _M_fill_initialize(size_type __n, const value_type& __value);

      // Called by splice_after and insert_after.
      iterator
      _M_splice_after(const_iterator __pos, const_iterator __before,
		      const_iterator __last);

      // Called by forward_list(n).
      void
      _M_default_initialize(size_type __n);

      // Called by resize(sz).
      void
      _M_default_insert_after(const_iterator __pos, size_type __n);

      // Called by operator=(forward_list&&)


      // Called by operator=(forward_list&&)


      // Called by assign(_InputIterator, _InputIterator) if _Tp is
      // CopyAssignable.
      template<typename _InputIterator>
	void
        _M_assign(_InputIterator __first, _InputIterator __last, true_type)
	{
	  iterator __prev = before_begin();
	  iterator __curr = begin();
	  iterator __end = end();
	  while (__curr != __end && __first != __last)
	    {
	      *__curr = *__first;
	      ++__prev;
	      ++__curr;
	      ++__first;
	    }
	  if (__first != __last)
	    insert_after(__prev, __first, __last);
	  else if (__curr != __end)
	    erase_after(__prev, __end);
        }

      // Called by assign(_InputIterator, _InputIterator) if _Tp is not
      // CopyAssignable.
      template<typename _InputIterator>
	void
        _M_assign(_InputIterator __first, _InputIterator __last, false_type)
	{
	  clear();
	  insert_after(cbefore_begin(), __first, __last);
	}

      // Called by assign(size_type, const _Tp&) if Tp is CopyAssignable
      void
      _M_assign_n(size_type __n, const _Tp& __val, true_type)
      {
	iterator __prev = before_begin();
	iterator __curr = begin();
	iterator __end = end();
	while (__curr != __end && __n > 0)
	  {
	    *__curr = __val;
	    ++__prev;
	    ++__curr;
	    --__n;
	  }
	if (__n > 0)
	  insert_after(__prev, __n, __val);
	else if (__curr != __end)
	  erase_after(__prev, __end);
      }

      // Called by assign(size_type, const _Tp&) if Tp is non-CopyAssignable
      void
      _M_assign_n(size_type __n, const _Tp& __val, false_type)
      {
	clear();
	insert_after(cbefore_begin(), __n, __val);
      }
    };

  /**
   *  @brief  Forward list equality comparison.
   *  @param  __lx  A %forward_list
   *  @param  __ly  A %forward_list of the same type as @a __lx.
   *  @return  True iff the elements of the forward lists are equal.
   *
   *  This is an equivalence relation.  It is linear in the number of 
   *  elements of the forward lists.  Deques are considered equivalent
   *  if corresponding elements compare equal.
   */
  template<typename _Tp, typename _Alloc>
    bool
    operator==(const forward_list<_Tp, _Alloc>& __lx,
               const forward_list<_Tp, _Alloc>& __ly);

  /**
   *  @brief  Forward list ordering relation.
   *  @param  __lx  A %forward_list.
   *  @param  __ly  A %forward_list of the same type as @a __lx.
   *  @return  True iff @a __lx is lexicographically less than @a __ly.
   *
   *  This is a total ordering relation.  It is linear in the number of 
   *  elements of the forward lists.  The elements must be comparable
   *  with @c <.
   *
   *  See cxx14::lexicographical_compare() for how the determination is made.
   */
  template<typename _Tp, typename _Alloc>
    inline bool
    operator<(const forward_list<_Tp, _Alloc>& __lx,
              const forward_list<_Tp, _Alloc>& __ly)
    { return cxx14::lexicographical_compare(__lx.cbegin(), __lx.cend(),
					  __ly.cbegin(), __ly.cend()); }

  /// Based on operator==
  template<typename _Tp, typename _Alloc>
    inline bool
    operator!=(const forward_list<_Tp, _Alloc>& __lx,
               const forward_list<_Tp, _Alloc>& __ly)
    { return !(__lx == __ly); }

  /// Based on operator<
  template<typename _Tp, typename _Alloc>
    inline bool
    operator>(const forward_list<_Tp, _Alloc>& __lx,
              const forward_list<_Tp, _Alloc>& __ly)
    { return (__ly < __lx); }

  /// Based on operator<
  template<typename _Tp, typename _Alloc>
    inline bool
    operator>=(const forward_list<_Tp, _Alloc>& __lx,
               const forward_list<_Tp, _Alloc>& __ly)
    { return !(__lx < __ly); }

  /// Based on operator<
  template<typename _Tp, typename _Alloc>
    inline bool
    operator<=(const forward_list<_Tp, _Alloc>& __lx,
               const forward_list<_Tp, _Alloc>& __ly)
    { return !(__ly < __lx); }

  /// See cxx14::forward_list::swap().
  template<typename _Tp, typename _Alloc>
    inline void
    swap(forward_list<_Tp, _Alloc>& __lx,
	 forward_list<_Tp, _Alloc>& __ly)
    { __lx.swap(__ly); }

} // namespace cxx14



// <forward_list.tcc> -*- C++ -*-

// Copyright (C) 2008-2016 Free Software Foundation, Inc.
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

/** @file bits/forward_list.tcc
 *  This is an internal header file, included by other library headers.
 *  Do not attempt to use it directly. @headername{forward_list}
 */


namespace cxx14
{





  template<typename _Tp, typename _Alloc>
    _Fwd_list_node_base*
    _Fwd_list_base<_Tp, _Alloc>::
    _M_erase_after(_Fwd_list_node_base* __pos)
    {
      _Node* __curr = static_cast<_Node*>(__pos->_M_next);
      __pos->_M_next = __curr->_M_next;
      _Tp_alloc_type __a(_M_get_Node_allocator());
      cxx14::detail::container::allocator_traits<_Tp_alloc_type>::destroy(__a, __curr->_M_valptr());
      __curr->~_Node();
      _M_put_node(__curr);
      return __pos->_M_next;
    }

  template<typename _Tp, typename _Alloc>
    _Fwd_list_node_base*
    _Fwd_list_base<_Tp, _Alloc>::
    _M_erase_after(_Fwd_list_node_base* __pos, 
                   _Fwd_list_node_base* __last)
    {
      _Node* __curr = static_cast<_Node*>(__pos->_M_next);
      while (__curr != __last)
        {
          _Node* __temp = __curr;
          __curr = static_cast<_Node*>(__curr->_M_next);
	  _Tp_alloc_type __a(_M_get_Node_allocator());
	  cxx14::detail::container::allocator_traits<_Tp_alloc_type>::destroy(__a, __temp->_M_valptr());
	  __temp->~_Node();
          _M_put_node(__temp);
        }
      __pos->_M_next = __last;
      return __last;
    }

  // Called by the range constructor to implement [23.3.4.2]/9
  template<typename _Tp, typename _Alloc>
    template<typename _InputIterator>
      void
      forward_list<_Tp, _Alloc>::
      _M_range_initialize(_InputIterator __first, _InputIterator __last)
      {
        _Node_base* __to = &this->_M_impl._M_head;
        for (; __first != __last; ++__first)
          {
            __to->_M_next = this->_M_create_node(*__first);
            __to = __to->_M_next;
          }
      }

  // Called by forward_list(n,v,a).
  template<typename _Tp, typename _Alloc>
    void
    forward_list<_Tp, _Alloc>::
    _M_fill_initialize(size_type __n, const value_type& __value)
    {
      _Node_base* __to = &this->_M_impl._M_head;
      for (; __n; --__n)
        {
          __to->_M_next = this->_M_create_node(__value);
          __to = __to->_M_next;
        }
    }

  template<typename _Tp, typename _Alloc>
    void
    forward_list<_Tp, _Alloc>::
    _M_default_initialize(size_type __n)
    {
      _Node_base* __to = &this->_M_impl._M_head;
      for (; __n; --__n)
        {
          __to->_M_next = this->_M_create_node();
          __to = __to->_M_next;
        }
    }

  template<typename _Tp, typename _Alloc>
    forward_list<_Tp, _Alloc>&
    forward_list<_Tp, _Alloc>::
    operator=(const forward_list& __list)
    {
      if (cxx14::addressof(__list) != this)
	{
	  // [container.requirements.general]/9：POC-CA=true 时传播分配器实例；
	  // 实例不等时旧节点只能由旧实例释放，先清空再传播。
	  if (_Node_alloc_traits::_S_propagate_on_copy_assign())
	    {
	      _Node_alloc_type& __this_alloc = this->_M_get_Node_allocator();
	      const _Node_alloc_type& __that_alloc
		= __list._M_get_Node_allocator();
	      if (!_Node_alloc_traits::_S_always_equal()
		  && __this_alloc != __that_alloc)
		clear();
	      _Node_alloc_traits::_S_on_copy(__this_alloc, __that_alloc);
	    }
	  assign(__list.cbegin(), __list.cend());
	}
      return *this;
    }

  template<typename _Tp, typename _Alloc>
    void
    forward_list<_Tp, _Alloc>::
    _M_default_insert_after(const_iterator __pos, size_type __n)
    {
      const_iterator __saved_pos = __pos;
      try
	{
	  for (; __n; --__n)
	    __pos = emplace_after(__pos);
	}
      catch(...)
	{
	  erase_after(__saved_pos, ++__pos);
	  throw;
	}
    }

  template<typename _Tp, typename _Alloc>
    void
    forward_list<_Tp, _Alloc>::
    resize(size_type __sz)
    {
      iterator __k = before_begin();

      size_type __len = 0;
      while (__k._M_next() != end() && __len < __sz)
        {
          ++__k;
          ++__len;
        }
      if (__len == __sz)
        erase_after(__k, end());
      else
	_M_default_insert_after(__k, __sz - __len);
    }

  template<typename _Tp, typename _Alloc>
    void
    forward_list<_Tp, _Alloc>::
    resize(size_type __sz, const value_type& __val)
    {
      iterator __k = before_begin();

      size_type __len = 0;
      while (__k._M_next() != end() && __len < __sz)
        {
          ++__k;
          ++__len;
        }
      if (__len == __sz)
        erase_after(__k, end());
      else
        insert_after(__k, __sz - __len, __val);
    }

  template<typename _Tp, typename _Alloc>
    typename forward_list<_Tp, _Alloc>::iterator
    forward_list<_Tp, _Alloc>::
    _M_splice_after(const_iterator __pos,
		    const_iterator __before, const_iterator __last)
    {
      _Node_base* __tmp = const_cast<_Node_base*>(__pos._M_node);
      _Node_base* __b = const_cast<_Node_base*>(__before._M_node);
      _Node_base* __end = __b;

      while (__end && __end->_M_next != __last._M_node)
	__end = __end->_M_next;

      if (__b != __end)
	return iterator(__tmp->_M_transfer_after(__b, __end));      
      else
	return iterator(__tmp);
    }

  template<typename _Tp, typename _Alloc>
    void
    forward_list<_Tp, _Alloc>::
    splice_after(const_iterator __pos, forward_list&, const_iterator __i) CXX14_DETAIL_NOEXCEPT
    {
      const_iterator __j = __i;
      ++__j;

      // 搬移 i 的下一元素；i 为末元素（++i==end）时无线可搬，按 no-op 防御。
      if (__j._M_node == 0)
	return;
      if (__pos == __i || __pos == __j)
	return;

      _Node_base* __tmp = const_cast<_Node_base*>(__pos._M_node);
      __tmp->_M_transfer_after(const_cast<_Node_base*>(__i._M_node),
			       const_cast<_Node_base*>(__j._M_node));
    }

  template<typename _Tp, typename _Alloc>
    typename forward_list<_Tp, _Alloc>::iterator
    forward_list<_Tp, _Alloc>::
    insert_after(const_iterator __pos, size_type __n, const _Tp& __val)
    {
      if (__n)
	{
	  forward_list __tmp(__n, __val, get_allocator());
	  return _M_splice_after(__pos, __tmp.before_begin(), __tmp.end());
	}
      else
	return iterator(const_cast<_Node_base*>(__pos._M_node));
    }

  template<typename _Tp, typename _Alloc>
    template<typename _InputIterator>
      typename forward_list<_Tp, _Alloc>::iterator
      forward_list<_Tp, _Alloc>::
      insert_after(const_iterator __pos,
		   _InputIterator __first, _InputIterator __last)
      {
	return _M_insert_after_dispatch(__pos, __first, __last,
				       typename cxx14::__detail::__fwd_is_integer<
					 _InputIterator>::__type());
      }

  template<typename _Tp, typename _Alloc>
    void
    forward_list<_Tp, _Alloc>::
    remove(const _Tp& __val)
    {
      _Node_base* __curr = &this->_M_impl._M_head;
      _Node_base* __extra = 0;

      while (_Node* __tmp = static_cast<_Node*>(__curr->_M_next))
        {
          if (*__tmp->_M_valptr() == __val)
	    {
	      if (__tmp->_M_valptr() != cxx14::addressof(__val))
		{
		  this->_M_erase_after(__curr);
		  continue;
		}
	      else
		__extra = __curr;
	    }
	  __curr = __curr->_M_next;
        }

      if (__extra)
	this->_M_erase_after(__extra);
    }

  template<typename _Tp, typename _Alloc>
    template<typename _Pred>
      void
      forward_list<_Tp, _Alloc>::
      remove_if(_Pred __pred)
      {
	_Node_base* __curr = &this->_M_impl._M_head;
        while (_Node* __tmp = static_cast<_Node*>(__curr->_M_next))
          {
            if (__pred(*__tmp->_M_valptr()))
              this->_M_erase_after(__curr);
            else
              __curr = __curr->_M_next;
          }
      }

  template<typename _Tp, typename _Alloc>
    template<typename _BinPred>
      void
      forward_list<_Tp, _Alloc>::
      unique(_BinPred __binary_pred)
      {
        iterator __first = begin();
        iterator __last = end();
        if (__first == __last)
          return;
        iterator __next = __first;
        while (++__next != __last)
        {
          if (__binary_pred(*__first, *__next))
            erase_after(__first);
          else
            __first = __next;
          __next = __first;
        }
      }

  template<typename _Tp, typename _Alloc>
    template<typename _Comp>
      void
      forward_list<_Tp, _Alloc>::
      merge(forward_list& __list, _Comp __comp)
      {
        // C++14 [forwardlist.ops] 允许自 merge：self-merge 是 no-op（LWG 3088
        // 后 std 实现显式守卫；GCC 6.4 基线缺该守卫，会把节点接到自身形成
        // 自环 → 死循环）。守卫放在唯一实现处，四个公开重载（含 tag 载体）
        // 都经此，行为与 list::merge 及 std 一致。
        if (this == cxx14::addressof(__list))
          return;
        _Node_base* __node = &this->_M_impl._M_head;
        while (__node->_M_next && __list._M_impl._M_head._M_next)
          {
            if (__comp(*static_cast<_Node*>
                       (__list._M_impl._M_head._M_next)->_M_valptr(),
                       *static_cast<_Node*>
                       (__node->_M_next)->_M_valptr()))
              __node->_M_transfer_after(&__list._M_impl._M_head,
                                        __list._M_impl._M_head._M_next);
            __node = __node->_M_next;
          }
        if (__list._M_impl._M_head._M_next)
          {
            __node->_M_next = __list._M_impl._M_head._M_next;
            __list._M_impl._M_head._M_next = 0;
          }
      }

  template<typename _Tp, typename _Alloc>
    bool
    operator==(const forward_list<_Tp, _Alloc>& __lx,
               const forward_list<_Tp, _Alloc>& __ly)
    {
      //  We don't have size() so we need to walk through both lists
      //  making sure both iterators are valid.
      typename forward_list<_Tp, _Alloc>::const_iterator __ix = __lx.cbegin();
      typename forward_list<_Tp, _Alloc>::const_iterator __iy = __ly.cbegin();
      while (__ix != __lx.cend() && __iy != __ly.cend())
        {
          if (*__ix != *__iy)
            return false;
          ++__ix;
          ++__iy;
        }
      if (__ix == __lx.cend() && __iy == __ly.cend())
        return true;
      else
        return false;
    }

  template<typename _Tp, class _Alloc>
    template<typename _Comp>
      void
      forward_list<_Tp, _Alloc>::
      sort(_Comp __comp)
      {
        // If `next' is 0, return immediately.
        _Node* __list = static_cast<_Node*>(this->_M_impl._M_head._M_next);
        if (!__list)
          return;

        unsigned long __insize = 1;

        while (1)
          {
            _Node* __p = __list;
            __list = 0;
            _Node* __tail = 0;

            // Count number of merges we do in this pass.
            unsigned long __nmerges = 0;

            while (__p)
              {
                ++__nmerges;
                // There exists a merge to be done.
                // Step `insize' places along from p.
                _Node* __q = __p;
                unsigned long __psize = 0;
                for (unsigned long __i = 0; __i < __insize; ++__i)
                  {
                    ++__psize;
                    __q = static_cast<_Node*>(__q->_M_next);
                    if (!__q)
                      break;
                  }

                // If q hasn't fallen off end, we have two lists to merge.
                unsigned long __qsize = __insize;

                // Now we have two lists; merge them.
                while (__psize > 0 || (__qsize > 0 && __q))
                  {
                    // Decide whether next node of merge comes from p or q.
                    _Node* __e;
                    if (__psize == 0)
                      {
                        // p is empty; e must come from q.
                        __e = __q;
                        __q = static_cast<_Node*>(__q->_M_next);
                        --__qsize;
                      }
                    else if (__qsize == 0 || !__q)
                      {
                        // q is empty; e must come from p.
                        __e = __p;
                        __p = static_cast<_Node*>(__p->_M_next);
                        --__psize;
                      }
                    // 稳定性（C++14 [forwardlist.ops] / 契约 #111）：等值元素
                    // 必须保持原相对顺序。判据取「q 不小于 p」而非「p 小于 q」：
                    // 当 !comp(*q, *p) 成立（含等值）时优先取 p 侧元素。GCC 6.4
                    // 基线写作 comp(*p, *q)，等值走 else 取 q → 等值组反转；
                    // GCC 15 已改为 !comp(*q, *p)。
                    else if (!__comp(*__q->_M_valptr(), *__p->_M_valptr()))
                      {
                        // First node of p is lower; e must come from p.
                        __e = __p;
                        __p = static_cast<_Node*>(__p->_M_next);
                        --__psize;
                      }
                    else
                      {
                        // First node of q is lower; e must come from q.
                        __e = __q;
                        __q = static_cast<_Node*>(__q->_M_next);
                        --__qsize;
                      }

                    // Add the next node to the merged list.
                    if (__tail)
                      __tail->_M_next = __e;
                    else
                      __list = __e;
                    __tail = __e;
                  }

                // Now p has stepped `insize' places along, and q has too.
                __p = __q;
              }
            __tail->_M_next = 0;

            // If we have done only one merge, we're finished.
            // Allow for nmerges == 0, the empty list case.
            if (__nmerges <= 1)
              {
                this->_M_impl._M_head._M_next = __list;
                return;
              }

            // Otherwise repeat, merging lists twice the size.
            __insize *= 2;
          }
      }
 
} // namespace cxx14



#endif // CXX14_CONTAINER_FORWARD_LIST_HPP
