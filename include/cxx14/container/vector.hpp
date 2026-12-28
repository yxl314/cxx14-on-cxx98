// 版权与许可 —— 本文件改造自 GCC 6.4 libstdc++ <bits/stl_vector.h>（third_party 只读参考），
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

#ifndef CXX14_CONTAINER_VECTOR_HPP
#define CXX14_CONTAINER_VECTOR_HPP 1


#include <cxx14/detail/platform/compiler/noexcept_spec.hpp>

#include <cstddef>
#include <new>
#include <stdexcept>
#include <limits>
#include <climits>

#include <cxx14/detail/container/throw_helpers.hpp>
#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/variadic/variadic.hpp>
#include <cxx14/detail/container/allocator.hpp>
#include <cxx14/detail/container/memory.hpp>
#include <cxx14/detail/container/iterator.hpp>
#include <cxx14/detail/container/algorithm.hpp>
#include <cxx14/detail/container/pair.hpp>
#include <cxx14/detail/container/functional.hpp>
#include <cxx14/detail/container/functional_hash.hpp>
CXX14_DIAGNOSTIC_PUSH_MSVC()
CXX14_DIAGNOSTIC_IGNORE_MSVC(4702)
CXX14_DIAGNOSTIC_IGNORE_MSVC(4244)
CXX14_DIAGNOSTIC_IGNORE_MSVC(4121)
CXX14_DIAGNOSTIC_IGNORE_MSVC(4290)

namespace cxx14
{

namespace detail
{
namespace container
{

template <typename _ForwardIterator, typename _Alloc>
inline void
__vector_destroy(_ForwardIterator __first, _ForwardIterator __last, _Alloc &)
{
	cxx14::destroy(__first, __last);
}

template <typename _InputIterator, typename _ForwardIterator, typename _Alloc>
_ForwardIterator
__vector_uninitialized_move_a(_InputIterator __first, _InputIterator __last,
					   _ForwardIterator __result, _Alloc &__alloc)
{
	_ForwardIterator __cur = __result;
	try
	{
		for (; __first != __last; ++__first, ++__cur)
			detail::container::allocator_traits<_Alloc>::construct(
				__alloc, cxx14::addressof(*__cur),
				cxx14::move_if_noexcept(*__first));
		return __cur;
	}
	catch (...)
	{
		cxx14::destroy(__result, __cur);
		throw;
	}
}

template <typename _InputIterator, typename _ForwardIterator, typename _Alloc>
_ForwardIterator
__uninitialized_move_if_noexcept_a(_InputIterator __first,
								   _InputIterator __last,
								   _ForwardIterator __result,
								   _Alloc &__alloc)
{
	return detail::container::__vector_uninitialized_move_a(__first, __last, __result,
													 __alloc);
}

template <typename _Tp, bool = cxx14::is_integral<_Tp>::value>
struct __is_integer
{
	typedef cxx14::false_type type;
};

template <typename _Tp>
struct __is_integer<_Tp, true>
{
	typedef cxx14::true_type type;
};

template <typename _Tp>
inline void
__swap_val(_Tp &__a, _Tp &__b)
{
	_Tp __tmp = __a;
	__a = __b;
	__b = __tmp;
}

template <typename _Tp>
struct __vector_has_tag_assign
{
	struct __tag_assign_yes { char _M_pad[2]; };
	struct __tag_assign_no { char _M_pad; };

#if !CXX14_COMPILER_HAS_DEPENDENT_SFINAE_IN_PARAMETER
	template <typename _Up>
	static auto test(int)
	  -> decltype(*(_Up *)0 = *(const cxx14::tag<_Up> *)0, __tag_assign_yes());

	template <typename _Up>
	static __tag_assign_no test(...);
#else
	template <typename _Up>
	static __tag_assign_yes
	test(char (*)[sizeof(*(_Up *)0 = *(const cxx14::tag<_Up> *)0)]);

	template <typename _Up>
	static __tag_assign_no test(...);
#endif

	enum { value = sizeof(test<_Tp>(0)) == sizeof(__tag_assign_yes) };
};

template <typename _Alloc, typename _Tp>
inline void
__vector_construct_tag_impl(_Alloc &__a, _Tp *__p,
			    const cxx14::tag<_Tp> &__x, cxx14::true_type)
{
	allocator_traits<_Alloc>::construct(__a, __p, __x);
}

template <typename _Alloc, typename _Tp>
inline void
__vector_construct_tag_impl(_Alloc &__a, _Tp *__p,
			    const cxx14::tag<_Tp> &__x, cxx14::false_type)
{
	allocator_traits<_Alloc>::construct(__a, __p, __x.get());
}

template <typename _Alloc, typename _Tp>
inline void
__vector_construct_tag(_Alloc &__a, _Tp *__p, const cxx14::tag<_Tp> &__x)
{
	__vector_construct_tag_impl(
		__a, __p, __x,
		cxx14::integral_constant<bool,
			cxx14::move_detail::has_tag_ctor<_Tp>::value != 0>());
}

template <typename _Alloc, typename _Tp>
inline void
__vector_construct_arg(_Alloc &__a, _Tp *__p, const _Tp &__x)
{
	allocator_traits<_Alloc>::construct(__a, __p, __x);
}

template <typename _Alloc, typename _Tp, typename _Up>
inline void
__vector_construct_arg(_Alloc &__a, _Up *__p, const cxx14::tag<_Tp> &__x)
{
	__vector_construct_tag(__a, __p, __x);
}

template <typename _Tp>
inline void
__vector_assign_tag_impl2(_Tp &__dst, const cxx14::tag<_Tp> &__src,
			  cxx14::true_type)
{
	__dst = _Tp(__src);
}

template <typename _Tp>
inline void
__vector_assign_tag_impl2(_Tp &__dst, const cxx14::tag<_Tp> &__src,
			  cxx14::false_type)
{
	__dst = __src.get();
}

template <typename _Tp>
inline void
__vector_assign_tag_impl(_Tp &__dst, const cxx14::tag<_Tp> &__src,
			 cxx14::true_type)
{
	__dst = __src;
}

template <typename _Tp>
inline void
__vector_assign_tag_impl(_Tp &__dst, const cxx14::tag<_Tp> &__src,
			 cxx14::false_type)
{
	__vector_assign_tag_impl2(
		__dst, __src,
		cxx14::integral_constant<bool,
			cxx14::move_detail::has_tag_ctor<_Tp>::value != 0>());
}

template <typename _Tp>
inline void
__vector_assign_arg(_Tp &__dst, const _Tp &__src)
{
	__dst = __src;
}

template <typename _Tp>
inline void
__vector_assign_arg(_Tp &__dst, const cxx14::tag<_Tp> &__src)
{
	__vector_assign_tag_impl(
		__dst, __src,
		cxx14::integral_constant<bool,
			__vector_has_tag_assign<_Tp>::value != 0>());
}

template <typename _Tp, typename _Arg>
struct __vector_insert_arg_needs_temp : cxx14::false_type
{
};

template <typename _Tp>
struct __vector_insert_arg_needs_temp<_Tp, cxx14::tag<_Tp> > : cxx14::true_type
{
};

template <typename _Iterator, typename _Container>
class __normal_iterator
{
  protected:
	_Iterator _M_current;

	typedef cxx14::iterator_traits<_Iterator> _Traits;

  public:
	typedef _Iterator iterator_type;
	typedef typename _Traits::iterator_category iterator_category;
	typedef typename _Traits::value_type value_type;
	typedef typename _Traits::difference_type difference_type;
	typedef typename _Traits::reference reference;
	typedef typename _Traits::pointer pointer;

	CXX14_DETAIL_CONSTEXPR __normal_iterator() : _M_current(_Iterator()) {}

	CXX14_DETAIL_CONSTEXPR explicit __normal_iterator(const _Iterator &__i)
		: _M_current(__i)
	{
	}

	template <typename _Iter>
	__normal_iterator(const __normal_iterator<_Iter, _Container> &__i)
		: _M_current(__i.base())
	{
	}

	reference operator*() const { return *_M_current; }

	pointer operator->() const { return _M_current; }

	__normal_iterator &operator++()
	{
		++_M_current;
		return *this;
	}

	__normal_iterator operator++(int) { return __normal_iterator(_M_current++); }

	__normal_iterator &operator--()
	{
		--_M_current;
		return *this;
	}

	__normal_iterator operator--(int) { return __normal_iterator(_M_current--); }

	reference operator[](difference_type __n) const { return _M_current[__n]; }

	__normal_iterator &operator+=(difference_type __n)
	{
		_M_current += __n;
		return *this;
	}

	__normal_iterator operator+(difference_type __n) const
	{
		return __normal_iterator(_M_current + __n);
	}

	__normal_iterator &operator-=(difference_type __n)
	{
		_M_current -= __n;
		return *this;
	}

	__normal_iterator operator-(difference_type __n) const
	{
		return __normal_iterator(_M_current - __n);
	}

	const _Iterator &base() const { return _M_current; }

	__normal_iterator<_Iterator, _Container>
	_M_const_cast() const
	{
		return *this;
	}
};

template <typename _IteratorL, typename _IteratorR, typename _Container>
inline bool
operator==(const __normal_iterator<_IteratorL, _Container> &__lhs,
		   const __normal_iterator<_IteratorR, _Container> &__rhs)
{
	return __lhs.base() == __rhs.base();
}

template <typename _IteratorL, typename _IteratorR, typename _Container>
inline bool
operator!=(const __normal_iterator<_IteratorL, _Container> &__lhs,
		   const __normal_iterator<_IteratorR, _Container> &__rhs)
{
	return !(__lhs == __rhs);
}

template <typename _IteratorL, typename _IteratorR, typename _Container>
inline bool
operator<(const __normal_iterator<_IteratorL, _Container> &__lhs,
		  const __normal_iterator<_IteratorR, _Container> &__rhs)
{
	return __lhs.base() < __rhs.base();
}

template <typename _IteratorL, typename _IteratorR, typename _Container>
inline bool
operator>(const __normal_iterator<_IteratorL, _Container> &__lhs,
		  const __normal_iterator<_IteratorR, _Container> &__rhs)
{
	return __rhs < __lhs;
}

template <typename _IteratorL, typename _IteratorR, typename _Container>
inline bool
operator<=(const __normal_iterator<_IteratorL, _Container> &__lhs,
		   const __normal_iterator<_IteratorR, _Container> &__rhs)
{
	return !(__rhs < __lhs);
}

template <typename _IteratorL, typename _IteratorR, typename _Container>
inline bool
operator>=(const __normal_iterator<_IteratorL, _Container> &__lhs,
		   const __normal_iterator<_IteratorR, _Container> &__rhs)
{
	return !(__lhs < __rhs);
}

template <typename _IteratorL, typename _IteratorR, typename _Container>
inline typename __normal_iterator<_IteratorL, _Container>::difference_type
operator-(const __normal_iterator<_IteratorL, _Container> &__lhs,
		  const __normal_iterator<_IteratorR, _Container> &__rhs)
{
	return __lhs.base() - __rhs.base();
}

template <typename _Iterator, typename _Container>
inline __normal_iterator<_Iterator, _Container>
operator+(typename __normal_iterator<_Iterator, _Container>::difference_type __n,
		  const __normal_iterator<_Iterator, _Container> &__i)
{
	return __normal_iterator<_Iterator, _Container>(__i.base() + __n);
}

template <typename _Tp, typename _Container>
class __normal_iterator<const _Tp *, _Container>
{
  protected:
	const _Tp *_M_current;

	typedef cxx14::iterator_traits<const _Tp *> _Traits;

  public:
	typedef const _Tp *iterator_type;
	typedef typename _Traits::iterator_category iterator_category;
	typedef typename _Traits::value_type value_type;
	typedef typename _Traits::difference_type difference_type;
	typedef typename _Traits::reference reference;
	typedef typename _Traits::pointer pointer;

	CXX14_DETAIL_CONSTEXPR __normal_iterator() : _M_current(0) {}

	CXX14_DETAIL_CONSTEXPR explicit __normal_iterator(const _Tp *__i)
		: _M_current(__i)
	{
	}

	__normal_iterator(const __normal_iterator<_Tp *, _Container> &__i)
		: _M_current(__i.base())
	{
	}

	reference operator*() const { return *_M_current; }
	pointer operator->() const { return _M_current; }

	__normal_iterator &operator++()
	{
		++_M_current;
		return *this;
	}
	__normal_iterator operator++(int)
	{
		return __normal_iterator(_M_current++);
	}
	__normal_iterator &operator--()
	{
		--_M_current;
		return *this;
	}
	__normal_iterator operator--(int)
	{
		return __normal_iterator(_M_current--);
	}
	reference operator[](difference_type __n) const { return _M_current[__n]; }
	__normal_iterator &operator+=(difference_type __n)
	{
		_M_current += __n;
		return *this;
	}
	__normal_iterator operator+(difference_type __n) const
	{
		return __normal_iterator(_M_current + __n);
	}
	__normal_iterator &operator-=(difference_type __n)
	{
		_M_current -= __n;
		return *this;
	}
	__normal_iterator operator-(difference_type __n) const
	{
		return __normal_iterator(_M_current - __n);
	}
	const _Tp *base() const { return _M_current; }

	__normal_iterator<_Tp *, _Container> _M_const_cast() const
	{
		return __normal_iterator<_Tp *, _Container>(
			const_cast<_Tp *>(_M_current));
	}
};

template <typename _Vector>
inline bool
__vector_shrink_to_fit(_Vector &__v)
{
	if (__v.capacity() == __v.size())
		return false;
	try
	{
		_Vector __tmp(__v.get_allocator());
		__tmp.reserve(__v.size());
		for (::std::size_t __i = 0; __i < __v.size(); ++__i)
			__tmp.push_back(cxx14::move_if_noexcept(__v[__i]));
		__tmp.swap(__v);
		return true;
	}
	catch (...)
	{
		return false;
	}
}

}
}

  template<typename _Tp, typename _Alloc>
    struct _Vector_base
    {
      typedef typename detail::container::__alloc_rebind<_Alloc, _Tp>::type _Tp_alloc_type;
      typedef typename detail::container::allocator_traits<_Tp_alloc_type>::pointer
       	pointer;

      struct _Vector_impl
      : public _Tp_alloc_type
      {
	pointer _M_start;
	pointer _M_finish;
	pointer _M_end_of_storage;

	_Vector_impl()
	: _Tp_alloc_type(), _M_start(), _M_finish(), _M_end_of_storage()
	{ }

	_Vector_impl(_Tp_alloc_type const& __a) CXX14_DETAIL_NOEXCEPT
	: _Tp_alloc_type(__a), _M_start(), _M_finish(), _M_end_of_storage()
	{ }

	void _M_swap_data(_Vector_impl& __x) CXX14_DETAIL_NOEXCEPT
	{
	  detail::container::__swap_val(_M_start, __x._M_start);
	  detail::container::__swap_val(_M_finish, __x._M_finish);
	  detail::container::__swap_val(_M_end_of_storage, __x._M_end_of_storage);
	}
      };

    public:
      typedef _Alloc allocator_type;

      _Tp_alloc_type&
      _M_get_Tp_allocator() CXX14_DETAIL_NOEXCEPT
      { return *static_cast<_Tp_alloc_type*>(&this->_M_impl); }

      const _Tp_alloc_type&
      _M_get_Tp_allocator() const CXX14_DETAIL_NOEXCEPT
      { return *static_cast<const _Tp_alloc_type*>(&this->_M_impl); }

      allocator_type
      get_allocator() const CXX14_DETAIL_NOEXCEPT
      { return allocator_type(_M_get_Tp_allocator()); }

      _Vector_base()
      : _M_impl() { }

