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

#ifndef CXX14_CONTAINER_LIST_HPP
#define CXX14_CONTAINER_LIST_HPP 1


#include <cxx14/detail/platform/compiler/noexcept_spec.hpp>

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

namespace cxx14
{
typedef cxx14::true_type  __true_type;
typedef cxx14::false_type __false_type;

namespace __detail
{
template <typename _Alloc>
struct __list_has_pocma
{
	template <typename _A>
	static char _S_test(typename _A::propagate_on_container_move_assignment *);
	template <typename _A>
	static char (&_S_test(...))[2];
	enum { value = sizeof(_S_test<_Alloc>(0)) == 1 };
};

template <typename _Alloc, bool = __list_has_pocma<_Alloc>::value>
struct __list_pocma_select
{
	typedef cxx14::false_type type;
};

template <typename _Alloc>
struct __list_pocma_select<_Alloc, true>
{
	typedef typename _Alloc::propagate_on_container_move_assignment type;
};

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
	typedef typename __list_pocma_select<_Alloc>::type _Pocma;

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

	static void _S_on_swap(_Alloc &__one, _Alloc &__two)
	{
		::cxx14::detail::container::__alloc_on_swap(__one, __two);
	}

	static bool _S_propagate_on_copy_assign()
	{
		return _Base::propagate_on_container_copy_assignment::value;
	}

	static void _S_on_copy(_Alloc &__one, const _Alloc &__two)
	{
		::cxx14::detail::container::__alloc_on_copy(__one, __two);
	}

	static bool _S_propagate_on_move_assign()
	{
		return _Pocma::value;
	}

	static void _S_on_move(_Alloc &__one, _Alloc &__two)
	{
		_S_on_move_impl(__one, __two, _Pocma());
	}

	static void _S_on_move_impl(_Alloc &, _Alloc &, cxx14::false_type) { }

	static void _S_on_move_impl(_Alloc &__one, _Alloc &__two, cxx14::true_type)
	{
		__one = __two;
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
}
}

namespace cxx14
{
  namespace detail
  {
  namespace container
  {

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

  }
  }

  namespace __detail

  {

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

  }

  template<typename _Tp>
    struct _List_node : public __detail::_List_node_base
    {
      typedef typename cxx14::aligned_storage<
	sizeof(_Tp), cxx14::alignment_of<_Tp>::value>::type _Storage;
      _Storage _M_storage;
      _Tp*       _M_valptr()       { return reinterpret_cast<_Tp*>(&_M_storage); }
      _Tp const* _M_valptr() const { return reinterpret_cast<_Tp const*>(&_M_storage); }
    };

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

      __detail::_List_node_base* _M_node;
    };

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
	__detail::_List_node_base _M_node;

	_List_impl() 
	: _Node_alloc_type(), _M_node()
	{ }

