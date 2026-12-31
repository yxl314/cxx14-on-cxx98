// 版权与许可 —— 本文件改造自 GCC 6.4 libstdc++ <bits/stl_algobase.h>（third_party 只读参考），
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

#ifndef CXX14_CONTAINER_ALGORITHM_HPP
#define CXX14_CONTAINER_ALGORITHM_HPP 1

#include <cxx14/detail/container/iterator.hpp>
#include <cxx14/detail/container/pair.hpp>
#include <cxx14/detail/container/functional.hpp>
#include <cxx14/move/move.hpp>
CXX14_DIAGNOSTIC_PUSH_MSVC()
CXX14_DIAGNOSTIC_IGNORE_MSVC(4702)
CXX14_DIAGNOSTIC_IGNORE_MSVC(4244)
CXX14_DIAGNOSTIC_IGNORE_MSVC(4121)
CXX14_DIAGNOSTIC_IGNORE_MSVC(4290)

namespace cxx14
{

struct __less_hetero
{
	template<typename _Tp1, typename _Tp2>
	bool operator()(const _Tp1 &__a, const _Tp2 &__b) const
	{ return __a < __b; }
};

template <typename _Reference>
struct __is_proxy_reference
  : cxx14::integral_constant<bool,
      !cxx14::is_reference<_Reference>::value> {};

template <typename _Tp>
inline void
__move_assign(_Tp &__dst, _Tp &__src)
{
	if (::cxx14::addressof(__dst) != ::cxx14::addressof(__src))
		__dst = cxx14::move_if_noexcept(__src);
}

template <typename _Tp, typename _Up>
inline typename cxx14::enable_if<
	!cxx14::is_reference<_Tp>::value, void>::type
__move_assign(const _Tp &__dst, const _Up &__src)
{ const_cast<_Tp &>(__dst) = __src; }

template <typename _Tp>
inline void
__construct_move(_Tp *__p, _Tp &__src)
{ ::new (static_cast<void *>(__p)) _Tp(cxx14::move_if_noexcept(__src)); }

template <typename _Tp, typename _Up>
inline typename cxx14::enable_if<
	!cxx14::is_reference<_Up>::value, void>::type
__construct_move(_Tp *__p, const _Up &__src)
{ ::new (static_cast<void *>(__p)) _Tp(__src); }

template <typename _Iterator, bool _IsProxy>
struct __move_value_result;

template <typename _Iterator>
struct __move_value_result<_Iterator, true>
{ typedef typename iterator_traits<_Iterator>::reference type; };

template <typename _Iterator>
struct __move_value_result<_Iterator, false>
{
	typedef typename iterator_traits<_Iterator>::value_type _ValueType;
	typedef typename cxx14::conditional<
		move_traits<_ValueType>::nothrow_move != 0,
		cxx14::tag<_ValueType>, const _ValueType &>::type type;
};

template <typename _Iterator>
inline typename iterator_traits<_Iterator>::reference
__move_value_impl(_Iterator __it, cxx14::true_type)
{ return *__it; }

template <typename _Iterator>
inline typename __move_value_result<_Iterator, false>::type
__move_value_impl(_Iterator __it, cxx14::false_type)
{ return cxx14::move_if_noexcept(*__it); }

template <typename _Iterator>
inline typename __move_value_result<
	_Iterator,
	__is_proxy_reference<
		typename iterator_traits<_Iterator>::reference>::value>::type
__move_value(_Iterator __it)
{
	return cxx14::__move_value_impl(__it,
		__is_proxy_reference<
			typename iterator_traits<_Iterator>::reference>());
}

template <typename _InputIterator, typename _OutputIterator>
_OutputIterator
__move(_InputIterator __first, _InputIterator __last, _OutputIterator __result)
{
	for (; __first != __last; ++__first, ++__result)
		cxx14::__move_assign(*__result, *__first);
	return __result;
}

template <typename _BidirectionalIterator1, typename _BidirectionalIterator2>
_BidirectionalIterator2
__move_backward(_BidirectionalIterator1 __first, _BidirectionalIterator1 __last,
				_BidirectionalIterator2 __result)
{
	while (__first != __last)
	{
		--__last;
		--__result;
		cxx14::__move_assign(*__result, *__last);
	}
	return __result;
}

template <typename _ForwardIterator1, typename _ForwardIterator2>
inline void
__iter_swap_impl(_ForwardIterator1 __a, _ForwardIterator2 __b,
	cxx14::false_type)
{
	typedef typename iterator_traits<_ForwardIterator1>::value_type _ValueType;
	_ValueType __tmp(cxx14::move_if_noexcept(*__a));
	cxx14::__move_assign(*__a, *__b);
	cxx14::__move_assign(*__b, __tmp);
}

template <typename _ForwardIterator1, typename _ForwardIterator2>
inline void
__iter_swap_impl(_ForwardIterator1 __a, _ForwardIterator2 __b,
	cxx14::true_type)
{
	typedef typename iterator_traits<_ForwardIterator1>::value_type _ValueType;
	_ValueType __tmp = *__a;
	*__a = *__b;
	*__b = __tmp;
}

template <typename _ForwardIterator1, typename _ForwardIterator2>
inline void
iter_swap(_ForwardIterator1 __a, _ForwardIterator2 __b)
{
	typedef cxx14::integral_constant<bool,
		__is_proxy_reference<
			typename iterator_traits<_ForwardIterator1>::reference>::value
		|| __is_proxy_reference<
			typename iterator_traits<_ForwardIterator2>::reference>::value>
		_IsProxy;
	cxx14::__iter_swap_impl(__a, __b, _IsProxy());
}

template <typename _ForwardIterator1, typename _ForwardIterator2>
_ForwardIterator2
swap_ranges(_ForwardIterator1 __first1, _ForwardIterator1 __last1,
			_ForwardIterator2 __first2)
{
	for (; __first1 != __last1; ++__first1, ++__first2)
		cxx14::iter_swap(__first1, __first2);
	return __first2;
}

template <typename _InputIterator, typename _OutputIterator>
inline _OutputIterator
copy(_InputIterator __first, _InputIterator __last, _OutputIterator __result)
{
	for (; __first != __last; ++__first, ++__result)
		*__result = *__first;
	return __result;
}

template <typename _InputIterator, typename _Size, typename _OutputIterator>
inline _OutputIterator
copy_n(_InputIterator __first, _Size __n, _OutputIterator __result)
{
	for (; __n > 0; --__n, ++__first, ++__result)
		*__result = *__first;
	return __result;
}

template <typename _BidirectionalIterator1, typename _BidirectionalIterator2>
inline _BidirectionalIterator2
copy_backward(_BidirectionalIterator1 __first, _BidirectionalIterator1 __last,
			  _BidirectionalIterator2 __result)
{
	while (__first != __last)
		*--__result = *--__last;
	return __result;
}

template <typename _ForwardIterator, typename _Tp>
inline void
fill(_ForwardIterator __first, _ForwardIterator __last, const _Tp &__cxx14_value)
{
	for (; __first != __last; ++__first)
		*__first = __cxx14_value;
}

template <typename _OutputIterator, typename _Size, typename _Tp>
inline _OutputIterator
fill_n(_OutputIterator __first, _Size __n, const _Tp &__cxx14_value)
{
	for (; __n > 0; --__n, ++__first)
		*__first = __cxx14_value;
	return __first;
}

template <typename _II1, typename _II2>
inline bool
equal(_II1 __first1, _II1 __last1, _II2 __first2)
{
	for (; __first1 != __last1; ++__first1, ++__first2)
		if (!(*__first1 == *__first2))
			return false;
	return true;
}

template <typename _II1, typename _II2, typename _BinaryPredicate>
inline bool
equal(_II1 __first1, _II1 __last1, _II2 __first2,
	  _BinaryPredicate __binary_pred)
{
	for (; __first1 != __last1; ++__first1, ++__first2)
		if (!__binary_pred(*__first1, *__first2))
			return false;
	return true;
}

template <typename _II1, typename _II2>
inline bool
equal(_II1 __first1, _II1 __last1, _II2 __first2, _II2 __last2)
{
	for (; __first1 != __last1 && __first2 != __last2;
		 ++__first1, ++__first2)
		if (!(*__first1 == *__first2))
			return false;
	return __first1 == __last1 && __first2 == __last2;
}

template <typename _II1, typename _II2>
bool
lexicographical_compare(_II1 __first1, _II1 __last1, _II2 __first2,
						_II2 __last2)
{
	for (; __first1 != __last1 && __first2 != __last2;
		 ++__first1, ++__first2)
	{
		if (*__first1 < *__first2)
			return true;
		if (*__first2 < *__first1)
			return false;
	}
	return __first1 == __last1 && __first2 != __last2;
}

template <typename _II1, typename _II2, typename _Compare>
bool
lexicographical_compare(_II1 __first1, _II1 __last1, _II2 __first2,
						_II2 __last2, _Compare __comp)
{
	for (; __first1 != __last1 && __first2 != __last2;
		 ++__first1, ++__first2)
	{
		if (__comp(*__first1, *__first2))
			return true;
		if (__comp(*__first2, *__first1))
			return false;
	}
	return __first1 == __last1 && __first2 != __last2;
}

template <typename _Tp>
inline const _Tp &
(max)(const _Tp &__a, const _Tp &__b)
{
	return __a < __b ? __b : __a;
}

template <typename _Tp>
inline const _Tp &
(min)(const _Tp &__a, const _Tp &__b)
{
	return __b < __a ? __b : __a;
}

template <typename _Tp, typename _Compare>
inline const _Tp &
(max)(const _Tp &__a, const _Tp &__b, _Compare __comp)
{
	return __comp(__a, __b) ? __b : __a;
}

template <typename _Tp, typename _Compare>
inline const _Tp &
(min)(const _Tp &__a, const _Tp &__b, _Compare __comp)
{
	return __comp(__b, __a) ? __b : __a;
}

template <typename _InputIterator, typename _Tp>
inline _InputIterator
find(_InputIterator __first, _InputIterator __last, const _Tp &__val)
{
	for (; __first != __last; ++__first)
		if (*__first == __val)
			break;
	return __first;
}

template <typename _InputIterator, typename _Predicate>
inline _InputIterator
find_if(_InputIterator __first, _InputIterator __last, _Predicate __pred)
{
	for (; __first != __last; ++__first)
		if (__pred(*__first))
			break;
	return __first;
}

template <typename _InputIterator, typename _Tp>
inline typename iterator_traits<_InputIterator>::difference_type
count(_InputIterator __first, _InputIterator __last, const _Tp &__cxx14_value)
{
	typename iterator_traits<_InputIterator>::difference_type __n = 0;
	for (; __first != __last; ++__first)
		if (*__first == __cxx14_value)
			++__n;
	return __n;
}

template <typename _InputIterator, typename _Predicate>
inline typename iterator_traits<_InputIterator>::difference_type
count_if(_InputIterator __first, _InputIterator __last, _Predicate __pred)
{
	typename iterator_traits<_InputIterator>::difference_type __n = 0;
	for (; __first != __last; ++__first)
		if (__pred(*__first))
			++__n;
	return __n;
}

template <typename _ForwardIterator, typename _Tp, typename _Compare>
_ForwardIterator
__lower_bound(_ForwardIterator __first, _ForwardIterator __last,
			  const _Tp &__val, _Compare __comp)
{
	typedef typename iterator_traits<_ForwardIterator>::difference_type _Distance;
	_Distance __len = cxx14::distance(__first, __last);
	while (__len > 0)
	{
		_Distance __half = __len >> 1;
		_ForwardIterator __middle = __first;
		cxx14::advance(__middle, __half);
		if (__comp(*__middle, __val))
		{
			__first = __middle;
			++__first;
			__len = __len - __half - 1;
		}
		else
			__len = __half;
	}
	return __first;
}

template <typename _ForwardIterator, typename _Tp>
inline _ForwardIterator
lower_bound(_ForwardIterator __first, _ForwardIterator __last, const _Tp &__val)
{
	return cxx14::__lower_bound(__first, __last, __val,
								cxx14::__less_hetero());
}

template <typename _ForwardIterator, typename _Tp, typename _Compare>
inline _ForwardIterator
lower_bound(_ForwardIterator __first, _ForwardIterator __last, const _Tp &__val,
			_Compare __comp)
{
	return cxx14::__lower_bound(__first, __last, __val, __comp);
}

template <typename _ForwardIterator, typename _Tp, typename _Compare>
_ForwardIterator
__upper_bound(_ForwardIterator __first, _ForwardIterator __last,
			  const _Tp &__val, _Compare __comp)
{
	typedef typename iterator_traits<_ForwardIterator>::difference_type _Distance;
	_Distance __len = cxx14::distance(__first, __last);
	while (__len > 0)
	{
		_Distance __half = __len >> 1;
		_ForwardIterator __middle = __first;
		cxx14::advance(__middle, __half);
		if (__comp(__val, *__middle))
			__len = __half;
		else
		{
			__first = __middle;
			++__first;
			__len = __len - __half - 1;
		}
	}
	return __first;
}

template <typename _ForwardIterator, typename _Tp>
inline _ForwardIterator
upper_bound(_ForwardIterator __first, _ForwardIterator __last, const _Tp &__val)
{
	return cxx14::__upper_bound(__first, __last, __val,
								cxx14::__less_hetero());
}

template <typename _ForwardIterator, typename _Tp, typename _Compare>
inline _ForwardIterator
upper_bound(_ForwardIterator __first, _ForwardIterator __last, const _Tp &__val,
			_Compare __comp)
{
	return cxx14::__upper_bound(__first, __last, __val, __comp);
}

template <typename _ForwardIterator, typename _Tp>
pair<_ForwardIterator, _ForwardIterator>
equal_range(_ForwardIterator __first, _ForwardIterator __last,
			const _Tp &__val)
{
	return pair<_ForwardIterator, _ForwardIterator>(
		cxx14::lower_bound(__first, __last, __val),
		cxx14::upper_bound(__first, __last, __val));
}

template <typename _ForwardIterator, typename _Tp, typename _Compare>
pair<_ForwardIterator, _ForwardIterator>
equal_range(_ForwardIterator __first, _ForwardIterator __last,
			const _Tp &__val, _Compare __comp)
{
	return pair<_ForwardIterator, _ForwardIterator>(
		cxx14::lower_bound(__first, __last, __val, __comp),
		cxx14::upper_bound(__first, __last, __val, __comp));
}

template <typename _ForwardIterator, typename _Tp>
inline bool
binary_search(_ForwardIterator __first, _ForwardIterator __last,
			  const _Tp &__val)
{
	_ForwardIterator __i = cxx14::lower_bound(__first, __last, __val);
	return __i != __last && !(__val < *__i);
}

template <typename _ForwardIterator, typename _Tp, typename _Compare>
inline bool
binary_search(_ForwardIterator __first, _ForwardIterator __last,
			  const _Tp &__val, _Compare __comp)
{
	_ForwardIterator __i = cxx14::lower_bound(__first, __last, __val, __comp);
	return __i != __last && !__comp(__val, *__i);
}

template <typename _RandomAccessIterator, typename _Distance, typename _Tp,
		  typename _Compare>
void
__push_heap(_RandomAccessIterator __first, _Distance __holeIndex,
			_Distance __topIndex, _Tp &__cxx14_value, _Compare &__comp)
{
	_Distance __parent = (__holeIndex - 1) / 2;
	while (__holeIndex > __topIndex &&
		   __comp(*(__first + __parent), __cxx14_value))
	{
		cxx14::__move_assign(*(__first + __holeIndex),
							 *(__first + __parent));
		__holeIndex = __parent;
		__parent = (__holeIndex - 1) / 2;
	}
	cxx14::__move_assign(*(__first + __holeIndex), __cxx14_value);
}

template <typename _RandomAccessIterator, typename _Distance, typename _Tp,
		  typename _Compare>
inline void
__push_heap_aux(_RandomAccessIterator __first, _RandomAccessIterator __last,
				_Distance *, _Tp &__cxx14_value, _Compare &__comp)
{
	cxx14::__push_heap(__first, _Distance((__last - __first) - 1), _Distance(0),
					   __cxx14_value, __comp);
}

template <typename _RandomAccessIterator, typename _Compare>
inline void
push_heap(_RandomAccessIterator __first, _RandomAccessIterator __last,
		  _Compare __comp)
{
	typedef typename iterator_traits<_RandomAccessIterator>::value_type _ValueType;
	typedef typename iterator_traits<_RandomAccessIterator>::difference_type _DistanceType;
	_ValueType __cxx14_value(cxx14::__move_value(__last - 1));
	cxx14::__push_heap_aux(__first, __last,
						   static_cast<_DistanceType *>(0), __cxx14_value,
						   __comp);
}

template <typename _RandomAccessIterator>
inline void
push_heap(_RandomAccessIterator __first, _RandomAccessIterator __last)
{
	typedef typename iterator_traits<_RandomAccessIterator>::value_type _ValueType;
	detail::container::less<_ValueType> __comp;
	cxx14::push_heap(__first, __last, __comp);
}

template <typename _RandomAccessIterator, typename _Distance, typename _Tp,
		  typename _Compare>
void
__adjust_heap(_RandomAccessIterator __first, _Distance __holeIndex,
			  _Distance __len, _Tp &__cxx14_value, _Compare __comp)
{
	const _Distance __topIndex = __holeIndex;
	_Distance __secondChild = __holeIndex;
	while (__secondChild < (__len - 1) / 2)
	{
		__secondChild = 2 * (__secondChild + 1);
		if (__comp(*(__first + __secondChild),
				   *(__first + (__secondChild - 1))))
			__secondChild--;
		cxx14::__move_assign(*(__first + __holeIndex),
							 *(__first + __secondChild));
		__holeIndex = __secondChild;
	}
	if ((__len & 1) == 0 && __secondChild == (__len - 2) / 2)
	{
		__secondChild = 2 * (__secondChild + 1);
		cxx14::__move_assign(*(__first + __holeIndex),
							 *(__first + (__secondChild - 1)));
		__holeIndex = __secondChild - 1;
	}
	cxx14::__push_heap(__first, __holeIndex, __topIndex, __cxx14_value, __comp);
}

template <typename _RandomAccessIterator, typename _Tp, typename _Compare>
inline void
__pop_heap(_RandomAccessIterator __first, _RandomAccessIterator __last,
		   _RandomAccessIterator __result, _Tp &__cxx14_value, _Compare &__comp)
{
	typedef typename iterator_traits<_RandomAccessIterator>::difference_type _DistanceType;
	cxx14::__move_assign(*__result, *__first);
	cxx14::__adjust_heap(__first, _DistanceType(0),
						 _DistanceType(__last - __first), __cxx14_value, __comp);
}

template <typename _RandomAccessIterator, typename _Compare>
inline void
pop_heap(_RandomAccessIterator __first, _RandomAccessIterator __last,
		 _Compare __comp)
{
	typedef typename iterator_traits<_RandomAccessIterator>::value_type _ValueType;
	if (__last - __first > 1)
	{
		--__last;
		_ValueType __cxx14_value(cxx14::__move_value(__last));
		cxx14::__pop_heap(__first, __last, __last, __cxx14_value, __comp);
	}
}

template <typename _RandomAccessIterator>
inline void
pop_heap(_RandomAccessIterator __first, _RandomAccessIterator __last)
{
	typedef typename iterator_traits<_RandomAccessIterator>::value_type _ValueType;
	detail::container::less<_ValueType> __comp;
	cxx14::pop_heap(__first, __last, __comp);
}

template <typename _RandomAccessIterator, typename _Compare>
void
__make_heap(_RandomAccessIterator __first, _RandomAccessIterator __last,
			_Compare &__comp)
{
	typedef typename iterator_traits<_RandomAccessIterator>::value_type _ValueType;
	typedef typename iterator_traits<_RandomAccessIterator>::difference_type _DistanceType;
	_DistanceType __len = __last - __first;
	if (__len < 2)
		return;
	_DistanceType __parent = (__len - 2) / 2;
	while (true)
	{
		_ValueType __cxx14_value(cxx14::__move_value(__first + __parent));
		cxx14::__adjust_heap(__first, __parent, __len, __cxx14_value, __comp);
		if (__parent == 0)
			return;
		__parent--;
	}
}

template <typename _RandomAccessIterator, typename _Compare>
inline void
make_heap(_RandomAccessIterator __first, _RandomAccessIterator __last,
		  _Compare __comp)
{
	cxx14::__make_heap(__first, __last, __comp);
}

template <typename _RandomAccessIterator>
inline void
make_heap(_RandomAccessIterator __first, _RandomAccessIterator __last)
{
	typedef typename iterator_traits<_RandomAccessIterator>::value_type _ValueType;
	detail::container::less<_ValueType> __comp;
	cxx14::__make_heap(__first, __last, __comp);
}

template <typename _RandomAccessIterator, typename _Compare>
void
__sort_heap(_RandomAccessIterator __first, _RandomAccessIterator __last,
			_Compare &__comp)
{
	typedef typename iterator_traits<_RandomAccessIterator>::value_type _ValueType;
	while (__last - __first > 1)
	{
		--__last;
		_ValueType __cxx14_value(cxx14::__move_value(__last));
		cxx14::__pop_heap(__first, __last, __last, __cxx14_value, __comp);
	}
}

template <typename _RandomAccessIterator, typename _Compare>
inline void
sort_heap(_RandomAccessIterator __first, _RandomAccessIterator __last,
		  _Compare __comp)
{
	cxx14::__sort_heap(__first, __last, __comp);
}

template <typename _RandomAccessIterator>
inline void
sort_heap(_RandomAccessIterator __first, _RandomAccessIterator __last)
{
	typedef typename iterator_traits<_RandomAccessIterator>::value_type _ValueType;
	detail::container::less<_ValueType> __comp;
	cxx14::__sort_heap(__first, __last, __comp);
}

}

CXX14_DIAGNOSTIC_POP_MSVC()
#endif