      _Vector_base(const allocator_type& __a) CXX14_DETAIL_NOEXCEPT
      : _M_impl(__a) { }

      _Vector_base(::std::size_t __n)
      : _M_impl()
      { _M_create_storage(__n); }

      _Vector_base(::std::size_t __n, const allocator_type& __a)
      : _M_impl(__a)
      { _M_create_storage(__n); }

      ~_Vector_base() CXX14_DETAIL_NOEXCEPT
      { _M_deallocate(this->_M_impl._M_start, this->_M_impl._M_end_of_storage
		      - this->_M_impl._M_start); }

    public:
      _Vector_impl _M_impl;

      pointer
      _M_allocate(::std::size_t __n)
      {
	typedef detail::container::allocator_traits<_Tp_alloc_type> _Tr;
	return __n != 0 ? _Tr::allocate(_M_impl, __n) : pointer();
      }

      void
      _M_deallocate(pointer __p, ::std::size_t __n)
      {
	typedef detail::container::allocator_traits<_Tp_alloc_type> _Tr;
	if (__p)
	  _Tr::deallocate(_M_impl, __p, __n);
      }

    private:
      void
      _M_create_storage(::std::size_t __n)
      {
	this->_M_impl._M_start = this->_M_allocate(__n);
	this->_M_impl._M_finish = this->_M_impl._M_start;
	this->_M_impl._M_end_of_storage = this->_M_impl._M_start + __n;
      }
    };

  template<typename _Tp, typename _Alloc = detail::container::allocator<_Tp> >
    class vector : protected _Vector_base<_Tp, _Alloc>
    {
      typedef typename _Alloc::value_type                _Alloc_value_type;

      typedef _Vector_base<_Tp, _Alloc>			 _Base;
      typedef typename _Base::_Tp_alloc_type		 _Tp_alloc_type;
      typedef detail::container::allocator_traits<_Tp_alloc_type>  _Alloc_traits;

    public:
      typedef _Tp					 value_type;
      typedef typename _Base::pointer                    pointer;
      typedef typename _Alloc_traits::const_pointer      const_pointer;
      typedef value_type& reference;
      typedef const value_type& const_reference;
      typedef detail::container::__normal_iterator<pointer, vector> iterator;
      typedef detail::container::__normal_iterator<const_pointer, vector>
      const_iterator;
      typedef cxx14::reverse_iterator<const_iterator>  const_reverse_iterator;
      typedef cxx14::reverse_iterator<iterator>		 reverse_iterator;
      typedef ::std::size_t					 size_type;
      typedef ::std::ptrdiff_t					 difference_type;
      typedef _Alloc                        		 allocator_type;

    protected:
      using _Base::_M_allocate;
      using _Base::_M_deallocate;
      using _Base::_M_impl;
      using _Base::_M_get_Tp_allocator;

    public:

      vector()
      : _Base() { }

      explicit
      vector(const allocator_type& __a) CXX14_DETAIL_NOEXCEPT
      : _Base(__a) { }

      explicit
      vector(size_type __n)
      : _Base(__n)
      { _M_default_initialize(__n); }

      explicit
      vector(size_type __n, const allocator_type& __a)
      : _Base(__n, __a)
      { _M_default_initialize(__n); }

      vector(const vector& __x, const allocator_type& __a)
      : _Base(__x.size(), __a)
      {
	this->_M_impl._M_finish =
	  detail::container::__uninitialized_copy_a(__x.begin(), __x.end(),
						   this->_M_impl._M_start,
						   _M_get_Tp_allocator());
      }

      vector(const cxx14::tag<vector>& __x) CXX14_DETAIL_NOEXCEPT
      : _Base(__x.get()._M_get_Tp_allocator())
      {
	this->_M_impl._M_swap_data(__x.get()._M_impl);
      }

      vector(const cxx14::tag<vector>& __x, const allocator_type& __a)
      : _Base(__a)
      {
	if (this->_M_get_Tp_allocator()
	    == __x.get()._M_get_Tp_allocator())
	  this->_M_impl._M_swap_data(__x.get()._M_impl);
	else
	  {
	    const size_type __n = __x.get().size();
	    pointer __tmp = this->_M_allocate(__n);
	    pointer __tmp_finish;
	    try
	      {
		__tmp_finish
		  = detail::container::__uninitialized_move_if_noexcept_a(
		      __x.get().begin(), __x.get().end(), __tmp,
		      this->_M_get_Tp_allocator());
	      }
	    catch (...)
	      {
		this->_M_deallocate(__tmp, __n);
		throw;
	      }
	    this->_M_impl._M_start = __tmp;
	    this->_M_impl._M_finish = __tmp_finish;
	    this->_M_impl._M_end_of_storage = __tmp + __n;
	    __x.get().clear();
	  }
      }

      vector&
      operator=(const cxx14::tag<vector>& __x)
      {
	if (this != &__x.get())
	  {
	    if (this->_M_get_Tp_allocator()
		== __x.get()._M_get_Tp_allocator())
	      {
		_M_erase_at_end(this->_M_impl._M_start);
		_M_deallocate(this->_M_impl._M_start,
			      this->_M_impl._M_end_of_storage
			      - this->_M_impl._M_start);
		this->_M_impl._M_start = 0;
		this->_M_impl._M_finish = 0;
		this->_M_impl._M_end_of_storage = 0;
		this->_M_impl._M_swap_data(__x.get()._M_impl);
	      }
	    else
	      {
		_M_erase_at_end(this->_M_impl._M_start);
		this->reserve(__x.get().size());
		for (iterator __i = __x.get().begin();
		     __i != __x.get().end(); ++__i)
		  this->push_back(cxx14::move_if_noexcept(*__i));
		__x.get().clear();
	      }
	  }
	return *this;
      }

    protected:
      struct _Emplace_ctor0
      {
	vector *_M_v;
	explicit _Emplace_ctor0(vector *__v) : _M_v(__v) { }
	void operator()(pointer __p) const
	{ _Alloc_traits::construct(_M_v->_M_impl, __p); }
      };
      template <typename _A1>
      struct _Emplace_ctor1
      {
	vector *_M_v;
	_A1 _M_a1;
	_Emplace_ctor1(vector *__v, _A1 __a1) : _M_v(__v), _M_a1(__a1) { }
	void operator()(pointer __p) const
	{ _Alloc_traits::construct(_M_v->_M_impl, __p, _M_a1); }
      };
      template <typename _A1, typename _A2>
      struct _Emplace_ctor2
      {
	vector *_M_v;
	_A1 _M_a1;
	_A2 _M_a2;
	_Emplace_ctor2(vector *__v, _A1 __a1, _A2 __a2)
	: _M_v(__v), _M_a1(__a1), _M_a2(__a2) { }
	void operator()(pointer __p) const
	{ _Alloc_traits::construct(_M_v->_M_impl, __p, _M_a1, _M_a2); }
      };
      template <typename _A1, typename _A2, typename _A3>
      struct _Emplace_ctor3
      {
	vector *_M_v;
	_A1 _M_a1;
	_A2 _M_a2;
	_A3 _M_a3;
	_Emplace_ctor3(vector *__v, _A1 __a1, _A2 __a2,
		       _A3 __a3)
	: _M_v(__v), _M_a1(__a1), _M_a2(__a2), _M_a3(__a3) { }
	void operator()(pointer __p) const
	{ _Alloc_traits::construct(_M_v->_M_impl, __p, _M_a1, _M_a2, _M_a3); }
      };
      template <typename _A1, typename _A2, typename _A3, typename _A4>
      struct _Emplace_ctor4
      {
	vector *_M_v;
	_A1 _M_a1;
	_A2 _M_a2;
	_A3 _M_a3;
	_A4 _M_a4;
	_Emplace_ctor4(vector *__v, _A1 __a1, _A2 __a2,
		       _A3 __a3, _A4 __a4)
	: _M_v(__v), _M_a1(__a1), _M_a2(__a2), _M_a3(__a3), _M_a4(__a4) { }
	void operator()(pointer __p) const
	{
	  _Alloc_traits::construct(_M_v->_M_impl, __p, _M_a1, _M_a2, _M_a3,
				   _M_a4);
	}
      };
      template <typename _A1, typename _A2, typename _A3, typename _A4,
		typename _A5>
      struct _Emplace_ctor5
      {
	vector *_M_v;
	_A1 _M_a1;
	_A2 _M_a2;
	_A3 _M_a3;
	_A4 _M_a4;
	_A5 _M_a5;
	_Emplace_ctor5(vector *__v, _A1 __a1, _A2 __a2,
		       _A3 __a3, _A4 __a4, _A5 __a5)
	: _M_v(__v), _M_a1(__a1), _M_a2(__a2), _M_a3(__a3), _M_a4(__a4),
	  _M_a5(__a5) { }
	void operator()(pointer __p) const
	{
	  _Alloc_traits::construct(_M_v->_M_impl, __p, _M_a1, _M_a2, _M_a3,
				   _M_a4, _M_a5);
	}
      };
      template <typename _A1, typename _A2, typename _A3, typename _A4,
		typename _A5, typename _A6>
      struct _Emplace_ctor6
      {
	vector *_M_v;
	_A1 _M_a1;
	_A2 _M_a2;
	_A3 _M_a3;
	_A4 _M_a4;
	_A5 _M_a5;
	_A6 _M_a6;
	_Emplace_ctor6(vector *__v, _A1 __a1, _A2 __a2,
		       _A3 __a3, _A4 __a4, _A5 __a5,
		       _A6 __a6)
	: _M_v(__v), _M_a1(__a1), _M_a2(__a2), _M_a3(__a3), _M_a4(__a4),
	  _M_a5(__a5), _M_a6(__a6) { }
	void operator()(pointer __p) const
	{
	  _Alloc_traits::construct(_M_v->_M_impl, __p, _M_a1, _M_a2, _M_a3,
				   _M_a4, _M_a5, _M_a6);
	}
      };
      template <typename _A1, typename _A2, typename _A3, typename _A4,
		typename _A5, typename _A6, typename _A7>
      struct _Emplace_ctor7
      {
	vector *_M_v;
	_A1 _M_a1;
	_A2 _M_a2;
	_A3 _M_a3;
	_A4 _M_a4;
	_A5 _M_a5;
	_A6 _M_a6;
	_A7 _M_a7;
	_Emplace_ctor7(vector *__v, _A1 __a1, _A2 __a2,
		       _A3 __a3, _A4 __a4, _A5 __a5,
		       _A6 __a6, _A7 __a7)
	: _M_v(__v), _M_a1(__a1), _M_a2(__a2), _M_a3(__a3), _M_a4(__a4),
	  _M_a5(__a5), _M_a6(__a6), _M_a7(__a7) { }
	void operator()(pointer __p) const
	{
	  _Alloc_traits::construct(_M_v->_M_impl, __p, _M_a1, _M_a2, _M_a3,
				   _M_a4, _M_a5, _M_a6, _M_a7);
	}
      };
      template <typename _A1, typename _A2, typename _A3, typename _A4,
		typename _A5, typename _A6, typename _A7, typename _A8>
      struct _Emplace_ctor8
      {
	vector *_M_v;
	_A1 _M_a1;
	_A2 _M_a2;
	_A3 _M_a3;
	_A4 _M_a4;
	_A5 _M_a5;
	_A6 _M_a6;
	_A7 _M_a7;
	_A8 _M_a8;
	_Emplace_ctor8(vector *__v, _A1 __a1, _A2 __a2,
		       _A3 __a3, _A4 __a4, _A5 __a5,
		       _A6 __a6, _A7 __a7, _A8 __a8)
	: _M_v(__v), _M_a1(__a1), _M_a2(__a2), _M_a3(__a3), _M_a4(__a4),
	  _M_a5(__a5), _M_a6(__a6), _M_a7(__a7), _M_a8(__a8) { }
	void operator()(pointer __p) const
	{
	  _Alloc_traits::construct(_M_v->_M_impl, __p, _M_a1, _M_a2, _M_a3,
				   _M_a4, _M_a5, _M_a6, _M_a7, _M_a8);
	}
      };
      struct _Emplace_ctor_tag
      {
	vector *_M_v;
	const cxx14::tag<value_type> &_M_x;
	_Emplace_ctor_tag(vector *__v, const cxx14::tag<value_type> &__x)
	: _M_v(__v), _M_x(__x) { }
	void operator()(pointer __p) const
	{
	  detail::container::__vector_construct_tag<_Tp_alloc_type>(
	      _M_v->_M_impl, __p, _M_x);
	}
      };

    public:
      void
      push_back(const cxx14::tag<value_type>& __x)
      {
	if (this->_M_impl._M_finish != this->_M_impl._M_end_of_storage)
	  {
	    detail::container::__vector_construct_tag<_Tp_alloc_type>(
		this->_M_impl, this->_M_impl._M_finish, __x);
	    ++this->_M_impl._M_finish;
	  }
	else
	  _M_emplace_back_aux_ctor(_Emplace_ctor_tag(this, __x));
      }

      void
      emplace_back()
      {
	if (this->_M_impl._M_finish != this->_M_impl._M_end_of_storage)
	  {
	    _Alloc_traits::construct(this->_M_impl, this->_M_impl._M_finish);
	    ++this->_M_impl._M_finish;
	  }
	else
	  _M_emplace_back_aux_ctor(_Emplace_ctor0(this));
      }