	_List_impl(const _Node_alloc_type& __a) 
	: _Node_alloc_type(__a), _M_node()
	{ }

      };

      _List_impl _M_impl;

      size_t _M_get_size() const { return 0; }
      void _M_set_size(size_t) { }
      void _M_inc_size(size_t) { }
      void _M_dec_size(size_t) { }
      size_t _M_distance(const void*, const void*) const { return 0; }

      size_t _M_node_count() const
      {
	return _S_distance(_M_impl._M_node._M_next,
			   cxx14::addressof(_M_impl._M_node));
      }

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

  template<typename _Tp, typename _Alloc = cxx14::detail::container::allocator<_Tp> >
    class list : protected _List_base<_Tp, _Alloc>
    {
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
      typedef _List_node<_Tp>				 _Node;

      using _Base::_M_impl;
      using _Base::_M_put_node;
      using _Base::_M_get_node;
      using _Base::_M_get_Node_allocator;

      _Node*
      _M_create_node(const value_type& __x)
      {
	_Node* __p = this->_M_get_node();
	try
	  {
	    _Tp_alloc_type __alloc(_M_get_Node_allocator());
	    _Tp_alloc_traits::construct(__alloc, __p->_M_valptr(), __x);
	  }
	catch(...)
	  {
	    _M_put_node(__p);
	    throw;
	  }
	return __p;
      }

      _Node*
      _M_create_node()
      {
	_Node* __p = _M_get_node();
	try
	  {
	    _Tp_alloc_type __alloc(this->_M_get_Node_allocator());
	    _Tp_alloc_traits::construct(__alloc, __p->_M_valptr());
	  }
	catch(...)
	  {
	    this->_M_put_node(__p);
	    throw;
	  }
	return __p;
      }

      _Node*
      _M_create_node(const cxx14::tag<value_type>& __x)
      {
	_Node* __p = _M_get_node();
	try
	  {
	    _Tp_alloc_type __alloc(this->_M_get_Node_allocator());
	    ::cxx14::detail::container::__list_construct_tag(
		__alloc, __p->_M_valptr(), __x);
	  }
	catch(...)
	  {
	    this->_M_put_node(__p);
	    throw;
	  }
	return __p;
      }

#define CXX14_LIST_NODE_ARGS_1(_A1)                                                        \
      template <typename _A1>                                                              \
      _Node* _M_create_node(_A1& __a1)                                               \
      {                                                                                    \
	_Node* __p = _M_get_node();                                                  \
	try                                                                              \
	  {                                                                                \
	    _Tp_alloc_type __alloc(this->_M_get_Node_allocator());                               \
	    _Tp_alloc_traits::construct(__alloc, __p->_M_valptr(), __a1);                  \
	  }                                                                                \
	catch(...)                                                                       \
	  {                                                                                \
	    this->_M_put_node(__p);                                                              \
	    throw;                                                       \
	  }                                                                                \
	return __p;                                                                        \
      }
#define CXX14_LIST_NODE_ARGS_2(_A1, _A2)                                                   \
      template <typename _A1, typename _A2>                                                \
      _Node* _M_create_node(_A1& __a1, _A2& __a2)                              \
      {                                                                                    \
	_Node* __p = _M_get_node();                                                  \
	try                                                                              \
	  {                                                                                \
	    _Tp_alloc_type __alloc(this->_M_get_Node_allocator());                               \
	    _Tp_alloc_traits::construct(__alloc, __p->_M_valptr(), __a1, __a2);            \
	  }                                                                                \
	catch(...)                                                                       \
	  {                                                                                \
	    this->_M_put_node(__p);                                                              \
	    throw;                                                       \
	  }                                                                                \
	return __p;                                                                        \
      }
#define CXX14_LIST_NODE_ARGS_3(_A1, _A2, _A3)                                              \
      template <typename _A1, typename _A2, typename _A3>                                  \
      _Node* _M_create_node(_A1& __a1, _A2& __a2, _A3& __a3)             \
      {                                                                                    \
	_Node* __p = _M_get_node();                                                  \
	try                                                                              \
	  {                                                                                \
	    _Tp_alloc_type __alloc(this->_M_get_Node_allocator());                               \
	    _Tp_alloc_traits::construct(__alloc, __p->_M_valptr(), __a1, __a2, __a3);      \
	  }                                                                                \
	catch(...)                                                                       \
	  {                                                                                \
	    this->_M_put_node(__p);                                                              \
	    throw;                                                       \
	  }                                                                                \
	return __p;                                                                        \
      }
#define CXX14_LIST_NODE_ARGS_4(_A1, _A2, _A3, _A4)                                         \
      template <typename _A1, typename _A2, typename _A3, typename _A4>                    \
      _Node* _M_create_node(_A1& __a1, _A2& __a2, _A3& __a3,             \
			    _A4& __a4)                                               \
      {                                                                                    \
	_Node* __p = _M_get_node();                                                  \
	try                                                                              \
	  {                                                                                \
	    _Tp_alloc_type __alloc(this->_M_get_Node_allocator());                               \
	    _Tp_alloc_traits::construct(__alloc, __p->_M_valptr(), __a1, __a2, __a3,       \
					__a4);                                             \
	  }                                                                                \
	catch(...)                                                                       \
	  {                                                                                \
	    this->_M_put_node(__p);                                                              \
	    throw;                                                       \
	  }                                                                                \
	return __p;                                                                        \
      }
#define CXX14_LIST_NODE_ARGS_5(_A1, _A2, _A3, _A4, _A5)                                    \
      template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>      \
      _Node* _M_create_node(_A1& __a1, _A2& __a2, _A3& __a3,             \
			    _A4& __a4, _A5& __a5)                              \
      {                                                                                    \
	_Node* __p = _M_get_node();                                                  \
	try                                                                              \
	  {                                                                                \
	    _Tp_alloc_type __alloc(this->_M_get_Node_allocator());                               \
	    _Tp_alloc_traits::construct(__alloc, __p->_M_valptr(), __a1, __a2, __a3,       \
					__a4, __a5);                                       \
	  }                                                                                \
	catch(...)                                                                       \
	  {                                                                                \
	    this->_M_put_node(__p);                                                              \
	    throw;                                                       \
	  }                                                                                \
	return __p;                                                                        \
      }
#define CXX14_LIST_NODE_ARGS_6(_A1, _A2, _A3, _A4, _A5, _A6)                               \
      template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5,      \
		typename _A6>                                                              \
      _Node* _M_create_node(_A1& __a1, _A2& __a2, _A3& __a3,             \
			    _A4& __a4, _A5& __a5, _A6& __a6)             \
      {                                                                                    \
	_Node* __p = _M_get_node();                                                  \
	try                                                                              \
	  {                                                                                \
	    _Tp_alloc_type __alloc(this->_M_get_Node_allocator());                               \
	    _Tp_alloc_traits::construct(__alloc, __p->_M_valptr(), __a1, __a2, __a3,       \
					__a4, __a5, __a6);                                 \
	  }                                                                                \
	catch(...)                                                                       \
	  {                                                                                \
	    this->_M_put_node(__p);                                                              \
	    throw;                                                       \
	  }                                                                                \
	return __p;                                                                        \
      }
#define CXX14_LIST_NODE_ARGS_7(_A1, _A2, _A3, _A4, _A5, _A6, _A7)                          \
      template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5,      \
		typename _A6, typename _A7>                                                \
      _Node* _M_create_node(_A1& __a1, _A2& __a2, _A3& __a3,             \
			    _A4& __a4, _A5& __a5, _A6& __a6,             \
			    _A7& __a7)                                               \
      {                                                                                    \
	_Node* __p = _M_get_node();                                                  \
	try                                                                              \
	  {                                                                                \
	    _Tp_alloc_type __alloc(this->_M_get_Node_allocator());                               \
	    _Tp_alloc_traits::construct(__alloc, __p->_M_valptr(), __a1, __a2, __a3,       \
					__a4, __a5, __a6, __a7);                           \
	  }                                                                                \
	catch(...)                                                                       \
	  {                                                                                \
	    this->_M_put_node(__p);                                                              \
	    throw;                                                       \
	  }                                                                                \
	return __p;                                                                        \
      }
#define CXX14_LIST_NODE_ARGS_8(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8)                     \
      template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5,      \
		typename _A6, typename _A7, typename _A8>                                  \
      _Node* _M_create_node(_A1& __a1, _A2& __a2, _A3& __a3,             \
			    _A4& __a4, _A5& __a5, _A6& __a6,             \
			    _A7& __a7, _A8& __a8)                              \
      {                                                                                    \
	_Node* __p = _M_get_node();                                                  \
	try                                                                              \
	  {                                                                                \
	    _Tp_alloc_type __alloc(this->_M_get_Node_allocator());                               \
	    _Tp_alloc_traits::construct(__alloc, __p->_M_valptr(), __a1, __a2, __a3,       \
					__a4, __a5, __a6, __a7, __a8);                     \
	  }                                                                                \
	catch(...)                                                                       \
	  {                                                                                \
	    this->_M_put_node(__p);                                                              \
	    throw;                                                       \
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

      list()
      : _Base() { }

      explicit
      list(const allocator_type& __a) CXX14_DETAIL_NOEXCEPT
      : _Base(_Node_alloc_type(__a)) { }

      explicit
      list(size_type __n, const allocator_type& __a = allocator_type())
      : _Base(_Node_alloc_type(__a))
      { _M_default_initialize(__n); }

      list(size_type __n, const value_type& __value,
	   const allocator_type& __a = allocator_type())
      : _Base(_Node_alloc_type(__a))
      { _M_fill_initialize(__n, __value); }

      list(const list& __x)
      : _Base(_Node_alloc_traits::_S_select_on_copy(
		  __x._M_get_Node_allocator()))
      { _M_initialize_dispatch(__x.begin(), __x.end(), __false_type()); }

      list(const list& __x, const allocator_type& __a)
      : _Base(_Node_alloc_type(__a))
      { _M_initialize_dispatch(__x.begin(), __x.end(), __false_type()); }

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

      template<typename _InputIterator>
        list(_InputIterator __first, _InputIterator __last,
	     const allocator_type& __a = allocator_type())
	: _Base(_Node_alloc_type(__a))
        { 
	  typedef typename cxx14::__detail::__is_integer<_InputIterator>::__type _Integral;
	  _M_initialize_dispatch(__first, __last, _Integral());
	}

      list&
      operator=(const list& __x);

      void
      assign(size_type __n, const value_type& __val)
      { _M_fill_assign(__n, __val); }

      template<typename _InputIterator>
        void
        assign(_InputIterator __first, _InputIterator __last)
        {
	  typedef typename cxx14::__detail::__is_integer<_InputIterator>::__type _Integral;
	  _M_assign_dispatch(__first, __last, _Integral());
	}

      allocator_type
      get_allocator() const CXX14_DETAIL_NOEXCEPT
      { return allocator_type(_Base::_M_get_Node_allocator()); }

      list(const cxx14::tag<list>& __x) CXX14_DETAIL_NOEXCEPT
      : _Base(_Node_alloc_type(__x.get()._M_get_Node_allocator()))
      { _M_steal_nodes(__x.get()); }

      list&
      operator=(const cxx14::tag<list>& __x)
      {
	if (this != &__x.get())
	  {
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
#define CXX14_LIST_EMPLACE_1(_CV, _A1)                                                          \
      template <typename _A1>                                                              \
      iterator emplace(const_iterator __position, _CV _A1& __a1)                               \
      {                                                                                    \
	_Node* __p = _M_create_node(__a1);                                                 \
	__p->_M_hook(__position._M_const_cast()._M_node);                                  \
	this->_M_inc_size(1);                                                              \
	return iterator(__p);                                                              \
      }                                                                                    \
      template <typename _A1>                                                              \
      void emplace_back(_CV _A1& __a1)                                                   \
      {                                                                                    \
	_Node* __p = _M_create_node(__a1);                                                 \
	__p->_M_hook(&this->_M_impl._M_node);                                              \
	this->_M_inc_size(1);                                                              \
      }                                                                                    \
      template <typename _A1>                                                              \
      void emplace_front(_CV _A1& __a1)                                                  \
      {                                                                                    \
	_Node* __p = _M_create_node(__a1);                                                 \
	__p->_M_hook(this->_M_impl._M_node._M_next);                                       \
	this->_M_inc_size(1);                                                              \
      }
#define CXX14_LIST_EMPLACE_2(_CV, _A1, _A2)                                                     \
      template <typename _A1, typename _A2>                                                \
      iterator emplace(const_iterator __position, _CV _A1& __a1, _CV _A2& __a2)             \
      {                                                                                    \
	_Node* __p = _M_create_node(__a1, __a2);                                           \
	__p->_M_hook(__position._M_const_cast()._M_node);                                  \
	this->_M_inc_size(1);                                                              \
	return iterator(__p);                                                              \
      }                                                                                    \
      template <typename _A1, typename _A2>                                                \
      void emplace_back(_CV _A1& __a1, _CV _A2& __a2)                                  \
      {                                                                                    \
	_Node* __p = _M_create_node(__a1, __a2);                                           \
	__p->_M_hook(&this->_M_impl._M_node);                                              \
	this->_M_inc_size(1);                                                              \
      }                                                                                    \
      template <typename _A1, typename _A2>                                                \
      void emplace_front(_CV _A1& __a1, _CV _A2& __a2)                                 \
      {                                                                                    \
	_Node* __p = _M_create_node(__a1, __a2);                                           \
	__p->_M_hook(this->_M_impl._M_node._M_next);                                       \
	this->_M_inc_size(1);                                                              \
      }
#define CXX14_LIST_EMPLACE_3(_CV, _A1, _A2, _A3)                                                \
      template <typename _A1, typename _A2, typename _A3>                                  \
      iterator emplace(const_iterator __position, _CV _A1& __a1, _CV _A2& __a2,              \
		       _CV _A3& __a3)                                                    \
      {                                                                                    \
	_Node* __p = _M_create_node(__a1, __a2, __a3);                                     \
	__p->_M_hook(__position._M_const_cast()._M_node);                                  \
	this->_M_inc_size(1);                                                              \
	return iterator(__p);                                                              \
      }                                                                                    \
      template <typename _A1, typename _A2, typename _A3>                                  \
      void emplace_back(_CV _A1& __a1, _CV _A2& __a2, _CV _A3& __a3)                 \
      {                                                                                    \
	_Node* __p = _M_create_node(__a1, __a2, __a3);                                     \
	__p->_M_hook(&this->_M_impl._M_node);                                              \
	this->_M_inc_size(1);                                                              \
      }                                                                                    \
      template <typename _A1, typename _A2, typename _A3>                                  \
      void emplace_front(_CV _A1& __a1, _CV _A2& __a2, _CV _A3& __a3)                \
      {                                                                                    \
	_Node* __p = _M_create_node(__a1, __a2, __a3);                                     \
	__p->_M_hook(this->_M_impl._M_node._M_next);                                       \
	this->_M_inc_size(1);                                                              \
      }
#define CXX14_LIST_EMPLACE_4(_CV, _A1, _A2, _A3, _A4)                                           \
      template <typename _A1, typename _A2, typename _A3, typename _A4>                    \
      iterator emplace(const_iterator __position, _CV _A1& __a1, _CV _A2& __a2,              \
		       _CV _A3& __a3, _CV _A4& __a4)                                  \
      {                                                                                    \
	_Node* __p = _M_create_node(__a1, __a2, __a3, __a4);                               \
	__p->_M_hook(__position._M_const_cast()._M_node);                                  \
	this->_M_inc_size(1);                                                              \
	return iterator(__p);                                                              \
      }                                                                                    \
      template <typename _A1, typename _A2, typename _A3, typename _A4>                    \
      void emplace_back(_CV _A1& __a1, _CV _A2& __a2, _CV _A3& __a3,                 \
			_CV _A4& __a4)                                                   \
      {                                                                                    \
	_Node* __p = _M_create_node(__a1, __a2, __a3, __a4);                               \
	__p->_M_hook(&this->_M_impl._M_node);                                              \
	this->_M_inc_size(1);                                                              \
      }                                                                                    \
      template <typename _A1, typename _A2, typename _A3, typename _A4>                    \
      void emplace_front(_CV _A1& __a1, _CV _A2& __a2, _CV _A3& __a3,                \
			 _CV _A4& __a4)                                                  \
      {                                                                                    \
	_Node* __p = _M_create_node(__a1, __a2, __a3, __a4);                               \
	__p->_M_hook(this->_M_impl._M_node._M_next);                                       \
	this->_M_inc_size(1);                                                              \
      }
#define CXX14_LIST_EMPLACE_5(_CV, _A1, _A2, _A3, _A4, _A5)                                      \
      template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>      \
      iterator emplace(const_iterator __position, _CV _A1& __a1, _CV _A2& __a2,              \
		       _CV _A3& __a3, _CV _A4& __a4, _CV _A5& __a5)                 \
      {                                                                                    \
	_Node* __p = _M_create_node(__a1, __a2, __a3, __a4, __a5);                         \
	__p->_M_hook(__position._M_const_cast()._M_node);                                  \
	this->_M_inc_size(1);                                                              \
	return iterator(__p);                                                              \
      }                                                                                    \
      template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>      \
      void emplace_back(_CV _A1& __a1, _CV _A2& __a2, _CV _A3& __a3,                 \
			_CV _A4& __a4, _CV _A5& __a5)                                  \
      {                                                                                    \
	_Node* __p = _M_create_node(__a1, __a2, __a3, __a4, __a5);                         \
	__p->_M_hook(&this->_M_impl._M_node);                                              \
	this->_M_inc_size(1);                                                              \
      }                                                                                    \
      template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>      \
      void emplace_front(_CV _A1& __a1, _CV _A2& __a2, _CV _A3& __a3,                \
			 _CV _A4& __a4, _CV _A5& __a5)                                 \
      {                                                                                    \
	_Node* __p = _M_create_node(__a1, __a2, __a3, __a4, __a5);                         \
	__p->_M_hook(this->_M_impl._M_node._M_next);                                       \
	this->_M_inc_size(1);                                                              \
      }
#define CXX14_LIST_EMPLACE_6(_CV, _A1, _A2, _A3, _A4, _A5, _A6)                                 \
      template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5,      \
		typename _A6>                                                              \
      iterator emplace(const_iterator __position, _CV _A1& __a1, _CV _A2& __a2,              \
		       _CV _A3& __a3, _CV _A4& __a4, _CV _A5& __a5,                 \
		       _CV _A6& __a6)                                                    \
      {                                                                                    \
	_Node* __p = _M_create_node(__a1, __a2, __a3, __a4, __a5, __a6);                   \
	__p->_M_hook(__position._M_const_cast()._M_node);                                  \
	this->_M_inc_size(1);                                                              \
	return iterator(__p);                                                              \
      }                                                                                    \
      template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5,      \
		typename _A6>                                                              \
      void emplace_back(_CV _A1& __a1, _CV _A2& __a2, _CV _A3& __a3,                 \
			_CV _A4& __a4, _CV _A5& __a5, _CV _A6& __a6)                 \
      {                                                                                    \
	_Node* __p = _M_create_node(__a1, __a2, __a3, __a4, __a5, __a6);                   \
	__p->_M_hook(&this->_M_impl._M_node);                                              \
	this->_M_inc_size(1);                                                              \
      }                                                                                    \
      template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5,      \
		typename _A6>                                                              \
      void emplace_front(_CV _A1& __a1, _CV _A2& __a2, _CV _A3& __a3,                \
			 _CV _A4& __a4, _CV _A5& __a5, _CV _A6& __a6)                \
      {                                                                                    \
	_Node* __p = _M_create_node(__a1, __a2, __a3, __a4, __a5, __a6);                   \
	__p->_M_hook(this->_M_impl._M_node._M_next);                                       \
	this->_M_inc_size(1);                                                              \
      }
#define CXX14_LIST_EMPLACE_7(_CV, _A1, _A2, _A3, _A4, _A5, _A6, _A7)                            \
      template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5,      \
		typename _A6, typename _A7>                                                \
      iterator emplace(const_iterator __position, _CV _A1& __a1, _CV _A2& __a2,              \
		       _CV _A3& __a3, _CV _A4& __a4, _CV _A5& __a5,                 \
		       _CV _A6& __a6, _CV _A7& __a7)                                  \
      {                                                                                    \
	_Node* __p = _M_create_node(__a1, __a2, __a3, __a4, __a5, __a6, __a7);             \
	__p->_M_hook(__position._M_const_cast()._M_node);                                  \
	this->_M_inc_size(1);                                                              \
	return iterator(__p);                                                              \
      }                                                                                    \
      template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5,      \
		typename _A6, typename _A7>                                                \
      void emplace_back(_CV _A1& __a1, _CV _A2& __a2, _CV _A3& __a3,                 \
			_CV _A4& __a4, _CV _A5& __a5, _CV _A6& __a6,                 \
			_CV _A7& __a7)                                                   \
      {                                                                                    \
	_Node* __p = _M_create_node(__a1, __a2, __a3, __a4, __a5, __a6, __a7);             \
	__p->_M_hook(&this->_M_impl._M_node);                                              \
	this->_M_inc_size(1);                                                              \
      }                                                                                    \
      template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5,      \
		typename _A6, typename _A7>                                                \
      void emplace_front(_CV _A1& __a1, _CV _A2& __a2, _CV _A3& __a3,                \
			 _CV _A4& __a4, _CV _A5& __a5, _CV _A6& __a6,                \
			 _CV _A7& __a7)                                                  \
      {                                                                                    \
	_Node* __p = _M_create_node(__a1, __a2, __a3, __a4, __a5, __a6, __a7);             \
	__p->_M_hook(this->_M_impl._M_node._M_next);                                       \
	this->_M_inc_size(1);                                                              \
      }
#define CXX14_LIST_EMPLACE_8(_CV, _A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8)                       \
      template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5,      \
		typename _A6, typename _A7, typename _A8>                                  \
      iterator emplace(const_iterator __position, _CV _A1& __a1, _CV _A2& __a2,              \
		       _CV _A3& __a3, _CV _A4& __a4, _CV _A5& __a5,                 \
		       _CV _A6& __a6, _CV _A7& __a7, _CV _A8& __a8)                 \
      {                                                                                    \
	_Node* __p = _M_create_node(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);       \
	__p->_M_hook(__position._M_const_cast()._M_node);                                  \
	this->_M_inc_size(1);                                                              \
	return iterator(__p);                                                              \
      }                                                                                    \
      template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5,      \
		typename _A6, typename _A7, typename _A8>                                  \
      void emplace_back(_CV _A1& __a1, _CV _A2& __a2, _CV _A3& __a3,                 \
			_CV _A4& __a4, _CV _A5& __a5, _CV _A6& __a6,                 \
			_CV _A7& __a7, _CV _A8& __a8)                                  \
      {                                                                                    \
	_Node* __p = _M_create_node(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);       \
	__p->_M_hook(&this->_M_impl._M_node);                                              \
	this->_M_inc_size(1);                                                              \
      }                                                                                    \
      template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5,      \
		typename _A6, typename _A7, typename _A8>                                  \
      void emplace_front(_CV _A1& __a1, _CV _A2& __a2, _CV _A3& __a3,                \
			 _CV _A4& __a4, _CV _A5& __a5, _CV _A6& __a6,                \
			 _CV _A7& __a7, _CV _A8& __a8)                                 \
      {                                                                                    \
	_Node* __p = _M_create_node(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);       \
	__p->_M_hook(this->_M_impl._M_node._M_next);                                       \
	this->_M_inc_size(1);                                                              \
      }
CXX14_LIST_EMPLACE_0()
CXX14_LIST_EMPLACE_1(const, _A1)
#define CXX14_EMPLACE_NC
CXX14_LIST_EMPLACE_1(CXX14_EMPLACE_NC, _A1)
CXX14_LIST_EMPLACE_2(const, _A1, _A2)
CXX14_LIST_EMPLACE_2(CXX14_EMPLACE_NC, _A1, _A2)
CXX14_LIST_EMPLACE_3(const, _A1, _A2, _A3)
CXX14_LIST_EMPLACE_3(CXX14_EMPLACE_NC, _A1, _A2, _A3)
CXX14_LIST_EMPLACE_4(const, _A1, _A2, _A3, _A4)
CXX14_LIST_EMPLACE_4(CXX14_EMPLACE_NC, _A1, _A2, _A3, _A4)
CXX14_LIST_EMPLACE_5(const, _A1, _A2, _A3, _A4, _A5)
CXX14_LIST_EMPLACE_5(CXX14_EMPLACE_NC, _A1, _A2, _A3, _A4, _A5)
CXX14_LIST_EMPLACE_6(const, _A1, _A2, _A3, _A4, _A5, _A6)
CXX14_LIST_EMPLACE_6(CXX14_EMPLACE_NC, _A1, _A2, _A3, _A4, _A5, _A6)
CXX14_LIST_EMPLACE_7(const, _A1, _A2, _A3, _A4, _A5, _A6, _A7)
CXX14_LIST_EMPLACE_7(CXX14_EMPLACE_NC, _A1, _A2, _A3, _A4, _A5, _A6, _A7)
CXX14_LIST_EMPLACE_8(const, _A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8)
CXX14_LIST_EMPLACE_8(CXX14_EMPLACE_NC, _A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8)
#undef CXX14_EMPLACE_NC
#undef CXX14_LIST_EMPLACE_0
#undef CXX14_LIST_EMPLACE_1
#undef CXX14_LIST_EMPLACE_2
#undef CXX14_LIST_EMPLACE_3
#undef CXX14_LIST_EMPLACE_4
#undef CXX14_LIST_EMPLACE_5
#undef CXX14_LIST_EMPLACE_6
#undef CXX14_LIST_EMPLACE_7
#undef CXX14_LIST_EMPLACE_8

      void splice(const_iterator __position, const cxx14::tag<list>& __x) CXX14_DETAIL_NOEXCEPT
      { splice(__position, __x.get()); }

      void splice(const_iterator __position, const cxx14::tag<list>& __x, const_iterator __i) CXX14_DETAIL_NOEXCEPT
      { splice(__position, __x.get(), __i); }

      void splice(const_iterator __position, const cxx14::tag<list>& __x,
		  const_iterator __first, const_iterator __last) CXX14_DETAIL_NOEXCEPT
      { splice(__position, __x.get(), __first, __last); }

      void merge(const cxx14::tag<list>& __x)
      { merge(__x.get()); }

      template <typename _StrictWeakOrdering>
      void merge(const cxx14::tag<list>& __x, _StrictWeakOrdering __comp)
      { merge(__x.get(), __comp); }

      iterator
      begin() CXX14_DETAIL_NOEXCEPT
      { return iterator(this->_M_impl._M_node._M_next); }

      const_iterator
      begin() const CXX14_DETAIL_NOEXCEPT
      { return const_iterator(this->_M_impl._M_node._M_next); }

      iterator
      end() CXX14_DETAIL_NOEXCEPT
      { return iterator(&this->_M_impl._M_node); }

      const_iterator
      end() const CXX14_DETAIL_NOEXCEPT
      { return const_iterator(&this->_M_impl._M_node); }

      reverse_iterator
      rbegin() CXX14_DETAIL_NOEXCEPT
      { return reverse_iterator(end()); }

      const_reverse_iterator
      rbegin() const CXX14_DETAIL_NOEXCEPT
      { return const_reverse_iterator(end()); }

      reverse_iterator
      rend() CXX14_DETAIL_NOEXCEPT
      { return reverse_iterator(begin()); }

      const_reverse_iterator
      rend() const CXX14_DETAIL_NOEXCEPT
      { return const_reverse_iterator(begin()); }

      const_iterator
      cbegin() const CXX14_DETAIL_NOEXCEPT
      { return const_iterator(this->_M_impl._M_node._M_next); }

      const_iterator
      cend() const CXX14_DETAIL_NOEXCEPT
      { return const_iterator(&this->_M_impl._M_node); }

      const_reverse_iterator
      crbegin() const CXX14_DETAIL_NOEXCEPT
      { return const_reverse_iterator(end()); }

      const_reverse_iterator
      crend() const CXX14_DETAIL_NOEXCEPT
      { return const_reverse_iterator(begin()); }

      bool
      empty() const CXX14_DETAIL_NOEXCEPT
      { return this->_M_impl._M_node._M_next == &this->_M_impl._M_node; }

      size_type
      size() const CXX14_DETAIL_NOEXCEPT
      { return this->_M_node_count(); }

      size_type
      max_size() const CXX14_DETAIL_NOEXCEPT
      { return _Node_alloc_traits::max_size(_M_get_Node_allocator()); }

      void
      resize(size_type __new_size);

      void
      resize(size_type __new_size, const value_type& __x);

      reference
      front() CXX14_DETAIL_NOEXCEPT
      { return *begin(); }

      const_reference
      front() const CXX14_DETAIL_NOEXCEPT
      { return *begin(); }

      reference
      back() CXX14_DETAIL_NOEXCEPT
      { 
	iterator __tmp = end();
	--__tmp;
	return *__tmp;
      }

      const_reference
      back() const CXX14_DETAIL_NOEXCEPT
      { 
	const_iterator __tmp = end();
	--__tmp;
	return *__tmp;
      }

      void
      push_front(const value_type& __x)
      { this->_M_insert(begin(), __x); }

      void
      pop_front() CXX14_DETAIL_NOEXCEPT
      { this->_M_erase(begin()); }

      void
      push_back(const value_type& __x)
      { this->_M_insert(end(), __x); }

      void
      pop_back() CXX14_DETAIL_NOEXCEPT
      { this->_M_erase(iterator(this->_M_impl._M_node._M_prev)); }

      iterator
      insert(const_iterator __position, const value_type& __x);

      iterator
      insert(const_iterator __position, size_type __n, const value_type& __x);

      template<typename _InputIterator>
	iterator
	insert(const_iterator __position, _InputIterator __first,
	       _InputIterator __last);

      iterator
      erase(const_iterator __position);

      iterator
      erase(const_iterator __first, const_iterator __last)
      {
	while (__first != __last)
	  __first = erase(__first);
	return __last._M_const_cast();
      }

      void
      swap(list& __x) CXX14_DETAIL_NOEXCEPT
      {
	__detail::_List_node_base::swap(this->_M_impl._M_node,
				        __x._M_impl._M_node);

	size_t __xsize = __x._M_get_size();
	__x._M_set_size(this->_M_get_size());
	this->_M_set_size(__xsize);

	_Node_alloc_traits::_S_on_swap(this->_M_get_Node_allocator(),
                                       __x._M_get_Node_allocator());
      }

      void
      clear() CXX14_DETAIL_NOEXCEPT
      {
        _Base::_M_clear();
        _Base::_M_init();
      }

      void
      splice(const_iterator __position, list& __x) CXX14_DETAIL_NOEXCEPT
      {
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

      void
      splice(const_iterator __position, list& __x, const_iterator __i) CXX14_DETAIL_NOEXCEPT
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

      void
      splice(const_iterator __position, list& __x, const_iterator __first,
	     const_iterator __last) CXX14_DETAIL_NOEXCEPT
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

      void
      remove(const _Tp& __value);

      template<typename _Predicate>
        void
        remove_if(_Predicate);

      void
      unique();

      template<typename _BinaryPredicate>
        void
        unique(_BinaryPredicate);

      void
      merge(list& __x);

      template<typename _StrictWeakOrdering>
        void
        merge(list& __x, _StrictWeakOrdering __comp);

      void
      reverse() CXX14_DETAIL_NOEXCEPT
      { this->_M_impl._M_node._M_reverse(); }

      void
      sort();

      template<typename _StrictWeakOrdering>
        void
        sort(_StrictWeakOrdering);

    protected:

      template<typename _Integer>
        void
        _M_initialize_dispatch(_Integer __n, _Integer __x, __true_type)
        { _M_fill_initialize(static_cast<size_type>(__n), __x); }

      template<typename _InputIterator>
        void
        _M_initialize_dispatch(_InputIterator __first, _InputIterator __last,
			       __false_type)
        {
	  for (; __first != __last; ++__first)
	    emplace_back(*__first);
	}

      void
      _M_fill_initialize(size_type __n, const value_type& __x)
      {
	for (; __n; --__n)
	  push_back(__x);
      }

      void
      _M_default_initialize(size_type __n)
      {
	for (; __n; --__n)
	  emplace_back();
      }

      void
      _M_default_append(size_type __n);

      template<typename _Integer>
        void
        _M_assign_dispatch(_Integer __n, _Integer __val, __true_type)
        { _M_fill_assign(__n, __val); }

      template<typename _InputIterator>
        void
        _M_assign_dispatch(_InputIterator __first, _InputIterator __last,
			   __false_type);

      void
      _M_fill_assign(size_type __n, const value_type& __val);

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

      void
      _M_transfer(iterator __position, iterator __first, iterator __last)
      { __position._M_node->_M_transfer(__first._M_node, __last._M_node); }

      void
      _M_insert(iterator __position, const value_type& __x)
      {
        _Node* __tmp = _M_create_node(__x);
        __tmp->_M_hook(__position._M_node);
	this->_M_inc_size(1);
      }

      void
      _M_erase(iterator __position) 
      {
	this->_M_dec_size(1);
        __position._M_node->_M_unhook();
        _Node* __n = static_cast<_Node*>(__position._M_node);
	_Node_alloc_traits::destroy(_M_get_Node_allocator(), __n->_M_valptr());

        _M_put_node(__n);
      }

      void
      _M_check_equal_allocators(list& __x) 
      {
	if (!(_M_get_Node_allocator() == __x._M_get_Node_allocator()))
	  CXX14_BUILTIN_ABORT();
      }

      const_iterator
      _M_resize_pos(size_type& __new_size) const;

      void
      _M_move_assign(list& __x, cxx14::true_type)
      {
	this->_M_clear();
	this->_M_init();
	_M_steal_nodes(__x);
	_Node_alloc_traits::_S_on_move(this->_M_get_Node_allocator(),
				       __x._M_get_Node_allocator());
      }

      void
      _M_move_assign(list& __x, cxx14::false_type)
      {
	if (this->_M_get_Node_allocator() == __x._M_get_Node_allocator())
	  _M_move_assign(__x, cxx14::true_type());
	else
	  {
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

  template<typename _Tp, typename _Alloc>
    inline bool
    operator==(const list<_Tp, _Alloc>& __x, const list<_Tp, _Alloc>& __y)
    {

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

  template<typename _Tp, typename _Alloc>
    inline bool
    operator<(const list<_Tp, _Alloc>& __x, const list<_Tp, _Alloc>& __y)
    { return cxx14::lexicographical_compare(__x.begin(), __x.end(),
					  __y.begin(), __y.end()); }

  template<typename _Tp, typename _Alloc>
    inline bool
    operator!=(const list<_Tp, _Alloc>& __x, const list<_Tp, _Alloc>& __y)
    { return !(__x == __y); }

  template<typename _Tp, typename _Alloc>
    inline bool
    operator>(const list<_Tp, _Alloc>& __x, const list<_Tp, _Alloc>& __y)
    { return __y < __x; }

  template<typename _Tp, typename _Alloc>
    inline bool
    operator<=(const list<_Tp, _Alloc>& __x, const list<_Tp, _Alloc>& __y)
    { return !(__y < __x); }

  template<typename _Tp, typename _Alloc>
    inline bool
    operator>=(const list<_Tp, _Alloc>& __x, const list<_Tp, _Alloc>& __y)
    { return !(__x < __y); }

  template<typename _Tp, typename _Alloc>
    inline void
    swap(list<_Tp, _Alloc>& __x, list<_Tp, _Alloc>& __y)
    
    { __x.swap(__y); }

}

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
	  _Node_alloc_traits::destroy(_M_get_Node_allocator(), __val);
	  _M_put_node(__tmp);
	}
    }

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

  template<typename _Tp, typename _Alloc>
    typename list<_Tp, _Alloc>::const_iterator
    list<_Tp, _Alloc>::
    _M_resize_pos(size_type& __new_size) const
    {
      const_iterator __i;
      size_type __len = 0;
      for (__i = begin(); __i != end() && __len < __new_size; ++__i, ++__len)
        ;
      __new_size -= __len;
      return __i;
    }

  template<typename _Tp, typename _Alloc>
    void
    list<_Tp, _Alloc>::
    _M_default_append(size_type __n)
    {
      size_type __i = 0;
      try
	{
	  for (; __i < __n; ++__i)
	    emplace_back();
	}
      catch(...)
	{
	  for (; __i; --__i)
	    pop_back();
	  throw;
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
	  if (_Node_alloc_traits::_S_propagate_on_copy_assign())
	    {
	      _Node_alloc_type& __this_alloc = this->_M_get_Node_allocator();
	      const _Node_alloc_type& __that_alloc
		= __x._M_get_Node_allocator();
	      if (!_Node_alloc_traits::_S_always_equal()
		  && __this_alloc != __that_alloc)
		clear();
	      _Node_alloc_traits::_S_on_copy(__this_alloc, __that_alloc);
	    }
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
      if (this != cxx14::addressof(__x))
	{
	  _M_check_equal_allocators(__x);

	  iterator __first1 = begin();
	  iterator __last1 = end();
	  iterator __first2 = __x.begin();
	  iterator __last2 = __x.end();
	  const size_t __orig_size = __x.size();
	  try {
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
	  catch(...)
	    {
	      const size_t __dist = cxx14::distance(__first2, __last2);
	      this->_M_inc_size(__orig_size - __dist);
	      __x._M_set_size(__dist);
	      throw;
	    }
	}
    }

  template<typename _Tp, typename _Alloc>
    template <typename _StrictWeakOrdering>
      void
      list<_Tp, _Alloc>::
      merge(list& __x, _StrictWeakOrdering __comp)
      {
	if (this != cxx14::addressof(__x))
	  {
	    _M_check_equal_allocators(__x);

	    iterator __first1 = begin();
	    iterator __last1 = end();
	    iterator __first2 = __x.begin();
	    iterator __last2 = __x.end();
	    const size_t __orig_size = __x.size();
	    try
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
	    catch(...)
	      {
		const size_t __dist = cxx14::distance(__first2, __last2);
		this->_M_inc_size(__orig_size - __dist);
		__x._M_set_size(__dist);
		throw;
	      }
	  }
      }

  template<typename _Tp, typename _Alloc>
    void
    list<_Tp, _Alloc>::
    sort()
    {
      if (this->_M_impl._M_node._M_next != &this->_M_impl._M_node
	  && this->_M_impl._M_node._M_next->_M_next != &this->_M_impl._M_node)
      {
        list __carry;
        list __tmp[64];
        list * __fill = __tmp;
        list * __counter;

	try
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
	catch(...)
	  {
	    for (__counter = __tmp;
		 __counter != __tmp + sizeof(__tmp) / sizeof(__tmp[0]);
		 ++__counter)
	      this->splice(this->end(), *__counter);
	    this->splice(this->end(), __carry);
	    throw;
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
	if (this->_M_impl._M_node._M_next != &this->_M_impl._M_node
	    && this->_M_impl._M_node._M_next->_M_next != &this->_M_impl._M_node)
	  {
	    list __carry;
	    list __tmp[64];
	    list * __fill = __tmp;
	    list * __counter;

	    try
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
	    catch(...)
	      {
		for (__counter = __tmp;
		     __counter != __tmp + sizeof(__tmp) / sizeof(__tmp[0]);
		     ++__counter)
		  this->splice(this->end(), *__counter);
		this->splice(this->end(), __carry);
		throw;
	      }
	  }
      }

}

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
			__y._M_next = __x._M_next;
			__y._M_prev = __x._M_prev;
			__y._M_next->_M_prev = __y._M_prev->_M_next = &__y;
			__x._M_next = __x._M_prev = &__x;
		}
	}
	else if (__y._M_next != &__y)
	{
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
	if (__first != __last && this != __last)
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
		__tmp = __tmp->_M_prev;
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

}
}

#endif
