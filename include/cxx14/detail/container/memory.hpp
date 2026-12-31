// 版权与许可 —— 本文件改造自 GCC 6.4 libstdc++ <bits/stl_construct.h>（third_party 只读参考），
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

#ifndef CXX14_CONTAINER_MEMORY_HPP
#define CXX14_CONTAINER_MEMORY_HPP 1

#include <cstddef>
#include <new>

#include <cxx14/detail/iterator/addressof.hpp>
#include <cxx14/detail/container/allocator.hpp>
#include <cxx14/detail/container/allocated_ptr.hpp>
#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/variadic/variadic.hpp>
#include <cxx14/detail/container/iterator.hpp>

namespace cxx14
{

namespace detail
{
namespace container
{

template <typename _T1>
inline void
_Construct(_T1 *__p)
{
	::new (static_cast<void *>(__p)) _T1();
}

template <typename _T1, typename _T2>
inline void
_Construct(_T1 *__p, const _T2 &__cxx14_value)
{
	::new (static_cast<void *>(__p)) _T1(__cxx14_value);
}

template <typename _T1, typename _T2, typename _T3>
inline void
_Construct(_T1 *__p, const _T2 &__v1, const _T3 &__v2)
{
	::new (static_cast<void *>(__p)) _T1(__v1, __v2);
}

template <typename _Tp>
inline void
_Destroy(_Tp *__pointer)
{
	__pointer->~_Tp();
}

}
}

template <typename _ForwardIterator>
inline void
destroy(_ForwardIterator __first, _ForwardIterator __last)
{
	for (; __first != __last; ++__first)
		detail::container::_Destroy(cxx14::addressof(*__first));
}

template <typename _ForwardIterator, typename _Size>
inline _ForwardIterator
destroy_n(_ForwardIterator __first, _Size __n)
{
	for (; __n > 0; --__n, ++__first)
		detail::container::_Destroy(cxx14::addressof(*__first));
	return __first;
}

template <typename _InputIterator, typename _ForwardIterator>
_ForwardIterator
uninitialized_copy(_InputIterator __first, _InputIterator __last,
				   _ForwardIterator __result)
{
	typedef typename iterator_traits<_ForwardIterator>::value_type _ValueType;
	_ForwardIterator __cur = __result;
	try
	{
		for (; __first != __last; ++__first, ++__cur)
			::new (static_cast<void *>(cxx14::addressof(*__cur)))
				_ValueType(*__first);
		return __cur;
	}
	catch (...)
	{
		cxx14::destroy(__result, __cur);
		throw;
	}
}

template <typename _InputIterator, typename _Size, typename _ForwardIterator>
_ForwardIterator
uninitialized_copy_n(_InputIterator __first, _Size __n,
					 _ForwardIterator __result)
{
	typedef typename iterator_traits<_ForwardIterator>::value_type _ValueType;
	_ForwardIterator __cur = __result;
	try
	{
		for (; __n > 0; --__n, ++__first, ++__cur)
			::new (static_cast<void *>(cxx14::addressof(*__cur)))
				_ValueType(*__first);
		return __cur;
	}
	catch (...)
	{
		cxx14::destroy(__result, __cur);
		throw;
	}
}

template <typename _ForwardIterator, typename _Tp>
void
uninitialized_fill(_ForwardIterator __first, _ForwardIterator __last,
				   const _Tp &__x)
{
	typedef typename iterator_traits<_ForwardIterator>::value_type _ValueType;
	_ForwardIterator __cur = __first;
	try
	{
		for (; __cur != __last; ++__cur)
			::new (static_cast<void *>(cxx14::addressof(*__cur)))
				_ValueType(__x);
	}
	catch (...)
	{
		cxx14::destroy(__first, __cur);
		throw;
	}
}

template <typename _ForwardIterator, typename _Size, typename _Tp>
_ForwardIterator
uninitialized_fill_n(_ForwardIterator __first, _Size __n, const _Tp &__x)
{
	typedef typename iterator_traits<_ForwardIterator>::value_type _ValueType;
	_ForwardIterator __cur = __first;
	try
	{
		for (; __n > 0; --__n, ++__cur)
			::new (static_cast<void *>(cxx14::addressof(*__cur)))
				_ValueType(__x);
		return __cur;
	}
	catch (...)
	{
		cxx14::destroy(__first, __cur);
		throw;
	}
}

template <typename _ForwardIterator, typename _Size>
_ForwardIterator
uninitialized_default_n(_ForwardIterator __first, _Size __n)
{
	typedef typename iterator_traits<_ForwardIterator>::value_type _ValueType;
	_ForwardIterator __cur = __first;
	try
	{
		for (; __n > 0; --__n, ++__cur)
			::new (static_cast<void *>(cxx14::addressof(*__cur))) _ValueType();
		return __cur;
	}
	catch (...)
	{
		cxx14::destroy(__first, __cur);
		throw;
	}
}

namespace detail
{
namespace container
{

template <typename _InputIterator, typename _ForwardIterator, typename _Alloc>
_ForwardIterator
__uninitialized_copy_a(_InputIterator __first, _InputIterator __last,
					   _ForwardIterator __result, _Alloc &__alloc)
{
	_ForwardIterator __cur = __result;
	try
	{
		for (; __first != __last; ++__first, ++__cur)
			allocator_traits<_Alloc>::construct(__alloc,
												cxx14::addressof(*__cur),
												*__first);
		return __cur;
	}
	catch (...)
	{
		for (_ForwardIterator __i = __result; __i != __cur; ++__i)
			allocator_traits<_Alloc>::destroy(__alloc,
											  cxx14::addressof(*__i));
		throw;
	}
}

template <typename _ForwardIterator, typename _Size, typename _Alloc>
_ForwardIterator
__uninitialized_default_n_a(_ForwardIterator __first, _Size __n,
							_Alloc &__alloc)
{
	_ForwardIterator __cur = __first;
	try
	{
		for (; __n > 0; --__n, ++__cur)
			allocator_traits<_Alloc>::construct(__alloc,
												cxx14::addressof(*__cur));
		return __cur;
	}
	catch (...)
	{
		for (_ForwardIterator __i = __first; __i != __cur; ++__i)
			allocator_traits<_Alloc>::destroy(__alloc,
											  cxx14::addressof(*__i));
		throw;
	}
}

template <typename _ForwardIterator, typename _Size, typename _Tp,
		  typename _Alloc>
_ForwardIterator
__uninitialized_fill_n_a(_ForwardIterator __first, _Size __n, const _Tp &__x,
						 _Alloc &__alloc)
{
	_ForwardIterator __cur = __first;
	try
	{
		for (; __n > 0; --__n, ++__cur)
			allocator_traits<_Alloc>::construct(__alloc,
												cxx14::addressof(*__cur),
												__x);
		return __cur;
	}
	catch (...)
	{
		for (_ForwardIterator __i = __first; __i != __cur; ++__i)
			allocator_traits<_Alloc>::destroy(__alloc,
											  cxx14::addressof(*__i));
		throw;
	}
}

}
}

}

#endif