      template <typename _A1>
      void emplace_back(const _A1& __a1)
      {
	if (this->_M_impl._M_finish != this->_M_impl._M_end_of_storage)
	  {
	    _Alloc_traits::construct(this->_M_impl, this->_M_impl._M_finish,
				     __a1);
	    ++this->_M_impl._M_finish;
	  }
	else
	  _M_emplace_back_aux_ctor(_Emplace_ctor1<const _A1&>(this, __a1));
      }
      template <typename _A1, typename _A2>
      void emplace_back(const _A1& __a1, const _A2& __a2)
      {
	if (this->_M_impl._M_finish != this->_M_impl._M_end_of_storage)
	  {
	    _Alloc_traits::construct(this->_M_impl, this->_M_impl._M_finish,
				     __a1, __a2);
	    ++this->_M_impl._M_finish;
	  }
	else
	  _M_emplace_back_aux_ctor(_Emplace_ctor2<const _A1&, const _A2&>(this, __a1, __a2));
      }
      template <typename _A1, typename _A2, typename _A3>
      void emplace_back(const _A1& __a1, const _A2& __a2, const _A3& __a3)
      {
	if (this->_M_impl._M_finish != this->_M_impl._M_end_of_storage)
	  {
	    _Alloc_traits::construct(this->_M_impl, this->_M_impl._M_finish,
				     __a1, __a2, __a3);
	    ++this->_M_impl._M_finish;
	  }
	else
	  _M_emplace_back_aux_ctor(
	      _Emplace_ctor3<const _A1&, const _A2&, const _A3&>(this, __a1, __a2, __a3));
      }
      template <typename _A1, typename _A2, typename _A3, typename _A4>
      void emplace_back(const _A1& __a1, const _A2& __a2, const _A3& __a3,
			const _A4& __a4)
      {
	if (this->_M_impl._M_finish != this->_M_impl._M_end_of_storage)
	  {
	    _Alloc_traits::construct(this->_M_impl, this->_M_impl._M_finish,
				     __a1, __a2, __a3, __a4);
	    ++this->_M_impl._M_finish;
	  }
	else
	  _M_emplace_back_aux_ctor(
	      _Emplace_ctor4<const _A1&, const _A2&, const _A3&, const _A4&>(this, __a1, __a2, __a3, __a4));
      }
      template <typename _A1, typename _A2, typename _A3, typename _A4,
		typename _A5>
      void emplace_back(const _A1& __a1, const _A2& __a2, const _A3& __a3,
			const _A4& __a4, const _A5& __a5)
      {
	if (this->_M_impl._M_finish != this->_M_impl._M_end_of_storage)
	  {
	    _Alloc_traits::construct(this->_M_impl, this->_M_impl._M_finish,
				     __a1, __a2, __a3, __a4, __a5);
	    ++this->_M_impl._M_finish;
	  }
	else
	  _M_emplace_back_aux_ctor(
	      _Emplace_ctor5<const _A1&, const _A2&, const _A3&, const _A4&, const _A5&>(this, __a1, __a2, __a3,
						      __a4, __a5));
      }
      template <typename _A1, typename _A2, typename _A3, typename _A4,
		typename _A5, typename _A6>
      void emplace_back(const _A1& __a1, const _A2& __a2, const _A3& __a3,
			const _A4& __a4, const _A5& __a5, const _A6& __a6)
      {
	if (this->_M_impl._M_finish != this->_M_impl._M_end_of_storage)
	  {
	    _Alloc_traits::construct(this->_M_impl, this->_M_impl._M_finish,
				     __a1, __a2, __a3, __a4, __a5, __a6);
	    ++this->_M_impl._M_finish;
	  }
	else
	  _M_emplace_back_aux_ctor(
	      _Emplace_ctor6<const _A1&, const _A2&, const _A3&, const _A4&, const _A5&, const _A6&>(
		  this, __a1, __a2, __a3, __a4, __a5, __a6));
      }
      template <typename _A1, typename _A2, typename _A3, typename _A4,
		typename _A5, typename _A6, typename _A7>
      void emplace_back(const _A1& __a1, const _A2& __a2, const _A3& __a3,
			const _A4& __a4, const _A5& __a5, const _A6& __a6,
			const _A7& __a7)
      {
	if (this->_M_impl._M_finish != this->_M_impl._M_end_of_storage)
	  {
	    _Alloc_traits::construct(this->_M_impl, this->_M_impl._M_finish,
				     __a1, __a2, __a3, __a4, __a5, __a6, __a7);
	    ++this->_M_impl._M_finish;
	  }
	else
	  _M_emplace_back_aux_ctor(
	      _Emplace_ctor7<const _A1&, const _A2&, const _A3&, const _A4&, const _A5&, const _A6&, const _A7&>(
		  this, __a1, __a2, __a3, __a4, __a5, __a6, __a7));
      }
      template <typename _A1, typename _A2, typename _A3, typename _A4,
		typename _A5, typename _A6, typename _A7, typename _A8>
      void emplace_back(const _A1& __a1, const _A2& __a2, const _A3& __a3,
			const _A4& __a4, const _A5& __a5, const _A6& __a6,
			const _A7& __a7, const _A8& __a8)
      {
	if (this->_M_impl._M_finish != this->_M_impl._M_end_of_storage)
	  {
	    _Alloc_traits::construct(this->_M_impl, this->_M_impl._M_finish,
				     __a1, __a2, __a3, __a4, __a5, __a6, __a7,
				     __a8);
	    ++this->_M_impl._M_finish;
	  }
	else
	  _M_emplace_back_aux_ctor(
	      _Emplace_ctor8<const _A1&, const _A2&, const _A3&, const _A4&, const _A5&, const _A6&, const _A7&, const _A8&>(
		  this, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8));
      }


      template <typename _A1>
      void emplace_back(_A1& __a1)
      {
	if (this->_M_impl._M_finish != this->_M_impl._M_end_of_storage)
	  {
	    _Alloc_traits::construct(this->_M_impl, this->_M_impl._M_finish,
				     __a1);
	    ++this->_M_impl._M_finish;
	  }
	else
	  _M_emplace_back_aux_ctor(_Emplace_ctor1<_A1&>(this, __a1));
      }

      template <typename _A1, typename _A2>
      void emplace_back(_A1& __a1, _A2& __a2)
      {
	if (this->_M_impl._M_finish != this->_M_impl._M_end_of_storage)
	  {
	    _Alloc_traits::construct(this->_M_impl, this->_M_impl._M_finish,
				     __a1, __a2);
	    ++this->_M_impl._M_finish;
	  }
	else
	  _M_emplace_back_aux_ctor(_Emplace_ctor2<_A1&, _A2&>(this, __a1, __a2));
      }

      template <typename _A1, typename _A2, typename _A3>
      void emplace_back(_A1& __a1, _A2& __a2, _A3& __a3)
      {
	if (this->_M_impl._M_finish != this->_M_impl._M_end_of_storage)
	  {
	    _Alloc_traits::construct(this->_M_impl, this->_M_impl._M_finish,
				     __a1, __a2, __a3);
	    ++this->_M_impl._M_finish;
	  }
	else
	  _M_emplace_back_aux_ctor(_Emplace_ctor3<_A1&, _A2&, _A3&>(this, __a1, __a2, __a3));
      }

      template <typename _A1, typename _A2, typename _A3, typename _A4>
      void emplace_back(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4)
      {
	if (this->_M_impl._M_finish != this->_M_impl._M_end_of_storage)
	  {
	    _Alloc_traits::construct(this->_M_impl, this->_M_impl._M_finish,
				     __a1, __a2, __a3, __a4);
	    ++this->_M_impl._M_finish;
	  }
	else
	  _M_emplace_back_aux_ctor(_Emplace_ctor4<_A1&, _A2&, _A3&, _A4&>(this, __a1, __a2, __a3, __a4));
      }

      template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
      void emplace_back(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5)
      {
	if (this->_M_impl._M_finish != this->_M_impl._M_end_of_storage)
	  {
	    _Alloc_traits::construct(this->_M_impl, this->_M_impl._M_finish,
				     __a1, __a2, __a3, __a4, __a5);
	    ++this->_M_impl._M_finish;
	  }
	else
	  _M_emplace_back_aux_ctor(_Emplace_ctor5<_A1&, _A2&, _A3&, _A4&, _A5&>(this, __a1, __a2, __a3, __a4, __a5));
      }

      template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
      void emplace_back(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6)
      {
	if (this->_M_impl._M_finish != this->_M_impl._M_end_of_storage)
	  {
	    _Alloc_traits::construct(this->_M_impl, this->_M_impl._M_finish,
				     __a1, __a2, __a3, __a4, __a5, __a6);
	    ++this->_M_impl._M_finish;
	  }
	else
	  _M_emplace_back_aux_ctor(_Emplace_ctor6<_A1&, _A2&, _A3&, _A4&, _A5&, _A6&>(this, __a1, __a2, __a3, __a4, __a5, __a6));
      }

      template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
      void emplace_back(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7)
      {
	if (this->_M_impl._M_finish != this->_M_impl._M_end_of_storage)
	  {
	    _Alloc_traits::construct(this->_M_impl, this->_M_impl._M_finish,
				     __a1, __a2, __a3, __a4, __a5, __a6, __a7);
	    ++this->_M_impl._M_finish;
	  }
	else
	  _M_emplace_back_aux_ctor(_Emplace_ctor7<_A1&, _A2&, _A3&, _A4&, _A5&, _A6&, _A7&>(this, __a1, __a2, __a3, __a4, __a5, __a6, __a7));
      }

      template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
      void emplace_back(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8)
      {
	if (this->_M_impl._M_finish != this->_M_impl._M_end_of_storage)
	  {
	    _Alloc_traits::construct(this->_M_impl, this->_M_impl._M_finish,
				     __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
	    ++this->_M_impl._M_finish;
	  }
	else
	  _M_emplace_back_aux_ctor(_Emplace_ctor8<_A1&, _A2&, _A3&, _A4&, _A5&, _A6&, _A7&, _A8&>(this, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8));
      }

      template <typename _A1>
      iterator emplace(const_iterator __position, _A1& __a1)
      {
	const size_type __n = __position - cbegin();
	if (__position == cend())
	  emplace_back(__a1);
	else
	  {
	    _Tp __tmp(__a1);
	    _M_insert_aux_arg(__position._M_const_cast(),
			      cxx14::move_if_noexcept(__tmp));
	  }
	return iterator(this->_M_impl._M_start + __n);
      }

      template <typename _A1, typename _A2>
      iterator emplace(const_iterator __position, _A1& __a1, _A2& __a2)
      {
	const size_type __n = __position - cbegin();
	if (__position == cend())
	  emplace_back(__a1, __a2);
	else
	  {
	    _Tp __tmp(__a1, __a2);
	    _M_insert_aux_arg(__position._M_const_cast(),
			      cxx14::move_if_noexcept(__tmp));
	  }
	return iterator(this->_M_impl._M_start + __n);
      }

      template <typename _A1, typename _A2, typename _A3>
      iterator emplace(const_iterator __position, _A1& __a1, _A2& __a2, _A3& __a3)
      {
	const size_type __n = __position - cbegin();
	if (__position == cend())
	  emplace_back(__a1, __a2, __a3);
	else
	  {
	    _Tp __tmp(__a1, __a2, __a3);
	    _M_insert_aux_arg(__position._M_const_cast(),
			      cxx14::move_if_noexcept(__tmp));
	  }
	return iterator(this->_M_impl._M_start + __n);
      }

      template <typename _A1, typename _A2, typename _A3, typename _A4>
      iterator emplace(const_iterator __position, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4)
      {
	const size_type __n = __position - cbegin();
	if (__position == cend())
	  emplace_back(__a1, __a2, __a3, __a4);
	else
	  {
	    _Tp __tmp(__a1, __a2, __a3, __a4);
	    _M_insert_aux_arg(__position._M_const_cast(),
			      cxx14::move_if_noexcept(__tmp));
	  }
	return iterator(this->_M_impl._M_start + __n);
      }

      template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
      iterator emplace(const_iterator __position, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5)
      {
	const size_type __n = __position - cbegin();
	if (__position == cend())
	  emplace_back(__a1, __a2, __a3, __a4, __a5);
	else
	  {
	    _Tp __tmp(__a1, __a2, __a3, __a4, __a5);
	    _M_insert_aux_arg(__position._M_const_cast(),
			      cxx14::move_if_noexcept(__tmp));
	  }
	return iterator(this->_M_impl._M_start + __n);
      }

      template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
      iterator emplace(const_iterator __position, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6)
      {
	const size_type __n = __position - cbegin();
	if (__position == cend())
	  emplace_back(__a1, __a2, __a3, __a4, __a5, __a6);
	else
	  {
	    _Tp __tmp(__a1, __a2, __a3, __a4, __a5, __a6);
	    _M_insert_aux_arg(__position._M_const_cast(),
			      cxx14::move_if_noexcept(__tmp));
	  }
	return iterator(this->_M_impl._M_start + __n);
      }

      template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
      iterator emplace(const_iterator __position, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7)
      {
	const size_type __n = __position - cbegin();
	if (__position == cend())
	  emplace_back(__a1, __a2, __a3, __a4, __a5, __a6, __a7);
	else
	  {
	    _Tp __tmp(__a1, __a2, __a3, __a4, __a5, __a6, __a7);
	    _M_insert_aux_arg(__position._M_const_cast(),
			      cxx14::move_if_noexcept(__tmp));
	  }
	return iterator(this->_M_impl._M_start + __n);
      }

      template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
      iterator emplace(const_iterator __position, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8)
      {
	const size_type __n = __position - cbegin();
	if (__position == cend())
	  emplace_back(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
	else
	  {
	    _Tp __tmp(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
	    _M_insert_aux_arg(__position._M_const_cast(),
			      cxx14::move_if_noexcept(__tmp));
	  }
	return iterator(this->_M_impl._M_start + __n);
      }

      iterator
      emplace(const_iterator __position)
      {
	const size_type __n = __position - cbegin();
	if (__position == cend())
	  emplace_back();
	else
	  {
	    _Tp __tmp = _Tp();
	    _M_insert_aux_arg(__position._M_const_cast(),
			      cxx14::move_if_noexcept(__tmp));
	  }
	return iterator(this->_M_impl._M_start + __n);
      }
      template <typename _A1>
      iterator emplace(const_iterator __position, const _A1& __a1)
      {
	const size_type __n = __position - cbegin();
	if (__position == cend())
	  emplace_back(__a1);
	else
	  {
	    _Tp __tmp(__a1);
	    _M_insert_aux_arg(__position._M_const_cast(),
			      cxx14::move_if_noexcept(__tmp));
	  }
	return iterator(this->_M_impl._M_start + __n);
      }
      template <typename _A1, typename _A2>
      iterator emplace(const_iterator __position, const _A1& __a1, const _A2& __a2)
      {
	const size_type __n = __position - cbegin();
	if (__position == cend())
	  emplace_back(__a1, __a2);
	else
	  {
	    _Tp __tmp(__a1, __a2);
	    _M_insert_aux_arg(__position._M_const_cast(),
			      cxx14::move_if_noexcept(__tmp));
	  }
	return iterator(this->_M_impl._M_start + __n);
      }
      template <typename _A1, typename _A2, typename _A3>
      iterator emplace(const_iterator __position, const _A1& __a1, const _A2& __a2,
		       const _A3& __a3)
      {
	const size_type __n = __position - cbegin();
	if (__position == cend())
	  emplace_back(__a1, __a2, __a3);
	else
	  {
	    _Tp __tmp(__a1, __a2, __a3);
	    _M_insert_aux_arg(__position._M_const_cast(),
			      cxx14::move_if_noexcept(__tmp));
	  }
	return iterator(this->_M_impl._M_start + __n);
      }
      template <typename _A1, typename _A2, typename _A3, typename _A4>
      iterator emplace(const_iterator __position, const _A1& __a1, const _A2& __a2,
		       const _A3& __a3, const _A4& __a4)
      {
	const size_type __n = __position - cbegin();
	if (__position == cend())
	  emplace_back(__a1, __a2, __a3, __a4);
	else
	  {
	    _Tp __tmp(__a1, __a2, __a3, __a4);
	    _M_insert_aux_arg(__position._M_const_cast(),
			      cxx14::move_if_noexcept(__tmp));
	  }
	return iterator(this->_M_impl._M_start + __n);
      }
      template <typename _A1, typename _A2, typename _A3, typename _A4,
		typename _A5>
      iterator emplace(const_iterator __position, const _A1& __a1, const _A2& __a2,
		       const _A3& __a3, const _A4& __a4, const _A5& __a5)
      {
	const size_type __n = __position - cbegin();
	if (__position == cend())
	  emplace_back(__a1, __a2, __a3, __a4, __a5);
	else
	  {
	    _Tp __tmp(__a1, __a2, __a3, __a4, __a5);
	    _M_insert_aux_arg(__position._M_const_cast(),
			      cxx14::move_if_noexcept(__tmp));
	  }
	return iterator(this->_M_impl._M_start + __n);
      }
      template <typename _A1, typename _A2, typename _A3, typename _A4,
		typename _A5, typename _A6>
      iterator emplace(const_iterator __position, const _A1& __a1, const _A2& __a2,
		       const _A3& __a3, const _A4& __a4, const _A5& __a5,
		       const _A6& __a6)
      {
	const size_type __n = __position - cbegin();
	if (__position == cend())
	  emplace_back(__a1, __a2, __a3, __a4, __a5, __a6);
	else
	  {
	    _Tp __tmp(__a1, __a2, __a3, __a4, __a5, __a6);
	    _M_insert_aux_arg(__position._M_const_cast(),
			      cxx14::move_if_noexcept(__tmp));
	  }
	return iterator(this->_M_impl._M_start + __n);
      }
      template <typename _A1, typename _A2, typename _A3, typename _A4,
		typename _A5, typename _A6, typename _A7>
      iterator emplace(const_iterator __position, const _A1& __a1, const _A2& __a2,
		       const _A3& __a3, const _A4& __a4, const _A5& __a5,
		       const _A6& __a6, const _A7& __a7)
      {
	const size_type __n = __position - cbegin();
	if (__position == cend())
	  emplace_back(__a1, __a2, __a3, __a4, __a5, __a6, __a7);
	else
	  {
	    _Tp __tmp(__a1, __a2, __a3, __a4, __a5, __a6, __a7);
	    _M_insert_aux_arg(__position._M_const_cast(),
			      cxx14::move_if_noexcept(__tmp));
	  }
	return iterator(this->_M_impl._M_start + __n);
      }
      template <typename _A1, typename _A2, typename _A3, typename _A4,
		typename _A5, typename _A6, typename _A7, typename _A8>
      iterator emplace(const_iterator __position, const _A1& __a1, const _A2& __a2,
		       const _A3& __a3, const _A4& __a4, const _A5& __a5,
		       const _A6& __a6, const _A7& __a7, const _A8& __a8)
      {
	const size_type __n = __position - cbegin();
	if (__position == cend())
	  emplace_back(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
	else
	  {
	    _Tp __tmp(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
	    _M_insert_aux_arg(__position._M_const_cast(),
			      cxx14::move_if_noexcept(__tmp));
	  }
	return iterator(this->_M_impl._M_start + __n);
      }


      void
      resize(size_type __new_size)
      {
	if (__new_size > size())
	  _M_default_append(__new_size - size());
	else if (__new_size < size())
	  _M_erase_at_end(this->_M_impl._M_start + __new_size);
      }

      iterator
      insert(iterator __position, const cxx14::tag<value_type>& __x)
      { return insert(const_iterator(__position), __x); }

      iterator
      insert(const_iterator __position, const value_type& __x)
      { return insert(__position._M_const_cast(), __x); }

      iterator
      insert(const_iterator __position, const cxx14::tag<value_type>& __x);

      iterator
      insert(const_iterator __position, size_type __n, const value_type& __x)
      { return insert(__position._M_const_cast(), __n, __x); }

      template <typename _InputIterator>
      iterator
      insert(const_iterator __position, _InputIterator __first,
	     _InputIterator __last)
      { return insert(__position._M_const_cast(), __first, __last); }

      iterator
      erase(const_iterator __position)
      { return _M_erase(__position._M_const_cast()); }

      iterator
      erase(const_iterator __first, const_iterator __last)
      { return _M_erase(__first._M_const_cast(), __last._M_const_cast()); }

      vector(size_type __n, const value_type& __value,
	     const allocator_type& __a = allocator_type())
      : _Base(__n, __a)
      { _M_fill_initialize(__n, __value); }

      vector(const vector& __x)
      : _Base(__x.size(),
        detail::container::allocator_traits<_Tp_alloc_type>::select_on_container_copy_construction(__x._M_get_Tp_allocator()))
      { this->_M_impl._M_finish =
	  detail::container::__uninitialized_copy_a(__x.begin(), __x.end(),
				      this->_M_impl._M_start,
				      _M_get_Tp_allocator());
      }

      template<typename _InputIterator>
        vector(_InputIterator __first, _InputIterator __last,
	       const allocator_type& __a = allocator_type())
	: _Base(__a)
        {
	  typedef typename detail::container::__is_integer<_InputIterator>::type _Integral;
	  _M_initialize_dispatch(__first, __last, _Integral());
	}

      ~vector() CXX14_DETAIL_NOEXCEPT
      { detail::container::__vector_destroy(this->_M_impl._M_start, this->_M_impl._M_finish,
		      _M_get_Tp_allocator()); }

      vector&
      operator=(const vector& __x);

      void
      assign(size_type __n, const value_type& __val)
      { _M_fill_assign(__n, __val); }

      template<typename _InputIterator>
        void
        assign(_InputIterator __first, _InputIterator __last)
        {
	  typedef typename detail::container::__is_integer<_InputIterator>::type _Integral;
	  _M_assign_dispatch(__first, __last, _Integral());
	}

      using _Base::get_allocator;

      iterator
      begin() CXX14_DETAIL_NOEXCEPT
      { return iterator(this->_M_impl._M_start); }

      const_iterator
      begin() const CXX14_DETAIL_NOEXCEPT
      { return const_iterator(this->_M_impl._M_start); }

      iterator
      end() CXX14_DETAIL_NOEXCEPT
      { return iterator(this->_M_impl._M_finish); }

      const_iterator
      end() const CXX14_DETAIL_NOEXCEPT
      { return const_iterator(this->_M_impl._M_finish); }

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
      { return const_iterator(this->_M_impl._M_start); }

      const_iterator
      cend() const CXX14_DETAIL_NOEXCEPT
      { return const_iterator(this->_M_impl._M_finish); }

      const_reverse_iterator
      crbegin() const CXX14_DETAIL_NOEXCEPT
      { return const_reverse_iterator(end()); }

      const_reverse_iterator
      crend() const CXX14_DETAIL_NOEXCEPT
      { return const_reverse_iterator(begin()); }

      size_type
      size() const CXX14_DETAIL_NOEXCEPT
      { return size_type(this->_M_impl._M_finish - this->_M_impl._M_start); }

      size_type
      max_size() const CXX14_DETAIL_NOEXCEPT
      { return _Alloc_traits::max_size(_M_get_Tp_allocator()); }

      void
      resize(size_type __new_size, const value_type& __x)
      {
	if (__new_size > size())
	  insert(end(), __new_size - size(), __x);
	else if (__new_size < size())
	  _M_erase_at_end(this->_M_impl._M_start + __new_size);
      }

      void
      shrink_to_fit()
      { _M_shrink_to_fit(); }

      size_type
      capacity() const CXX14_DETAIL_NOEXCEPT
      { return size_type(this->_M_impl._M_end_of_storage
			 - this->_M_impl._M_start); }

      bool
      empty() const CXX14_DETAIL_NOEXCEPT
      { return begin() == end(); }

      void
      reserve(size_type __n);

      reference
      operator[](size_type __n) CXX14_DETAIL_NOEXCEPT
      { return *(this->_M_impl._M_start + __n); }

      const_reference
      operator[](size_type __n) const CXX14_DETAIL_NOEXCEPT
      { return *(this->_M_impl._M_start + __n); }

    protected:
      void
      _M_range_check(size_type __n) const
      {
	if (__n >= this->size())
	  detail::container::__throw_out_of_range("vector range check");
      }

    public:
      reference
      at(size_type __n)
      {
	_M_range_check(__n);
	return (*this)[__n];
      }

      const_reference
      at(size_type __n) const
      {
	_M_range_check(__n);
	return (*this)[__n];
      }

      reference
      front() CXX14_DETAIL_NOEXCEPT
      { return *begin(); }

      const_reference
      front() const CXX14_DETAIL_NOEXCEPT
      { return *begin(); }

      reference
      back() CXX14_DETAIL_NOEXCEPT
      { return *(end() - 1); }

      const_reference
      back() const CXX14_DETAIL_NOEXCEPT
      { return *(end() - 1); }

      pointer
      data() CXX14_DETAIL_NOEXCEPT
      { return _M_data_ptr(this->_M_impl._M_start); }

      const_pointer
      data() const CXX14_DETAIL_NOEXCEPT
      { return _M_data_ptr(this->_M_impl._M_start); }

      void
      push_back(const value_type& __x)
      {
	if (this->_M_impl._M_finish != this->_M_impl._M_end_of_storage)
	  {
	    _Alloc_traits::construct(this->_M_impl, this->_M_impl._M_finish,
	                             __x);
	    ++this->_M_impl._M_finish;
	  }
	else
	  _M_insert_aux(end(), __x);
      }

      void
      pop_back() CXX14_DETAIL_NOEXCEPT
      {
	--this->_M_impl._M_finish;
	_Alloc_traits::destroy(this->_M_impl, this->_M_impl._M_finish);
      }

      iterator
      insert(iterator __position, const value_type& __x);

      iterator
      insert(iterator __position, size_type __n, const value_type& __x)
      {
	size_type __offset = __position - begin();
	_M_fill_insert(__position, __n, __x);
	return begin() + __offset;
      }

      template<typename _InputIterator>
        iterator
        insert(iterator __position, _InputIterator __first,
	       _InputIterator __last)
        {
	  size_type __offset = __position - begin();
	  typedef typename detail::container::__is_integer<_InputIterator>::type _Integral;
	  _M_insert_dispatch(__position, __first, __last, _Integral());
	  return begin() + __offset;
	}

      iterator
      erase(iterator __position)
      { return _M_erase(__position); }

      iterator
      erase(iterator __first, iterator __last)
      { return _M_erase(__first, __last); }

      void
      swap(vector& __x) CXX14_DETAIL_NOEXCEPT
      {
	this->_M_impl._M_swap_data(__x._M_impl);
	detail::container::__alloc_on_swap(this->_M_get_Tp_allocator(),
					   __x._M_get_Tp_allocator());
      }

      void
      clear() CXX14_DETAIL_NOEXCEPT
      { _M_erase_at_end(this->_M_impl._M_start); }

    protected:
      template<typename _ForwardIterator>
        pointer
        _M_allocate_and_copy(size_type __n,
			     _ForwardIterator __first, _ForwardIterator __last)
        {
	  pointer __result = this->_M_allocate(__n);
	  try
	    {
	      detail::container::__uninitialized_copy_a(__first, __last, __result,
					  _M_get_Tp_allocator());
	      return __result;
	    }
	  catch(...)
	    {
	      _M_deallocate(__result, __n);
	      throw;
	    }
	}

      template<typename _Integer>
        void
        _M_initialize_dispatch(_Integer __n, _Integer __value, cxx14::true_type)
        {
	  this->_M_impl._M_start = _M_allocate(static_cast<size_type>(__n));
	  this->_M_impl._M_end_of_storage =
	    this->_M_impl._M_start + static_cast<size_type>(__n);
	  _M_fill_initialize(static_cast<size_type>(__n), __value);
	}

      template<typename _InputIterator>
        void
        _M_initialize_dispatch(_InputIterator __first, _InputIterator __last,
			       cxx14::false_type)
        {
	  typedef typename cxx14::__iterator_category_of<_InputIterator>::
	    type _IterCategory;
	  _M_range_initialize(__first, __last, _IterCategory());
	}

      template<typename _InputIterator>
        void
        _M_range_initialize(_InputIterator __first,
			    _InputIterator __last, cxx14::input_iterator_tag)
        {
	  for (; __first != __last; ++__first)
	    push_back(*__first);
	}

      template<typename _ForwardIterator>
        void
        _M_range_initialize(_ForwardIterator __first,
			    _ForwardIterator __last, cxx14::forward_iterator_tag)
        {
	  const size_type __n = cxx14::distance(__first, __last);
	  this->_M_impl._M_start = this->_M_allocate(__n);
	  this->_M_impl._M_end_of_storage = this->_M_impl._M_start + __n;
	  this->_M_impl._M_finish =
	    detail::container::__uninitialized_copy_a(__first, __last,
					this->_M_impl._M_start,
					_M_get_Tp_allocator());
	}

      void
      _M_fill_initialize(size_type __n, const value_type& __value)
      {
	this->_M_impl._M_finish =
	  detail::container::__uninitialized_fill_n_a(this->_M_impl._M_start, __n, __value,
					_M_get_Tp_allocator());
      }

      void
      _M_default_initialize(size_type __n)
      {
	this->_M_impl._M_finish =
	  detail::container::__uninitialized_default_n_a(this->_M_impl._M_start, __n,
					   _M_get_Tp_allocator());
      }

      template<typename _Integer>
        void
        _M_assign_dispatch(_Integer __n, _Integer __val, cxx14::true_type)
        { _M_fill_assign(__n, __val); }

      template<typename _InputIterator>
        void
        _M_assign_dispatch(_InputIterator __first, _InputIterator __last,
			   cxx14::false_type)
        {
	  typedef typename cxx14::__iterator_category_of<_InputIterator>::
	    type _IterCategory;
	  _M_assign_aux(__first, __last, _IterCategory());
	}

      template<typename _InputIterator>
        void
        _M_assign_aux(_InputIterator __first, _InputIterator __last,
		      cxx14::input_iterator_tag);

      template<typename _ForwardIterator>
        void
        _M_assign_aux(_ForwardIterator __first, _ForwardIterator __last,
		      cxx14::forward_iterator_tag);

      void
      _M_fill_assign(size_type __n, const value_type& __val);

      template<typename _Integer>
        void
        _M_insert_dispatch(iterator __pos, _Integer __n, _Integer __val,
			   cxx14::true_type)
        { _M_fill_insert(__pos, __n, __val); }

      template<typename _InputIterator>
        void
        _M_insert_dispatch(iterator __pos, _InputIterator __first,
			   _InputIterator __last, cxx14::false_type)
        {
	  typedef typename cxx14::__iterator_category_of<_InputIterator>::
	    type _IterCategory;
	  _M_range_insert(__pos, __first, __last, _IterCategory());
	}

      template<typename _InputIterator>
        void
        _M_range_insert(iterator __pos, _InputIterator __first,
			_InputIterator __last, cxx14::input_iterator_tag);

      template<typename _ForwardIterator>
        void
        _M_range_insert(iterator __pos, _ForwardIterator __first,
			_ForwardIterator __last, cxx14::forward_iterator_tag);

      void
      _M_fill_insert(iterator __pos, size_type __n, const value_type& __x);

      void
      _M_default_append(size_type __n);

      bool
      _M_shrink_to_fit();
      template <typename _Arg>
      void _M_insert_aux_arg(iterator __position, const _Arg& __arg);

      template <typename _Arg>
      void _M_insert_aux_arg_spare(iterator __position, const _Arg& __arg,
				   cxx14::false_type);

      template <typename _Arg>
      void _M_insert_aux_arg_spare(iterator __position, const _Arg& __arg,
				   cxx14::true_type);

      template <typename _Ctor>
      void _M_emplace_back_aux_ctor(const _Ctor& __ctor);

      void
      _M_insert_aux(iterator __position, const value_type& __x);

      template<typename _Arg>
      void
      _M_realloc_insert(iterator __position, const _Arg& __arg);

      void
      _M_insert_aux_grow_one();

      void
      _M_insert_aux_shift_right(iterator __position);

      size_type
      _M_check_len(size_type __n, const char* __s) const
      {
	if (max_size() - size() < __n)
	  detail::container::__throw_length_error((__s));

	const size_type __len = size() + (cxx14::max)(size(), __n);
	return (__len < size() || __len > max_size()) ? max_size() : __len;
      }

      void
      _M_erase_at_end(pointer __pos) CXX14_DETAIL_NOEXCEPT
      {
	detail::container::__vector_destroy(__pos, this->_M_impl._M_finish, _M_get_Tp_allocator());
	this->_M_impl._M_finish = __pos;
      }

      iterator
      _M_erase(iterator __position);

      iterator
      _M_erase(iterator __first, iterator __last);

      template<typename _Ptr>
	_Ptr
	_M_data_ptr(_Ptr __ptr) const
	{ return __ptr; }
    };

  template<typename _Tp, typename _Alloc>
    inline bool
    operator==(const vector<_Tp, _Alloc>& __x, const vector<_Tp, _Alloc>& __y)
    { return (__x.size() == __y.size()
	      && cxx14::equal(__x.begin(), __x.end(), __y.begin())); }

  template<typename _Tp, typename _Alloc>
    inline bool
    operator<(const vector<_Tp, _Alloc>& __x, const vector<_Tp, _Alloc>& __y)
    { return cxx14::lexicographical_compare(__x.begin(), __x.end(),
					  __y.begin(), __y.end()); }

  template<typename _Tp, typename _Alloc>
    inline bool
    operator!=(const vector<_Tp, _Alloc>& __x, const vector<_Tp, _Alloc>& __y)
    { return !(__x == __y); }

  template<typename _Tp, typename _Alloc>
    inline bool
    operator>(const vector<_Tp, _Alloc>& __x, const vector<_Tp, _Alloc>& __y)
    { return __y < __x; }

  template<typename _Tp, typename _Alloc>
    inline bool
    operator<=(const vector<_Tp, _Alloc>& __x, const vector<_Tp, _Alloc>& __y)
    { return !(__y < __x); }

  template<typename _Tp, typename _Alloc>
    inline bool
    operator>=(const vector<_Tp, _Alloc>& __x, const vector<_Tp, _Alloc>& __y)
    { return !(__x < __y); }

  template<typename _Tp, typename _Alloc>
    inline void
    swap(vector<_Tp, _Alloc>& __x, vector<_Tp, _Alloc>& __y)

    { __x.swap(__y); }

  typedef unsigned long _Bit_type;
  enum { _S_word_bit = int(CHAR_BIT * sizeof(_Bit_type)) };

  struct _Bit_reference
  {
    _Bit_type * _M_p;
    _Bit_type _M_mask;

    _Bit_reference(_Bit_type * __x, _Bit_type __y)
    : _M_p(__x), _M_mask(__y) { }

    _Bit_reference() CXX14_DETAIL_NOEXCEPT : _M_p(0), _M_mask(0) { }

#if CXX14_TT_CXX11
    _Bit_reference(const _Bit_reference&) = default;
#endif

    operator bool() const CXX14_DETAIL_NOEXCEPT
    { return !!(*_M_p & _M_mask); }

    _Bit_reference&
    operator=(bool __x) CXX14_DETAIL_NOEXCEPT
    {
      if (__x)
	*_M_p |= _M_mask;
      else
	*_M_p &= ~_M_mask;
      return *this;
    }

    _Bit_reference&
    operator=(const _Bit_reference& __x) CXX14_DETAIL_NOEXCEPT
    { return *this = bool(__x); }

    bool
    operator==(const _Bit_reference& __x) const
    { return bool(*this) == bool(__x); }

    bool
    operator<(const _Bit_reference& __x) const
    { return !bool(*this) && bool(__x); }

    void
    flip() CXX14_DETAIL_NOEXCEPT
    { *_M_p ^= _M_mask; }
  };

  struct _Bit_iterator_base
  {
    typedef cxx14::random_access_iterator_tag iterator_category;
    typedef bool                              value_type;
    typedef ::std::ptrdiff_t                    difference_type;
    typedef bool*                             pointer;
    typedef bool&                             reference;

    _Bit_type * _M_p;
    unsigned int _M_offset;

    _Bit_iterator_base(_Bit_type * __x, unsigned int __y)
    : _M_p(__x), _M_offset(__y) { }

    void
    _M_bump_up()
    {
      if (_M_offset++ == int(_S_word_bit) - 1)
	{
	  _M_offset = 0;
	  ++_M_p;
	}
    }

    void
    _M_bump_down()
    {
      if (_M_offset-- == 0)
	{
	  _M_offset = int(_S_word_bit) - 1;
	  --_M_p;
	}
    }

    void
    _M_incr(::std::ptrdiff_t __i)
    {
      difference_type __n = __i + _M_offset;
      _M_p += __n / int(_S_word_bit);
      __n = __n % int(_S_word_bit);
      if (__n < 0)
	{
	  __n += int(_S_word_bit);
	  --_M_p;
	}
      _M_offset = static_cast<unsigned int>(__n);
    }

    bool
    operator==(const _Bit_iterator_base& __i) const
    { return _M_p == __i._M_p && _M_offset == __i._M_offset; }

    bool
    operator<(const _Bit_iterator_base& __i) const
    {
      return _M_p < __i._M_p
	     || (_M_p == __i._M_p && _M_offset < __i._M_offset);
    }

    bool
    operator!=(const _Bit_iterator_base& __i) const
    { return !(*this == __i); }

    bool
    operator>(const _Bit_iterator_base& __i) const
    { return __i < *this; }

    bool
    operator<=(const _Bit_iterator_base& __i) const
    { return !(__i < *this); }

    bool
    operator>=(const _Bit_iterator_base& __i) const
    { return !(*this < __i); }
  };

  inline ::std::ptrdiff_t
  operator-(const _Bit_iterator_base& __x, const _Bit_iterator_base& __y)
  {
    return (int(_S_word_bit) * (__x._M_p - __y._M_p)
	    + __x._M_offset - __y._M_offset);
  }

  struct _Bit_iterator : public _Bit_iterator_base
  {
    typedef _Bit_reference  reference;
    typedef _Bit_reference* pointer;
    typedef _Bit_iterator   iterator;

    _Bit_iterator() : _Bit_iterator_base(0, 0) { }

    _Bit_iterator(_Bit_type * __x, unsigned int __y)
    : _Bit_iterator_base(__x, __y) { }

    iterator
    _M_const_cast() const
    { return *this; }

    reference
    operator*() const
    { return reference(_M_p, 1UL << _M_offset); }

    iterator&
    operator++()
    {
      _M_bump_up();
      return *this;
    }

    iterator
    operator++(int)
    {
      iterator __tmp = *this;
      _M_bump_up();
      return __tmp;
    }

    iterator&
    operator--()
    {
      _M_bump_down();
      return *this;
    }

    iterator
    operator--(int)
    {
      iterator __tmp = *this;
      _M_bump_down();
      return __tmp;
    }

    iterator&
    operator+=(difference_type __i)
    {
      _M_incr(__i);
      return *this;
    }

    iterator&
    operator-=(difference_type __i)
    {
      *this += -__i;
      return *this;
    }

    iterator
    operator+(difference_type __i) const
    {
      iterator __tmp = *this;
      return __tmp += __i;
    }

    iterator
    operator-(difference_type __i) const
    {
      iterator __tmp = *this;
      return __tmp -= __i;
    }

    reference
    operator[](difference_type __i) const
    { return *(*this + __i); }
  };

  inline _Bit_iterator
  operator+(::std::ptrdiff_t __n, const _Bit_iterator& __x)
  { return __x + __n; }

  struct _Bit_const_iterator : public _Bit_iterator_base
  {
    typedef bool                 reference;
    typedef bool                 const_reference;
    typedef const bool*          pointer;
    typedef _Bit_const_iterator  const_iterator;

    _Bit_const_iterator() : _Bit_iterator_base(0, 0) { }

    _Bit_const_iterator(_Bit_type * __x, unsigned int __y)
    : _Bit_iterator_base(__x, __y) { }

    _Bit_const_iterator(const _Bit_iterator& __x)
    : _Bit_iterator_base(__x._M_p, __x._M_offset) { }

    _Bit_iterator
    _M_const_cast() const
    { return _Bit_iterator(_M_p, _M_offset); }

    const_reference
    operator*() const
    { return _Bit_reference(_M_p, 1UL << _M_offset); }

    const_iterator&
    operator++()
    {
      _M_bump_up();
      return *this;
    }

    const_iterator
    operator++(int)
    {
      const_iterator __tmp = *this;
      _M_bump_up();
      return __tmp;
    }

    const_iterator&
    operator--()
    {
      _M_bump_down();
      return *this;
    }

    const_iterator
    operator--(int)
    {
      const_iterator __tmp = *this;
      _M_bump_down();
      return __tmp;
    }

    const_iterator&
    operator+=(difference_type __i)
    {
      _M_incr(__i);
      return *this;
    }

    const_iterator&
    operator-=(difference_type __i)
    {
      *this += -__i;
      return *this;
    }

    const_iterator
    operator+(difference_type __i) const
    {
      const_iterator __tmp = *this;
      return __tmp += __i;
    }

    const_iterator
    operator-(difference_type __i) const
    {
      const_iterator __tmp = *this;
      return __tmp -= __i;
    }

    const_reference
    operator[](difference_type __i) const
    { return *(*this + __i); }
  };

  inline _Bit_const_iterator
  operator+(::std::ptrdiff_t __n, const _Bit_const_iterator& __x)
  { return __x + __n; }

  inline void
  __fill_bvector(_Bit_iterator __first, _Bit_iterator __last, bool __x)
  {
    for (; __first != __last; ++__first)
      *__first = __x;
  }

  inline void
  fill(_Bit_iterator __first, _Bit_iterator __last, const bool& __x)
  {
    if (__first._M_p != __last._M_p)
      {
	cxx14::fill(__first._M_p + 1, __last._M_p, __x ? ~0 : 0);
	__fill_bvector(__first, _Bit_iterator(__first._M_p + 1, 0), __x);
	__fill_bvector(_Bit_iterator(__last._M_p, 0), __last, __x);
      }
    else
      __fill_bvector(__first, __last, __x);
  }

  template<typename _Alloc>
    struct _Bvector_base
    {
      typedef typename detail::container::__alloc_rebind<_Alloc, _Bit_type>::type _Bit_alloc_type;
      typedef typename detail::container::allocator_traits<_Bit_alloc_type>
	_Bit_alloc_traits;
      typedef typename _Bit_alloc_traits::pointer _Bit_pointer;

      struct _Bvector_impl
      : public _Bit_alloc_type
      {
	_Bit_iterator 	_M_start;
	_Bit_iterator 	_M_finish;
	_Bit_pointer 	_M_end_of_storage;

	_Bvector_impl()
	: _Bit_alloc_type(), _M_start(), _M_finish(), _M_end_of_storage()
	{ }

	_Bvector_impl(const _Bit_alloc_type& __a)
	: _Bit_alloc_type(__a), _M_start(), _M_finish(), _M_end_of_storage()
	{ }

	_Bit_type*
	_M_end_addr() const CXX14_DETAIL_NOEXCEPT
	{
	  if (_M_end_of_storage)
	    return cxx14::addressof(_M_end_of_storage[-1]) + 1;
	  return 0;
	}
      };

    public:
      typedef _Alloc allocator_type;

      _Bit_alloc_type&
      _M_get_Bit_allocator() CXX14_DETAIL_NOEXCEPT
      { return *static_cast<_Bit_alloc_type*>(&this->_M_impl); }

      const _Bit_alloc_type&
      _M_get_Bit_allocator() const CXX14_DETAIL_NOEXCEPT
      { return *static_cast<const _Bit_alloc_type*>(&this->_M_impl); }

      allocator_type
      get_allocator() const CXX14_DETAIL_NOEXCEPT
      { return allocator_type(_M_get_Bit_allocator()); }

      _Bvector_base()
      : _M_impl() { }

      _Bvector_base(const allocator_type& __a)
      : _M_impl(__a) { }

      ~_Bvector_base()
      { this->_M_deallocate(); }

    protected:
      _Bvector_impl _M_impl;

      _Bit_pointer
      _M_allocate(::std::size_t __n)
      { return _Bit_alloc_traits::allocate(_M_impl, _S_nword(__n)); }

      void
      _M_deallocate()
      {
	if (_M_impl._M_start._M_p)
	  {
	    const ::std::size_t __n = _M_impl._M_end_addr() - _M_impl._M_start._M_p;
	    _Bit_alloc_traits::deallocate(_M_impl,
					  _M_impl._M_end_of_storage - __n,
					  __n);
	  }
      }

      static ::std::size_t
      _S_nword(::std::size_t __n)
      { return (__n + int(_S_word_bit) - 1) / int(_S_word_bit); }
    };

template<typename _Alloc>
  class vector<bool, _Alloc> : protected _Bvector_base<_Alloc>
  {
    typedef _Bvector_base<_Alloc>			 _Base;
    typedef typename _Base::_Bit_pointer		 _Bit_pointer;
    typedef typename _Base::_Bit_alloc_traits		 _Bit_alloc_traits;

    template<typename> friend struct hash;

  public:
    typedef bool                                         value_type;
    typedef ::std::size_t                                       size_type;
    typedef ::std::ptrdiff_t                                    difference_type;
    typedef _Bit_reference                               reference;
    typedef bool                                         const_reference;
    typedef _Bit_reference*                              pointer;
    typedef const bool*                                  const_pointer;
    typedef _Bit_iterator                                iterator;
    typedef _Bit_const_iterator                          const_iterator;
    typedef cxx14::reverse_iterator<const_iterator>        const_reverse_iterator;
    typedef cxx14::reverse_iterator<iterator>              reverse_iterator;
    typedef _Alloc                        		 allocator_type;

    allocator_type get_allocator() const CXX14_DETAIL_NOEXCEPT
    { return _Base::get_allocator(); }

  protected:
    using _Base::_M_allocate;
    using _Base::_M_deallocate;
    using _Base::_S_nword;
    using _Base::_M_get_Bit_allocator;

  public:
    vector()
    : _Base() { }

    explicit
    vector(const allocator_type& __a)
    : _Base(__a) { }
      explicit
      vector(size_type __n)
      : _Base()
      {
	_M_initialize(__n);
	cxx14::fill(this->_M_impl._M_start._M_p,
		    this->_M_impl._M_end_addr(), _Bit_type(0));
      }

      explicit
      vector(size_type __n, const allocator_type& __a)
      : _Base(__a)
      {
	_M_initialize(__n);
	cxx14::fill(this->_M_impl._M_start._M_p,
		    this->_M_impl._M_end_addr(), _Bit_type(0));
      }

      template <typename _A1>
      void emplace_back(const _A1& __a1)
      { push_back(bool(__a1)); }

      template <typename _A1>
      void emplace_back(_A1& __a1)
      { push_back(bool(__a1)); }

      void emplace_back()
      { push_back(false); }

      void
      resize(size_type __new_size)
      {
	if (__new_size > size())
	  insert(end(), __new_size - size(), false);
	else if (__new_size < size())
	  _M_erase_at_end(begin() + __new_size);
      }

      vector(const cxx14::tag<vector>& __x) CXX14_DETAIL_NOEXCEPT
      : _Base(__x.get()._M_get_Bit_allocator())
      {
	this->_M_impl._M_start = __x.get()._M_impl._M_start;
	this->_M_impl._M_finish = __x.get()._M_impl._M_finish;
	this->_M_impl._M_end_of_storage = __x.get()._M_impl._M_end_of_storage;
	__x.get()._M_impl._M_start = iterator();
	__x.get()._M_impl._M_finish = iterator();
	__x.get()._M_impl._M_end_of_storage = 0;
      }

      vector(const cxx14::tag<vector>& __x, const allocator_type& __a)
      : _Base(__a)
      {
	if (this->_M_get_Bit_allocator()
	    == __x.get()._M_get_Bit_allocator())
	  {
	    this->_M_impl._M_start = __x.get()._M_impl._M_start;
	    this->_M_impl._M_finish = __x.get()._M_impl._M_finish;
	    this->_M_impl._M_end_of_storage
	      = __x.get()._M_impl._M_end_of_storage;
	    __x.get()._M_impl._M_start = iterator();
	    __x.get()._M_impl._M_finish = iterator();
	    __x.get()._M_impl._M_end_of_storage = 0;
	  }
	else
	  {
	    _M_initialize(__x.get().size());
	    _M_copy_aligned(__x.get().begin(), __x.get().end(),
			    this->_M_impl._M_start);
	    __x.get().clear();
	  }
      }

      vector&
      operator=(const cxx14::tag<vector>& __x)
      {
	if (this != &__x.get())
	  {
	    if (this->_M_get_Bit_allocator()
		== __x.get()._M_get_Bit_allocator())
	      {
		_M_deallocate();
		this->_M_impl._M_start = __x.get()._M_impl._M_start;
		this->_M_impl._M_finish = __x.get()._M_impl._M_finish;
		this->_M_impl._M_end_of_storage
		  = __x.get()._M_impl._M_end_of_storage;
		__x.get()._M_impl._M_start = iterator();
		__x.get()._M_impl._M_finish = iterator();
		__x.get()._M_impl._M_end_of_storage = 0;
	      }
	    else
	      {
		this->assign(__x.get().begin(), __x.get().end());
		__x.get().clear();
	      }
	  }
	return *this;
      }

      vector(const vector& __x, const allocator_type& __a)
      : _Base(__a)
      {
	this->_M_initialize(__x.size());
	cxx14::copy(__x.begin(), __x.end(), begin());
      }

    vector(size_type __n, const bool& __value,
	   const allocator_type& __a = allocator_type())
    : _Base(__a)
    {
      _M_initialize(__n);
      cxx14::fill(this->_M_impl._M_start._M_p, this->_M_impl._M_end_addr(),
		__value ? ~0 : 0);
    }

    vector(const vector& __x)
    : _Base(_Bit_alloc_traits::select_on_container_copy_construction(__x._M_get_Bit_allocator()))
    {
      _M_initialize(__x.size());
      _M_copy_aligned(__x.begin(), __x.end(), this->_M_impl._M_start);
    }

    template<typename _InputIterator>
      vector(_InputIterator __first, _InputIterator __last,
	     const allocator_type& __a = allocator_type())
      : _Base(__a)
      {
	typedef typename detail::container::__is_integer<_InputIterator>::type _Integral;
	_M_initialize_dispatch(__first, __last, _Integral());
      }

    ~vector() CXX14_DETAIL_NOEXCEPT { }

    vector&
    operator=(const vector& __x)
    {
      if (&__x == this)
	return *this;
      typedef detail::container::__alloc_traits<
	  typename _Base::_Bit_alloc_type> _Prop_traits;
      if (_Prop_traits::_S_propagate_on_copy_assign())
	{
	  if (!_Prop_traits::_S_always_equal()
	      && _M_get_Bit_allocator() != __x._M_get_Bit_allocator())
	    {
	      vector __tmp(__x, __x.get_allocator());
	      this->_M_deallocate();
	      this->_M_impl._M_start = iterator();
	      this->_M_impl._M_finish = iterator();
	      this->_M_impl._M_end_of_storage = _Bit_pointer();
	      _Prop_traits::_S_on_copy(_M_get_Bit_allocator(),
				       __x._M_get_Bit_allocator());
	      this->_M_impl._M_start = __tmp._M_impl._M_start;
	      this->_M_impl._M_finish = __tmp._M_impl._M_finish;
	      this->_M_impl._M_end_of_storage
		= __tmp._M_impl._M_end_of_storage;
	      __tmp._M_impl._M_start = iterator();
	      __tmp._M_impl._M_finish = iterator();
	      __tmp._M_impl._M_end_of_storage = _Bit_pointer();
	      return *this;
	    }
	  _Prop_traits::_S_on_copy(_M_get_Bit_allocator(),
				   __x._M_get_Bit_allocator());
	}
      if (__x.size() > capacity())
	{
	  this->_M_deallocate();
	  _M_initialize(__x.size());
	}
      this->_M_impl._M_finish = _M_copy_aligned(__x.begin(), __x.end(),
						begin());
      return *this;
    }

    void
    assign(size_type __n, const bool& __x)
    { _M_fill_assign(__n, __x); }

    template<typename _InputIterator>
      void
      assign(_InputIterator __first, _InputIterator __last)
      {
	typedef typename detail::container::__is_integer<_InputIterator>::type _Integral;
	_M_assign_dispatch(__first, __last, _Integral());
      }

    iterator
    begin() CXX14_DETAIL_NOEXCEPT
    { return this->_M_impl._M_start; }

    const_iterator
    begin() const CXX14_DETAIL_NOEXCEPT
    { return this->_M_impl._M_start; }

    iterator
    end() CXX14_DETAIL_NOEXCEPT
    { return this->_M_impl._M_finish; }

    const_iterator
    end() const CXX14_DETAIL_NOEXCEPT
    { return this->_M_impl._M_finish; }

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
    { return this->_M_impl._M_start; }

    const_iterator
    cend() const CXX14_DETAIL_NOEXCEPT
    { return this->_M_impl._M_finish; }

    const_reverse_iterator
    crbegin() const CXX14_DETAIL_NOEXCEPT
    { return const_reverse_iterator(end()); }

    const_reverse_iterator
    crend() const CXX14_DETAIL_NOEXCEPT
    { return const_reverse_iterator(begin()); }

    size_type
    size() const CXX14_DETAIL_NOEXCEPT
    { return size_type(end() - begin()); }

    size_type
    max_size() const CXX14_DETAIL_NOEXCEPT
    {
      const size_type __isize =
	(::std::numeric_limits<difference_type>::max)()
	- int(_S_word_bit) + 1;
      const size_type __asize
	= _Bit_alloc_traits::max_size(_M_get_Bit_allocator());
      return (__asize <= __isize / int(_S_word_bit)
	      ? __asize * int(_S_word_bit) : __isize);
    }

    size_type
    capacity() const CXX14_DETAIL_NOEXCEPT
    { return size_type(const_iterator(this->_M_impl._M_end_addr(), 0)
		       - begin()); }

    bool
    empty() const CXX14_DETAIL_NOEXCEPT
    { return begin() == end(); }

    reference
    operator[](size_type __n)
    {
      return *iterator(this->_M_impl._M_start._M_p
		       + __n / int(_S_word_bit), __n % int(_S_word_bit));
    }

    const_reference
    operator[](size_type __n) const
    {
      return *const_iterator(this->_M_impl._M_start._M_p
			     + __n / int(_S_word_bit), __n % int(_S_word_bit));
    }

  protected:
    void
    _M_range_check(size_type __n) const
    {
      if (__n >= this->size())
	detail::container::__throw_out_of_range("vector range check");
    }

  public:
    reference
    at(size_type __n)
    { _M_range_check(__n); return (*this)[__n]; }

    const_reference
    at(size_type __n) const
    { _M_range_check(__n); return (*this)[__n]; }

    void
    reserve(size_type __n)
    {
      if (__n > max_size())
	detail::container::__throw_length_error(("vector::reserve"));
      if (capacity() < __n)
	_M_reallocate(__n);
    }

    reference
    front()
    { return *begin(); }

    const_reference
    front() const
    { return *begin(); }

    reference
    back()
    { return *(end() - 1); }

    const_reference
    back() const
    { return *(end() - 1); }

    void
    data() CXX14_DETAIL_NOEXCEPT { }

    void
    push_back(bool __x)
    {
      if (this->_M_impl._M_finish._M_p != this->_M_impl._M_end_addr())
        *this->_M_impl._M_finish++ = __x;
      else
        _M_insert_aux(end(), __x);
    }

    void
    swap(vector& __x) CXX14_DETAIL_NOEXCEPT
    {
      detail::container::__swap_val(this->_M_impl._M_start, __x._M_impl._M_start);
      detail::container::__swap_val(this->_M_impl._M_finish, __x._M_impl._M_finish);
      detail::container::__swap_val(this->_M_impl._M_end_of_storage,
		__x._M_impl._M_end_of_storage);
      detail::container::__alloc_on_swap(this->_M_get_Bit_allocator(),
					 __x._M_get_Bit_allocator());
    }

    static void
    swap(reference __x, reference __y) CXX14_DETAIL_NOEXCEPT
    {
      bool __tmp = __x;
      __x = __y;
      __y = __tmp;
    }

    iterator
    insert(iterator __position, const bool& __x = bool())
    {
      const difference_type __n = __position - begin();
      if (this->_M_impl._M_finish._M_p != this->_M_impl._M_end_addr()
	  && __position == end())
        *this->_M_impl._M_finish++ = __x;
      else
        _M_insert_aux(__position._M_const_cast(), __x);
      return begin() + __n;
    }

    iterator
    insert(const_iterator __position, const bool& __x = bool())
    { return insert(__position._M_const_cast(), __x); }

    template<typename _InputIterator>
      iterator
      insert(iterator __position,
	     _InputIterator __first, _InputIterator __last)
      {
	const difference_type __n = __position - begin();
	typedef typename detail::container::__is_integer<_InputIterator>::type _Integral;
	_M_insert_dispatch(__position, __first, __last, _Integral());
	return begin() + __n;
      }

    template<typename _InputIterator>
      iterator
      insert(const_iterator __position,
	     _InputIterator __first, _InputIterator __last)
      {
	const difference_type __n = __position - cbegin();
	insert(__position._M_const_cast(), __first, __last);
	return begin() + __n;
      }

    iterator
    insert(iterator __position, size_type __n, const bool& __x)
    {
      const difference_type __n_off = __position - begin();
      _M_fill_insert(__position, __n, __x);
      return begin() + __n_off;
    }

    iterator
    insert(const_iterator __position, size_type __n, const bool& __x)
    { return insert(__position._M_const_cast(), __n, __x); }

    iterator
    emplace(const_iterator __position)
    { return insert(__position, false); }

    template <typename _A1>
    iterator
    emplace(const_iterator __position, const _A1& __a1)
    { return insert(__position, bool(__a1)); }

    template <typename _A1>
    iterator
    emplace(const_iterator __position, _A1& __a1)
    { return insert(__position, bool(__a1)); }

    void
    pop_back()
    { --this->_M_impl._M_finish; }

    iterator
    erase(iterator __position)
    { return _M_erase(__position._M_const_cast()); }

    iterator
    erase(iterator __first, iterator __last)
    { return _M_erase(__first._M_const_cast(), __last._M_const_cast()); }

    iterator
    erase(const_iterator __position)
    { return _M_erase(__position._M_const_cast()); }

    iterator
    erase(const_iterator __first, const_iterator __last)
    { return _M_erase(__first._M_const_cast(), __last._M_const_cast()); }

    void
    resize(size_type __new_size, bool __x)
    {
      if (__new_size < size())
        _M_erase_at_end(begin() + difference_type(__new_size));
      else
        insert(end(), __new_size - size(), __x);
    }

    void
    shrink_to_fit()
    { _M_shrink_to_fit(); }

    void
    flip() CXX14_DETAIL_NOEXCEPT
    {
      _Bit_type * const __end = this->_M_impl._M_end_addr();
      for (_Bit_type * __p = this->_M_impl._M_start._M_p; __p != __end; ++__p)
        *__p = ~*__p;
    }

    void
    clear() CXX14_DETAIL_NOEXCEPT
    { _M_erase_at_end(begin()); }

  protected:
    iterator
    _M_copy_aligned(const_iterator __first, const_iterator __last,
		    iterator __result)
    {
      _Bit_type* __q = cxx14::copy(__first._M_p, __last._M_p, __result._M_p);
      return cxx14::copy(const_iterator(__last._M_p, 0), __last,
		       iterator(__q, 0));
    }

    void
    _M_initialize(size_type __n)
    {
      _Bit_pointer __q = this->_M_allocate(__n);
      this->_M_impl._M_end_of_storage = __q + _S_nword(__n);
      this->_M_impl._M_start = iterator(cxx14::addressof(*__q), 0);
      this->_M_impl._M_finish = this->_M_impl._M_start + difference_type(__n);
    }

    void
    _M_reallocate(size_type __n);

    bool
    _M_shrink_to_fit();

    template<typename _Integer>
      void
      _M_initialize_dispatch(_Integer __n, _Integer __x, cxx14::true_type)
      {
	_M_initialize(static_cast<size_type>(__n));
	cxx14::fill(this->_M_impl._M_start._M_p,
		  this->_M_impl._M_end_addr(), __x ? ~0 : 0);
      }

    template<typename _InputIterator>
      void
      _M_initialize_dispatch(_InputIterator __first, _InputIterator __last,
			     cxx14::false_type)
      { _M_initialize_range(__first, __last,
			    cxx14::__iterator_category(__first)); }

    template<typename _InputIterator>
      void
      _M_initialize_range(_InputIterator __first, _InputIterator __last,
			  cxx14::input_iterator_tag)
      {
	for (; __first != __last; ++__first)
	  push_back(*__first);
      }

    template<typename _ForwardIterator>
      void
      _M_initialize_range(_ForwardIterator __first, _ForwardIterator __last,
			  cxx14::forward_iterator_tag)
      {
	const size_type __n = cxx14::distance(__first, __last);
	_M_initialize(__n);
	cxx14::copy(__first, __last, this->_M_impl._M_start);
      }

    template<typename _Integer>
      void
      _M_assign_dispatch(_Integer __n, _Integer __val, cxx14::true_type)
      { _M_fill_assign(__n, __val); }

    template<class _InputIterator>
      void
      _M_assign_dispatch(_InputIterator __first, _InputIterator __last,
			 cxx14::false_type)
      { _M_assign_aux(__first, __last, cxx14::__iterator_category(__first)); }

    void
    _M_fill_assign(::std::size_t __n, bool __x)
    {
      if (__n > size())
	{
	  cxx14::fill(this->_M_impl._M_start._M_p,
		    this->_M_impl._M_end_addr(), __x ? ~0 : 0);
	  insert(end(), __n - size(), __x);
	}
      else
	{
	  _M_erase_at_end(begin() + __n);
	  cxx14::fill(this->_M_impl._M_start._M_p,
		    this->_M_impl._M_end_addr(), __x ? ~0 : 0);
	}
    }

    template<typename _InputIterator>
      void
      _M_assign_aux(_InputIterator __first, _InputIterator __last,
		    cxx14::input_iterator_tag)
      {
	iterator __cur = begin();
	for (; __first != __last && __cur != end(); ++__cur, ++__first)
	  *__cur = *__first;
	if (__first == __last)
	  _M_erase_at_end(__cur);
	else
	  insert(end(), __first, __last);
      }

    template<typename _ForwardIterator>
      void
      _M_assign_aux(_ForwardIterator __first, _ForwardIterator __last,
		    cxx14::forward_iterator_tag)
      {
	const size_type __len = cxx14::distance(__first, __last);
	if (__len < size())
	  _M_erase_at_end(cxx14::copy(__first, __last, begin()));
	else
	  {
	    _ForwardIterator __mid = __first;
	    cxx14::advance(__mid, size());
	    cxx14::copy(__first, __mid, begin());
	    insert(end(), __mid, __last);
	  }
      }

    template<typename _Integer>
      void
      _M_insert_dispatch(iterator __pos, _Integer __n, _Integer __x,
			 cxx14::true_type)
      { _M_fill_insert(__pos, __n, __x); }

    template<typename _InputIterator>
      void
      _M_insert_dispatch(iterator __pos,
			 _InputIterator __first, _InputIterator __last,
			 cxx14::false_type)
      { _M_insert_range(__pos, __first, __last,
			cxx14::__iterator_category(__first)); }

    void
    _M_fill_insert(iterator __position, size_type __n, bool __x);

    template<typename _InputIterator>
      void
      _M_insert_range(iterator __pos, _InputIterator __first,
		      _InputIterator __last, cxx14::input_iterator_tag)
      {
	for (; __first != __last; ++__first)
	  {
	    __pos = insert(__pos, *__first);
	    ++__pos;
	  }
      }

    template<typename _ForwardIterator>
      void
      _M_insert_range(iterator __position, _ForwardIterator __first,
		      _ForwardIterator __last, cxx14::forward_iterator_tag);

    void
    _M_insert_aux(iterator __position, bool __x);

    size_type
    _M_check_len(size_type __n, const char* __s) const
    {
      if (max_size() - size() < __n)
	detail::container::__throw_length_error((__s));

      const size_type __len = size() + (cxx14::max)(size(), __n);
      return (__len < size() || __len > max_size()) ? max_size() : __len;
    }

    void
    _M_erase_at_end(iterator __pos)
    { this->_M_impl._M_finish = __pos; }

    iterator
    _M_erase(iterator __pos);

    iterator
    _M_erase(iterator __first, iterator __last);
  };
  template<typename _Tp, typename _Alloc>
    void
    vector<_Tp, _Alloc>::
    reserve(size_type __n)
    {
      if (__n > this->max_size())
	detail::container::__throw_length_error(("vector::reserve"));
      if (this->capacity() < __n)
	{
	  pointer __tmp = _M_allocate(__n);
	  pointer __tmp_finish;
	  try
	    {
	      __tmp_finish
		= detail::container::__uninitialized_move_if_noexcept_a
		(this->_M_impl._M_start, this->_M_impl._M_finish,
		 __tmp, _M_get_Tp_allocator());
	    }
	  catch(...)
	    {
	      _M_deallocate(__tmp, __n);
	      throw;
	    }
	  detail::container::__vector_destroy(this->_M_impl._M_start, this->_M_impl._M_finish,
			_M_get_Tp_allocator());
	  _M_deallocate(this->_M_impl._M_start,
			this->_M_impl._M_end_of_storage
			- this->_M_impl._M_start);
	  this->_M_impl._M_start = __tmp;
	  this->_M_impl._M_finish = __tmp_finish;
	  this->_M_impl._M_end_of_storage = this->_M_impl._M_start + __n;
	}
    }

  template<typename _Tp, typename _Alloc>
    typename vector<_Tp, _Alloc>::iterator
    vector<_Tp, _Alloc>::
    insert(iterator __position, const value_type& __x)
    {
      const size_type __n = __position - begin();
      if (this->_M_impl._M_finish != this->_M_impl._M_end_of_storage
	  && __position == end())
	{
	  _Alloc_traits::construct(this->_M_impl, this->_M_impl._M_finish, __x);
	  ++this->_M_impl._M_finish;
	}
      else
	{
	    _M_insert_aux(__position, __x);
	}
      return iterator(this->_M_impl._M_start + __n);
    }

  template<typename _Tp, typename _Alloc>
    typename vector<_Tp, _Alloc>::iterator
    vector<_Tp, _Alloc>::
    _M_erase(iterator __position)
    {
      for (iterator __first = __position + 1, __result = __position;
	   __first != end(); ++__first, ++__result)
	detail::container::__vector_assign_arg(
	    *__result, cxx14::move_if_noexcept(*__first));
      --this->_M_impl._M_finish;
      _Alloc_traits::destroy(this->_M_impl, this->_M_impl._M_finish);
      return __position;
    }

  template<typename _Tp, typename _Alloc>
    typename vector<_Tp, _Alloc>::iterator
    vector<_Tp, _Alloc>::
    _M_erase(iterator __first, iterator __last)
    {
      if (__first != __last)
	{
	  for (iterator __i = __last, __result = __first; __i != end();
	       ++__i, ++__result)
	    detail::container::__vector_assign_arg(
		*__result, cxx14::move_if_noexcept(*__i));
	  _M_erase_at_end(__first.base() + (end() - __last));
	}
      return __first;
    }

  template<typename _Tp, typename _Alloc>
    vector<_Tp, _Alloc>&
    vector<_Tp, _Alloc>::
    operator=(const vector<_Tp, _Alloc>& __x)
    {
      if (&__x != this)
	{
	  typedef detail::container::__alloc_traits<_Tp_alloc_type>
	    _Prop_traits;
	  const size_type __xlen = __x.size();
	  if (_Prop_traits::_S_propagate_on_copy_assign())
	    {
	      if (!_Prop_traits::_S_always_equal()
		  && _M_get_Tp_allocator() != __x._M_get_Tp_allocator())
		{
		  _Tp_alloc_type __new_alloc(__x._M_get_Tp_allocator());
		  pointer __tmp = pointer();
		  if (__xlen != 0)
		    __tmp = _Alloc_traits::allocate(__new_alloc, __xlen);
		  try
		    {
		      detail::container::__uninitialized_copy_a(
			  __x.begin(), __x.end(), __tmp, __new_alloc);
		    }
		  catch(...)
		    {
		      if (__tmp != pointer())
			_Alloc_traits::deallocate(__new_alloc, __tmp, __xlen);
		      throw;
		    }
		  detail::container::__vector_destroy(
		      this->_M_impl._M_start, this->_M_impl._M_finish,
		      _M_get_Tp_allocator());
		  _M_deallocate(this->_M_impl._M_start,
				this->_M_impl._M_end_of_storage
				- this->_M_impl._M_start);
		  this->_M_impl._M_start = pointer();
		  this->_M_impl._M_finish = pointer();
		  this->_M_impl._M_end_of_storage = pointer();
		  try
		    {
		      _Prop_traits::_S_on_copy(_M_get_Tp_allocator(),
					       __x._M_get_Tp_allocator());
		    }
		  catch(...)
		    {
		      if (__tmp != pointer())
			_Alloc_traits::deallocate(__new_alloc, __tmp, __xlen);
		      throw;
		    }
		  this->_M_impl._M_start = __tmp;
		  this->_M_impl._M_finish = __tmp + __xlen;
		  this->_M_impl._M_end_of_storage = __tmp + __xlen;
		  return *this;
		}
	      _Prop_traits::_S_on_copy(_M_get_Tp_allocator(),
				       __x._M_get_Tp_allocator());
	    }
	  if (__xlen > capacity())
	    {
	      pointer __tmp = _M_allocate_and_copy(__xlen, __x.begin(),
						   __x.end());
	      detail::container::__vector_destroy(this->_M_impl._M_start, this->_M_impl._M_finish,
			    _M_get_Tp_allocator());
	      _M_deallocate(this->_M_impl._M_start,
			    this->_M_impl._M_end_of_storage
			    - this->_M_impl._M_start);
	      this->_M_impl._M_start = __tmp;
	      this->_M_impl._M_end_of_storage = this->_M_impl._M_start + __xlen;
	    }
	  else if (size() >= __xlen)
	    {
	      detail::container::__vector_destroy(cxx14::copy(__x.begin(), __x.end(), begin()),
			    end(), _M_get_Tp_allocator());
	    }
	  else
	    {
	      cxx14::copy(__x._M_impl._M_start, __x._M_impl._M_start + size(),
			this->_M_impl._M_start);
	      detail::container::__uninitialized_copy_a(__x._M_impl._M_start + size(),
					  __x._M_impl._M_finish,
					  this->_M_impl._M_finish,
					  _M_get_Tp_allocator());
	    }
	  this->_M_impl._M_finish = this->_M_impl._M_start + __xlen;
	}
      return *this;
    }

  template<typename _Tp, typename _Alloc>
    void
    vector<_Tp, _Alloc>::
    _M_fill_assign(::std::size_t __n, const value_type& __val)
    {
      if (__n > capacity())
	{
	  vector __tmp(__n, __val, _M_get_Tp_allocator());
	  __tmp._M_impl._M_swap_data(this->_M_impl);
	}
      else if (__n > size())
	{
	  cxx14::fill(begin(), end(), __val);
	  this->_M_impl._M_finish =
	    detail::container::__uninitialized_fill_n_a(this->_M_impl._M_finish,
					  __n - size(), __val,
					  _M_get_Tp_allocator());
	}
      else
        _M_erase_at_end(cxx14::fill_n(this->_M_impl._M_start, __n, __val));
    }

  template<typename _Tp, typename _Alloc>
    template<typename _InputIterator>
      void
      vector<_Tp, _Alloc>::
      _M_assign_aux(_InputIterator __first, _InputIterator __last,
		    cxx14::input_iterator_tag)
      {
	pointer __cur(this->_M_impl._M_start);
	for (; __first != __last && __cur != this->_M_impl._M_finish;
	     ++__cur, ++__first)
	  *__cur = *__first;
	if (__first == __last)
	  _M_erase_at_end(__cur);
	else
	  insert(end(), __first, __last);
      }

  template<typename _Tp, typename _Alloc>
    template<typename _ForwardIterator>
      void
      vector<_Tp, _Alloc>::
      _M_assign_aux(_ForwardIterator __first, _ForwardIterator __last,
		    cxx14::forward_iterator_tag)
      {
	const size_type __len = cxx14::distance(__first, __last);

	if (__len > capacity())
	  {
	    pointer __tmp(_M_allocate_and_copy(__len, __first, __last));
	    detail::container::__vector_destroy(this->_M_impl._M_start, this->_M_impl._M_finish,
			  _M_get_Tp_allocator());
	    _M_deallocate(this->_M_impl._M_start,
			  this->_M_impl._M_end_of_storage
			  - this->_M_impl._M_start);
	    this->_M_impl._M_start = __tmp;
	    this->_M_impl._M_finish = this->_M_impl._M_start + __len;
	    this->_M_impl._M_end_of_storage = this->_M_impl._M_finish;
	  }
	else if (size() >= __len)
	  _M_erase_at_end(cxx14::copy(__first, __last, this->_M_impl._M_start));
	else
	  {
	    _ForwardIterator __mid = __first;
	    cxx14::advance(__mid, size());
	    cxx14::copy(__first, __mid, this->_M_impl._M_start);
	    this->_M_impl._M_finish =
	      detail::container::__uninitialized_copy_a(__mid, __last,
					  this->_M_impl._M_finish,
					  _M_get_Tp_allocator());
	  }
      }

  template<typename _Tp, typename _Alloc>
    template<typename _Arg>
      void
      vector<_Tp, _Alloc>::
      _M_realloc_insert(iterator __position, const _Arg& __arg)
      {
	const size_type __len =
	  _M_check_len(size_type(1), "vector::_M_insert_aux");
	const size_type __elems_before = __position - begin();
	pointer __new_start(this->_M_allocate(__len));
	pointer __new_finish(__new_start);
	try
	  {
	    detail::container::__vector_construct_arg<_Tp_alloc_type>(
		this->_M_impl, __new_start + __elems_before, __arg);
	    __new_finish = pointer();

	    __new_finish
	      = detail::container::__uninitialized_move_if_noexcept_a
	      (this->_M_impl._M_start, __position.base(),
	       __new_start, _M_get_Tp_allocator());

	    ++__new_finish;

	    __new_finish
	      = detail::container::__uninitialized_move_if_noexcept_a
	      (__position.base(), this->_M_impl._M_finish,
	       __new_finish, _M_get_Tp_allocator());
	  }
	catch(...)
	  {
	    if (!__new_finish)
	      _Alloc_traits::destroy(this->_M_impl,
				     __new_start + __elems_before);
	    else
	      detail::container::__vector_destroy(__new_start, __new_finish, _M_get_Tp_allocator());
	    _M_deallocate(__new_start, __len);
	    throw;
	  }
	detail::container::__vector_destroy(this->_M_impl._M_start, this->_M_impl._M_finish,
					    _M_get_Tp_allocator());
	_M_deallocate(this->_M_impl._M_start,
		      this->_M_impl._M_end_of_storage
		      - this->_M_impl._M_start);
	this->_M_impl._M_start = __new_start;
	this->_M_impl._M_finish = __new_finish;
	this->_M_impl._M_end_of_storage = __new_start + __len;
      }

  template<typename _Tp, typename _Alloc>
    void
    vector<_Tp, _Alloc>::
    _M_insert_aux_grow_one()
    {
      _Alloc_traits::construct(this->_M_impl, this->_M_impl._M_finish,
			       cxx14::move_if_noexcept(
				 *(this->_M_impl._M_finish - 1)));
      ++this->_M_impl._M_finish;
    }

  template<typename _Tp, typename _Alloc>
    void
    vector<_Tp, _Alloc>::
    _M_insert_aux_shift_right(iterator __position)
    {
      pointer __last = this->_M_impl._M_finish - 2;
      pointer __result = this->_M_impl._M_finish - 1;
      while (__last != __position.base())
	{
	  --__last;
	  --__result;
	  detail::container::__vector_assign_arg(
	      *__result, cxx14::move_if_noexcept(*__last));
	}
    }

  template<typename _Tp, typename _Alloc>
    void
    vector<_Tp, _Alloc>::
    _M_insert_aux(iterator __position, const _Tp& __x)
    {
      if (this->_M_impl._M_finish != this->_M_impl._M_end_of_storage)
	{
	  _Tp __x_copy = __x;
	  _M_insert_aux_grow_one();
	  _M_insert_aux_shift_right(__position);
	  *__position = __x_copy;
	}
      else
	_M_realloc_insert(__position, __x);
    }

  template<typename _Tp, typename _Alloc>
    void
    vector<_Tp, _Alloc>::
    _M_fill_insert(iterator __position, size_type __n, const value_type& __x)
    {
      if (__n != 0)
	{
	  if (size_type(this->_M_impl._M_end_of_storage
			- this->_M_impl._M_finish) >= __n)
	    {
	      value_type __x_copy = __x;
	      const size_type __elems_after = end() - __position;
	      pointer __old_finish(this->_M_impl._M_finish);
	      if (__elems_after > __n)
		{
		  detail::container::__vector_uninitialized_move_a(this->_M_impl._M_finish - __n,
					      this->_M_impl._M_finish,
					      this->_M_impl._M_finish,
					      _M_get_Tp_allocator());
		  this->_M_impl._M_finish += __n;
		  cxx14::copy_backward(__position.base(),
					  __old_finish - __n, __old_finish);
		  cxx14::fill(__position.base(), __position.base() + __n,
			    __x_copy);
		}
	      else
		{
		  this->_M_impl._M_finish =
		    detail::container::__uninitialized_fill_n_a(this->_M_impl._M_finish,
						  __n - __elems_after,
						  __x_copy,
						  _M_get_Tp_allocator());
		  detail::container::__vector_uninitialized_move_a(__position.base(), __old_finish,
					      this->_M_impl._M_finish,
					      _M_get_Tp_allocator());
		  this->_M_impl._M_finish += __elems_after;
		  cxx14::fill(__position.base(), __old_finish, __x_copy);
		}
	    }
	  else
	    {
	      const size_type __len =
		_M_check_len(__n, "vector::_M_fill_insert");
	      const size_type __elems_before = __position - begin();
	      pointer __new_start(this->_M_allocate(__len));
	      pointer __new_finish(__new_start);
	      try
		{
		  detail::container::__uninitialized_fill_n_a(__new_start + __elems_before,
						__n, __x,
						_M_get_Tp_allocator());
		  __new_finish = pointer();

		  __new_finish
		    = detail::container::__uninitialized_move_if_noexcept_a
		    (this->_M_impl._M_start, __position.base(),
		     __new_start, _M_get_Tp_allocator());

		  __new_finish += __n;

		  __new_finish
		    = detail::container::__uninitialized_move_if_noexcept_a
		    (__position.base(), this->_M_impl._M_finish,
		     __new_finish, _M_get_Tp_allocator());
		}
	      catch(...)
		{
		  if (!__new_finish)
		    detail::container::__vector_destroy(__new_start + __elems_before,
				  __new_start + __elems_before + __n,
				  _M_get_Tp_allocator());
		  else
		    detail::container::__vector_destroy(__new_start, __new_finish,
				  _M_get_Tp_allocator());
		  _M_deallocate(__new_start, __len);
		  throw;
		}
	      detail::container::__vector_destroy(this->_M_impl._M_start, this->_M_impl._M_finish,
			    _M_get_Tp_allocator());
	      _M_deallocate(this->_M_impl._M_start,
			    this->_M_impl._M_end_of_storage
			    - this->_M_impl._M_start);
	      this->_M_impl._M_start = __new_start;
	      this->_M_impl._M_finish = __new_finish;
	      this->_M_impl._M_end_of_storage = __new_start + __len;
	    }
	}
    }

  template<typename _Tp, typename _Alloc>
    void
    vector<_Tp, _Alloc>::
    _M_default_append(size_type __n)
    {
      if (__n != 0)
	{
	  if (size_type(this->_M_impl._M_end_of_storage
			- this->_M_impl._M_finish) >= __n)
	    {
	      this->_M_impl._M_finish =
		detail::container::__uninitialized_default_n_a(this->_M_impl._M_finish,
						 __n, _M_get_Tp_allocator());
	    }
	  else
	    {
	      const size_type __len =
		_M_check_len(__n, "vector::_M_default_append");
	      pointer __new_start(this->_M_allocate(__len));
	      pointer __new_finish(__new_start);
	      try
		{
		  __new_finish
		    = detail::container::__uninitialized_move_if_noexcept_a
		    (this->_M_impl._M_start, this->_M_impl._M_finish,
		     __new_start, _M_get_Tp_allocator());
		  __new_finish =
		    detail::container::__uninitialized_default_n_a(__new_finish, __n,
						     _M_get_Tp_allocator());
		}
	      catch(...)
		{
		  detail::container::__vector_destroy(__new_start, __new_finish,
				_M_get_Tp_allocator());
		  _M_deallocate(__new_start, __len);
		  throw;
		}
	      detail::container::__vector_destroy(this->_M_impl._M_start, this->_M_impl._M_finish,
			    _M_get_Tp_allocator());
	      _M_deallocate(this->_M_impl._M_start,
			    this->_M_impl._M_end_of_storage
			    - this->_M_impl._M_start);
	      this->_M_impl._M_start = __new_start;
	      this->_M_impl._M_finish = __new_finish;
	      this->_M_impl._M_end_of_storage = __new_start + __len;
	    }
	}
    }

  template<typename _Tp, typename _Alloc>
    bool
    vector<_Tp, _Alloc>::
    _M_shrink_to_fit()
    {
      if (capacity() == size())
	return false;
      return detail::container::__vector_shrink_to_fit(*this);
    }

  template<typename _Tp, typename _Alloc>
    template<typename _InputIterator>
      void
      vector<_Tp, _Alloc>::
      _M_range_insert(iterator __pos, _InputIterator __first,
		      _InputIterator __last, cxx14::input_iterator_tag)
      {
	for (; __first != __last; ++__first)
	  {
	    __pos = insert(__pos, *__first);
	    ++__pos;
	  }
      }

  template<typename _Tp, typename _Alloc>
    template<typename _ForwardIterator>
      void
      vector<_Tp, _Alloc>::
      _M_range_insert(iterator __position, _ForwardIterator __first,
		      _ForwardIterator __last, cxx14::forward_iterator_tag)
      {
	if (__first != __last)
	  {
	    const size_type __n = cxx14::distance(__first, __last);
	    if (size_type(this->_M_impl._M_end_of_storage
			  - this->_M_impl._M_finish) >= __n)
	      {
		const size_type __elems_after = end() - __position;
		pointer __old_finish(this->_M_impl._M_finish);
		if (__elems_after > __n)
		  {
		    detail::container::__vector_uninitialized_move_a(this->_M_impl._M_finish - __n,
						this->_M_impl._M_finish,
						this->_M_impl._M_finish,
						_M_get_Tp_allocator());
		    this->_M_impl._M_finish += __n;
		    cxx14::copy_backward(__position.base(),
					    __old_finish - __n, __old_finish);
		    cxx14::copy(__first, __last, __position);
		  }
		else
		  {
		    _ForwardIterator __mid = __first;
		    cxx14::advance(__mid, __elems_after);
		    detail::container::__uninitialized_copy_a(__mid, __last,
						this->_M_impl._M_finish,
						_M_get_Tp_allocator());
		    this->_M_impl._M_finish += __n - __elems_after;
		    detail::container::__vector_uninitialized_move_a(__position.base(),
						__old_finish,
						this->_M_impl._M_finish,
						_M_get_Tp_allocator());
		    this->_M_impl._M_finish += __elems_after;
		    cxx14::copy(__first, __mid, __position);
		  }
	      }
	    else
	      {
		const size_type __len =
		  _M_check_len(__n, "vector::_M_range_insert");
		pointer __new_start(this->_M_allocate(__len));
		pointer __new_finish(__new_start);
		try
		  {
		    __new_finish
		      = detail::container::__uninitialized_move_if_noexcept_a
		      (this->_M_impl._M_start, __position.base(),
		       __new_start, _M_get_Tp_allocator());
		    __new_finish
		      = detail::container::__uninitialized_copy_a(__first, __last,
						    __new_finish,
						    _M_get_Tp_allocator());
		    __new_finish
		      = detail::container::__uninitialized_move_if_noexcept_a
		      (__position.base(), this->_M_impl._M_finish,
		       __new_finish, _M_get_Tp_allocator());
		  }
		catch(...)
		  {
		    detail::container::__vector_destroy(__new_start, __new_finish,
				  _M_get_Tp_allocator());
		    _M_deallocate(__new_start, __len);
		    throw;
		  }
		detail::container::__vector_destroy(this->_M_impl._M_start, this->_M_impl._M_finish,
			      _M_get_Tp_allocator());
		_M_deallocate(this->_M_impl._M_start,
			      this->_M_impl._M_end_of_storage
			      - this->_M_impl._M_start);
		this->_M_impl._M_start = __new_start;
		this->_M_impl._M_finish = __new_finish;
		this->_M_impl._M_end_of_storage = __new_start + __len;
	      }
	  }
      }

  template<typename _Alloc>
    void
    vector<bool, _Alloc>::
    _M_reallocate(size_type __n)
    {
      _Bit_pointer __q = this->_M_allocate(__n);
      iterator __start(cxx14::addressof(*__q), 0);
      this->_M_impl._M_finish = _M_copy_aligned(begin(), end(), __start);
      this->_M_deallocate();
      this->_M_impl._M_start = __start;
      this->_M_impl._M_end_of_storage = __q + _S_nword(__n);
    }

  template<typename _Alloc>
    void
    vector<bool, _Alloc>::
    _M_fill_insert(iterator __position, size_type __n, bool __x)
    {
      if (__n == 0)
	return;
      if (capacity() - size() >= __n)
	{
	  cxx14::copy_backward(__position, end(),
			     this->_M_impl._M_finish + difference_type(__n));
	  cxx14::fill(__position, __position + difference_type(__n), __x);
	  this->_M_impl._M_finish += difference_type(__n);
	}
      else
	{
	  const size_type __len =
	    _M_check_len(__n, "vector<bool>::_M_fill_insert");
	  _Bit_pointer __q = this->_M_allocate(__len);
	  iterator __start(cxx14::addressof(*__q), 0);
	  iterator __i = _M_copy_aligned(begin(), __position, __start);
	  cxx14::fill(__i, __i + difference_type(__n), __x);
	  this->_M_impl._M_finish = cxx14::copy(__position, end(),
					      __i + difference_type(__n));
	  this->_M_deallocate();
	  this->_M_impl._M_end_of_storage = __q + _S_nword(__len);
	  this->_M_impl._M_start = __start;
	}
    }

  template<typename _Alloc>
    template<typename _ForwardIterator>
      void
      vector<bool, _Alloc>::
      _M_insert_range(iterator __position, _ForwardIterator __first,
		      _ForwardIterator __last, cxx14::forward_iterator_tag)
      {
	if (__first != __last)
	  {
	    size_type __n = cxx14::distance(__first, __last);
	    if (capacity() - size() >= __n)
	      {
		cxx14::copy_backward(__position, end(),
				   this->_M_impl._M_finish
				   + difference_type(__n));
		cxx14::copy(__first, __last, __position);
		this->_M_impl._M_finish += difference_type(__n);
	      }
	    else
	      {
		const size_type __len =
		  _M_check_len(__n, "vector<bool>::_M_insert_range");
		_Bit_pointer __q = this->_M_allocate(__len);
		iterator __start(cxx14::addressof(*__q), 0);
		iterator __i = _M_copy_aligned(begin(), __position, __start);
		__i = cxx14::copy(__first, __last, __i);
		this->_M_impl._M_finish = cxx14::copy(__position, end(), __i);
		this->_M_deallocate();
		this->_M_impl._M_end_of_storage = __q + _S_nword(__len);
		this->_M_impl._M_start = __start;
	      }
	  }
      }

  template<typename _Alloc>
    void
    vector<bool, _Alloc>::
    _M_insert_aux(iterator __position, bool __x)
    {
      if (this->_M_impl._M_finish._M_p != this->_M_impl._M_end_addr())
	{
	  cxx14::copy_backward(__position, this->_M_impl._M_finish,
			     this->_M_impl._M_finish + 1);
	  *__position = __x;
	  ++this->_M_impl._M_finish;
	}
      else
	{
	  const size_type __len =
	    _M_check_len(size_type(1), "vector<bool>::_M_insert_aux");
	  _Bit_pointer __q = this->_M_allocate(__len);
	  iterator __start(cxx14::addressof(*__q), 0);
	  iterator __i = _M_copy_aligned(begin(), __position, __start);
	  *__i++ = __x;
	  this->_M_impl._M_finish = cxx14::copy(__position, end(), __i);
	  this->_M_deallocate();
	  this->_M_impl._M_end_of_storage = __q + _S_nword(__len);
	  this->_M_impl._M_start = __start;
	}
    }

  template<typename _Alloc>
    typename vector<bool, _Alloc>::iterator
    vector<bool, _Alloc>::
    _M_erase(iterator __position)
    {
      if (__position + 1 != end())
        cxx14::copy(__position + 1, end(), __position);
      --this->_M_impl._M_finish;
      return __position;
    }

  template<typename _Alloc>
    typename vector<bool, _Alloc>::iterator
    vector<bool, _Alloc>::
    _M_erase(iterator __first, iterator __last)
    {
      if (__first != __last)
	_M_erase_at_end(cxx14::copy(__last, end(), __first));
      return __first;
    }

  template<typename _Alloc>
    bool
    vector<bool, _Alloc>::
    _M_shrink_to_fit()
    {
      if (capacity() - size() < int(_S_word_bit))
	return false;
      try
	{
	  _M_reallocate(size());
	  return true;
	}
      catch(...)
	{ return false; }
    }

  template<typename _Tp, typename _Alloc>
    template<typename _Arg>
      void
      vector<_Tp, _Alloc>::
      _M_insert_aux_arg(iterator __position, const _Arg& __arg)
      {
	if (this->_M_impl._M_finish != this->_M_impl._M_end_of_storage)
	  _M_insert_aux_arg_spare(
	      __position, __arg,
	      cxx14::integral_constant<
		  bool,
		  detail::container::
		      __vector_insert_arg_needs_temp<_Tp, _Arg>::value>());
	else
	  _M_realloc_insert(__position, __arg);
      }

  template<typename _Tp, typename _Alloc>
    template<typename _Arg>
      void
      vector<_Tp, _Alloc>::
      _M_insert_aux_arg_spare(iterator __position, const _Arg& __arg,
			      cxx14::false_type)
      {
	_M_insert_aux_grow_one();
	_M_insert_aux_shift_right(__position);
	detail::container::__vector_assign_arg(*__position, __arg);
      }

  template<typename _Tp, typename _Alloc>
    template<typename _Arg>
      void
      vector<_Tp, _Alloc>::
      _M_insert_aux_arg_spare(iterator __position, const _Arg& __arg,
			      cxx14::true_type)
      {
	cxx14::move_detail::aligned_buffer<_Tp> __buf;
	_Tp* __tmp = __buf._M_ptr();
	detail::container::__vector_construct_arg<_Tp_alloc_type>(
	    this->_M_impl, __tmp, __arg);
	try
	  {
	    _M_insert_aux_grow_one();
	    _M_insert_aux_shift_right(__position);
	    detail::container::__vector_assign_arg(
		*__position, cxx14::tag<_Tp>(*__tmp));
	  }
	catch(...)
	  {
	    _Alloc_traits::destroy(this->_M_impl, __tmp);
	    throw;
	  }
	_Alloc_traits::destroy(this->_M_impl, __tmp);
      }

  template<typename _Tp, typename _Alloc>
    typename vector<_Tp, _Alloc>::iterator
    vector<_Tp, _Alloc>::
    insert(const_iterator __position, const cxx14::tag<value_type>& __x)
    {
      const size_type __n = __position - cbegin();
      if (this->_M_impl._M_finish != this->_M_impl._M_end_of_storage
	  && __position == end())
	{
	  detail::container::__vector_construct_tag<_Tp_alloc_type>(
	      this->_M_impl, this->_M_impl._M_finish, __x);
	  ++this->_M_impl._M_finish;
	}
      else
	_M_insert_aux_arg(__position._M_const_cast(), __x);
      return iterator(this->_M_impl._M_start + __n);
    }

  template<typename _Tp, typename _Alloc>
    template<typename _Ctor>
      void
      vector<_Tp, _Alloc>::
      _M_emplace_back_aux_ctor(const _Ctor& __ctor)
      {
	const size_type __len =
	  _M_check_len(size_type(1), "vector::_M_emplace_back_aux");
	pointer __new_start(this->_M_allocate(__len));
	pointer __new_finish(__new_start);
	try
	  {
	    __ctor(__new_start + size());
	    __new_finish = pointer();

	    __new_finish
	      = detail::container::__uninitialized_move_if_noexcept_a
	      (this->_M_impl._M_start, this->_M_impl._M_finish,
	       __new_start, _M_get_Tp_allocator());

	    ++__new_finish;
	  }
	catch (...)
	  {
	    if (!__new_finish)
	      _Alloc_traits::destroy(this->_M_impl, __new_start + size());
	    else
	      detail::container::__vector_destroy(__new_start, __new_finish,
					  _M_get_Tp_allocator());
	    _M_deallocate(__new_start, __len);
	    throw;
	  }
	detail::container::__vector_destroy(this->_M_impl._M_start,
				    this->_M_impl._M_finish,
				    _M_get_Tp_allocator());
	_M_deallocate(this->_M_impl._M_start,
		      this->_M_impl._M_end_of_storage
		      - this->_M_impl._M_start);
	this->_M_impl._M_start = __new_start;
	this->_M_impl._M_finish = __new_finish;
	this->_M_impl._M_end_of_storage = __new_start + __len;
      }

  template<typename _Alloc>
    struct hash< vector<bool, _Alloc> >
    : public detail::container::__hash_base< ::std::size_t, vector<bool, _Alloc> >
    {
      ::std::size_t
      operator()(const vector<bool, _Alloc>& __b) const CXX14_DETAIL_NOEXCEPT;
    };

  template<typename _Alloc>
    ::std::size_t
    hash< vector<bool, _Alloc> >::
    operator()(const vector<bool, _Alloc>& __b) const CXX14_DETAIL_NOEXCEPT
    {
      ::std::size_t __hash = 0;
      const ::std::size_t __words = __b.size() / _S_word_bit;
      if (__words)
	{
	  const ::std::size_t __clength = __words * sizeof(_Bit_type);
	  __hash = detail::container::_Hash_impl::hash(__b._M_impl._M_start._M_p,
						       __clength);
	}

      const ::std::size_t __extrabits = __b.size() % _S_word_bit;
      if (__extrabits)
	{
	  _Bit_type __hiword = *__b._M_impl._M_finish._M_p;
	  __hiword &= ~((~static_cast<_Bit_type>(0)) << __extrabits);

	  const ::std::size_t __clength
	    = (__extrabits + CHAR_BIT - 1) / CHAR_BIT;
	  if (__words)
	    __hash = detail::container::_Hash_impl::hash(&__hiword, __clength,
							 __hash);
	  else
	    __hash = detail::container::_Hash_impl::hash(&__hiword, __clength);
	}

      return __hash;
    }

}

CXX14_DIAGNOSTIC_POP_MSVC()
#endif
