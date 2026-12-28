// 版权与许可 —— 本文件改造自 GCC 6.4 libstdc++ bits/stl_algobase.h、bits/stl_algo.h、bits/stl_heap.h（third_party 只读参考），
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

#ifndef CXX14_ALGORITHM_ALGORITHM_HPP
#define CXX14_ALGORITHM_ALGORITHM_HPP 1

#include <cstddef>
#include <cstdlib>
#include <cstring>
#include <new>

#include <cxx14/detail/platform/platform.hpp>
#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/variadic/variadic.hpp>
#include <cxx14/container/container.hpp>
CXX14_DIAGNOSTIC_PUSH_MSVC()
CXX14_DIAGNOSTIC_IGNORE_MSVC(4702)
CXX14_DIAGNOSTIC_IGNORE_MSVC(4244)
CXX14_DIAGNOSTIC_IGNORE_MSVC(4121)
CXX14_DIAGNOSTIC_IGNORE_MSVC(4290)




#if CXX14_COMPILER_GNU_BEFORE_4006
# pragma GCC diagnostic ignored "-Wuninitialized"
#endif
namespace cxx14
{

template<typename _RandomAccessIterator, typename _Compare>
void __partial_sort(_RandomAccessIterator, _RandomAccessIterator,
		    _RandomAccessIterator, _Compare);
template<typename _ForwardIterator, typename _Compare>
_ForwardIterator __is_sorted_until(_ForwardIterator, _ForwardIterator,
				   _Compare);
template<typename _InputIterator1, typename _InputIterator2,
	 typename _OutputIterator, typename _Compare>
_OutputIterator __merge(_InputIterator1, _InputIterator1,
			_InputIterator2, _InputIterator2,
			_OutputIterator, _Compare);
template<typename _InputIterator1, typename _InputIterator2,
	 typename _OutputIterator, typename _Compare>
_OutputIterator __set_union(_InputIterator1, _InputIterator1,
			    _InputIterator2, _InputIterator2,
			    _OutputIterator, _Compare);
template<typename _InputIterator1, typename _InputIterator2,
	 typename _OutputIterator, typename _Compare>
_OutputIterator __set_intersection(_InputIterator1, _InputIterator1,
				   _InputIterator2, _InputIterator2,
				   _OutputIterator, _Compare);
template<typename _InputIterator1, typename _InputIterator2,
	 typename _OutputIterator, typename _Compare>
_OutputIterator __set_difference(_InputIterator1, _InputIterator1,
				 _InputIterator2, _InputIterator2,
				 _OutputIterator, _Compare);
template<typename _InputIterator1, typename _InputIterator2,
	 typename _OutputIterator, typename _Compare>
_OutputIterator __set_symmetric_difference(_InputIterator1, _InputIterator1,
					   _InputIterator2, _InputIterator2,
					   _OutputIterator, _Compare);
template<typename _ForwardIterator1, typename _ForwardIterator2>
_ForwardIterator1 search(_ForwardIterator1, _ForwardIterator1,
			 _ForwardIterator2, _ForwardIterator2);
template<typename _ForwardIterator1, typename _ForwardIterator2,
	 typename _BinaryPredicate>
_ForwardIterator1 search(_ForwardIterator1, _ForwardIterator1,
			 _ForwardIterator2, _ForwardIterator2,
			 _BinaryPredicate);
template<typename _InputIterator1, typename _InputIterator2,
	 typename _OutputIterator>
_OutputIterator merge(_InputIterator1, _InputIterator1,
		      _InputIterator2, _InputIterator2, _OutputIterator);
template<typename _InputIterator1, typename _InputIterator2,
	 typename _OutputIterator, typename _Compare>
_OutputIterator merge(_InputIterator1, _InputIterator1,
		      _InputIterator2, _InputIterator2, _OutputIterator,
		      _Compare);
template<typename _BidirectionalIterator1, typename _BidirectionalIterator2,
	 typename _BidirectionalIterator3, typename _Compare>
_BidirectionalIterator3 __merge_backward(_BidirectionalIterator1,
					 _BidirectionalIterator1,
					 _BidirectionalIterator2,
					 _BidirectionalIterator2,
					 _BidirectionalIterator3, _Compare);
template<typename _ForwardIterator, typename _Compare>
CXX14_DETAIL_CONSTEXPR pair<_ForwardIterator, _ForwardIterator>
__minmax_element(_ForwardIterator, _ForwardIterator, _Compare);

inline int
__lg(int __n)
{ return sizeof(int) * 8 - 1 - CXX14_BUILTIN_CLZ(__n); }

inline long
__lg(long __n)
{ return sizeof(long) * 8 - 1 - CXX14_BUILTIN_CLZL(__n); }

template<typename _Size>
inline int
__lg(_Size __n)
{
  int __k = 0;
  while (__n > 1)
    {
      __n >>= 1;
      ++__k;
    }
  return __k;
}

template<typename _InputIterator, typename _Size, typename _OutputIterator>
_OutputIterator
__copy_n(_InputIterator __first, _Size __n, _OutputIterator __result,
	 input_iterator_tag)
{
  for (; __n > 0; --__n)
    {
      *__result = *__first;
      ++__first; ++__result;
    }
  return __result;
}

template<typename _RandomAccessIterator, typename _Size,
	 typename _OutputIterator>
_OutputIterator
__copy_n(_RandomAccessIterator __first, _Size __n, _OutputIterator __result,
	 random_access_iterator_tag)
{ return cxx14::copy(__first, __first + __n, __result); }

template<typename _BidirectionalIterator>
void
__reverse(_BidirectionalIterator __first, _BidirectionalIterator __last,
	  bidirectional_iterator_tag)
{
  while (true)
    if (__first == __last || __first == --__last)
      return;
    else
      {
	cxx14::iter_swap(__first, __last);
	++__first;
      }
}

template<typename _RandomAccessIterator>
void
__reverse(_RandomAccessIterator __first, _RandomAccessIterator __last,
	  random_access_iterator_tag)
{
  if (__first == __last)
    return;
  --__last;
  while (__first < __last)
    {
      cxx14::iter_swap(__first, __last);
      ++__first; --__last;
    }
}

template<typename _BidirectionalIterator>
inline void
reverse(_BidirectionalIterator __first, _BidirectionalIterator __last)
{
  cxx14::__reverse(__first, __last,
		   cxx14::__iterator_category(__first));
}

template<typename _BidirectionalIterator, typename _OutputIterator>
_OutputIterator
reverse_copy(_BidirectionalIterator __first, _BidirectionalIterator __last,
	     _OutputIterator __result)
{
  while (__first != __last)
    {
      --__last;
      *__result = *__last;
      ++__result;
    }
  return __result;
}

template<typename _InputIterator, typename _Predicate>
_InputIterator
__find_if(_InputIterator __first, _InputIterator __last, _Predicate __pred,
	  input_iterator_tag)
{
  while (__first != __last && !__pred(*__first))
    ++__first;
  return __first;
}

template<typename _RandomAccessIterator, typename _Predicate>
_RandomAccessIterator
__find_if(_RandomAccessIterator __first, _RandomAccessIterator __last,
	  _Predicate __pred, random_access_iterator_tag)
{
  typename iterator_traits<_RandomAccessIterator>::difference_type __trip_count
    = (__last - __first) >> 2;
  for (; __trip_count > 0; --__trip_count)
    {
      if (__pred(*__first)) return __first;
      ++__first;
      if (__pred(*__first)) return __first;
      ++__first;
      if (__pred(*__first)) return __first;
      ++__first;
      if (__pred(*__first)) return __first;
      ++__first;
    }
  switch (__last - __first)
    {
    case 3:
      if (__pred(*__first)) return __first;
      ++__first;
    case 2:
      if (__pred(*__first)) return __first;
      ++__first;
    case 1:
      if (__pred(*__first)) return __first;
      ++__first;
    default:
      break;
    }
  return __last;
}

template<typename _InputIterator, typename _Predicate>
inline _InputIterator
__find_if(_InputIterator __first, _InputIterator __last, _Predicate __pred)
{
  return cxx14::__find_if(__first, __last, __pred,
			  cxx14::__iterator_category(__first));
}

template<typename _InputIterator, typename _Predicate>
_InputIterator
__find_if_not(_InputIterator __first, _InputIterator __last, _Predicate __pred)
{
  while (__first != __last && __pred(*__first))
    ++__first;
  return __first;
}

template<typename _InputIterator, typename _Distance, typename _Predicate>
_InputIterator
__find_if_not_n(_InputIterator __first, _Distance& __len, _Predicate __pred)
{
  for (; __len; --__len, ++__first)
    if (!__pred(*__first))
      break;
  return __first;
}

template<typename _Tp>
pair<_Tp*, ptrdiff_t>
__get_temporary_buffer(ptrdiff_t __len)
{
  while (__len > 0)
    {
      try
	{
	  void* __raw;
	  if (CXX14_ALIGNOF(_Tp)
	      > ::cxx14::detail::container::__aligned_default_align())
	    __raw = ::cxx14::detail::container::__aligned_alloc(
		static_cast< ::std::size_t>(__len) * sizeof(_Tp),
		CXX14_ALIGNOF(_Tp));
	  else
	    __raw = ::operator new(__len * sizeof(_Tp));
	  _Tp* __tmp = static_cast<_Tp*>(__raw);
	  return pair<_Tp*, ptrdiff_t>(__tmp, __len);
	}
      catch (...)
	{ __len /= 2; }
    }
  return pair<_Tp*, ptrdiff_t>(static_cast<_Tp*>(0), ptrdiff_t(0));
}

template<typename _Tp>
inline void
__return_temporary_buffer(_Tp* __p)
{
  if (__p == 0)
    return;
  if (CXX14_ALIGNOF(_Tp)
      > ::cxx14::detail::container::__aligned_default_align())
    ::cxx14::detail::container::__aligned_free(__p);
  else
    ::operator delete(__p);
}

template<typename _Tp>
inline void
__construct_copy(_Tp* __p, const _Tp& __value)
{ ::new (static_cast<void*>(__p)) _Tp(__value); }

template<typename _Tp>
inline void
__destroy_one(_Tp* __p)
{ __p->~_Tp(); }

template<typename _ForwardIterator, typename _Tp>
class _Temporary_buffer
{
public:
  typedef _Tp         value_type;
  typedef value_type* pointer;
  typedef pointer     iterator;
  typedef ptrdiff_t   size_type;

protected:
  size_type  _M_original_len;
  size_type  _M_len;
  pointer    _M_buffer;

public:
  size_type
  size() const
  { return _M_len; }

  size_type
  requested_size() const
  { return _M_original_len; }

  iterator
  begin()
  { return _M_buffer; }

  iterator
  end()
  { return _M_buffer + _M_len; }

  _Temporary_buffer(_ForwardIterator __first, _ForwardIterator __last);
  ~_Temporary_buffer();

private:
  _Temporary_buffer(const _Temporary_buffer&);
  _Temporary_buffer& operator=(const _Temporary_buffer&);
};

template<typename _Tp, typename _ForwardIterator>
inline void
__uninitialized_construct_buf(_Tp *__first, _Tp *__last,
			      _ForwardIterator __seed)
{
  if (__first == __last) return;
  _Tp *__cur = __first;
  try
    {
      cxx14::__construct_move(__cur, *__seed);
      _Tp *__prev = __cur;
      ++__cur;
      for (; __cur != __last; ++__cur, ++__prev)
	cxx14::__construct_move(__cur, *__prev);
      cxx14::__move_assign(*__seed, *__prev);
    }
  catch (...)
    {
      for (_Tp *__p = __first; __p != __cur; ++__p)
	cxx14::__destroy_one(__p);
      throw;
    }
}

template<typename _ForwardIterator, typename _Tp>
_Temporary_buffer<_ForwardIterator, _Tp>::
_Temporary_buffer(_ForwardIterator __first, _ForwardIterator __last)
  : _M_original_len(cxx14::distance(__first, __last)),
    _M_len(0), _M_buffer(0)
{
  pair<_Tp*, ptrdiff_t> __p
    = cxx14::__get_temporary_buffer<_Tp>(ptrdiff_t(_M_original_len));
  _M_buffer = __p.first;
  _M_len = __p.second;
  if (_M_buffer)
    {
      try
	{
	  cxx14::__uninitialized_construct_buf(_M_buffer, _M_buffer + _M_len,
					      __first);
	}
      catch (...)
	{
	  cxx14::__return_temporary_buffer(_M_buffer);
	  _M_buffer = 0;
	  _M_len = 0;
	  throw;
	}
    }
}

template<typename _ForwardIterator, typename _Tp>
_Temporary_buffer<_ForwardIterator, _Tp>::~_Temporary_buffer()
{
  for (pointer __p = _M_buffer; __p != _M_buffer + _M_len; ++__p)
    cxx14::__destroy_one(__p);
  if (_M_buffer)
    cxx14::__return_temporary_buffer(_M_buffer);
}

template<typename _InputIterator, typename _Predicate>
inline bool
all_of(_InputIterator __first, _InputIterator __last, _Predicate __pred)
{ return cxx14::__find_if_not(__first, __last, __pred) == __last; }

template<typename _InputIterator, typename _Predicate>
inline bool
any_of(_InputIterator __first, _InputIterator __last, _Predicate __pred)
{ return cxx14::__find_if(__first, __last, __pred) != __last; }

template<typename _InputIterator, typename _Predicate>
inline bool
none_of(_InputIterator __first, _InputIterator __last, _Predicate __pred)
{ return cxx14::__find_if(__first, __last, __pred) == __last; }

template<typename _InputIterator, typename _Predicate>
_InputIterator
find_if_not(_InputIterator __first, _InputIterator __last, _Predicate __pred)
{ return cxx14::__find_if_not(__first, __last, __pred); }

template<typename _InputIterator, typename _Function>
_Function
for_each(_InputIterator __first, _InputIterator __last, _Function __f)
{
  for (; __first != __last; ++__first)
    __f(*__first);
  return __f;
}

template<typename _ForwardIterator1, typename _ForwardIterator2>
_ForwardIterator1
__find_end(_ForwardIterator1 __first1, _ForwardIterator1 __last1,
	   _ForwardIterator2 __first2, _ForwardIterator2 __last2,
	   forward_iterator_tag, forward_iterator_tag)
{
  if (__first2 == __last2)
    return __last1;
  _ForwardIterator1 __result = __last1;
  while (1)
    {
      _ForwardIterator1 __new_result
	= cxx14::search(__first1, __last1, __first2, __last2);
      if (__new_result == __last1)
	return __result;
      __result = __new_result;
      __first1 = __new_result;
      ++__first1;
    }
}

template<typename _BidirectionalIterator1, typename _BidirectionalIterator2>
_BidirectionalIterator1
__find_end(_BidirectionalIterator1 __first1, _BidirectionalIterator1 __last1,
	   _BidirectionalIterator2 __first2, _BidirectionalIterator2 __last2,
	   bidirectional_iterator_tag, bidirectional_iterator_tag)
{
  if (__first2 == __last2) return __last1;
  _BidirectionalIterator1 __result = __last1;
  while (true)
    {
      _BidirectionalIterator1 __new_result
	= cxx14::search(__first1, __last1, __first2, __last2);
      if (__new_result == __last1) return __result;
      __result = __new_result;
      __first1 = __new_result;
      ++__first1;
    }
}

template<typename _ForwardIterator1, typename _ForwardIterator2>
inline _ForwardIterator1
find_end(_ForwardIterator1 __first1, _ForwardIterator1 __last1,
	 _ForwardIterator2 __first2, _ForwardIterator2 __last2)
{
  return cxx14::__find_end(__first1, __last1, __first2, __last2,
			   cxx14::__iterator_category(__first1),
			   cxx14::__iterator_category(__first2));
}

template<typename _ForwardIterator1, typename _ForwardIterator2,
	 typename _BinaryPredicate>
_ForwardIterator1
__find_end(_ForwardIterator1 __first1, _ForwardIterator1 __last1,
	   _ForwardIterator2 __first2, _ForwardIterator2 __last2,
	   forward_iterator_tag, forward_iterator_tag,
	   _BinaryPredicate __comp)
{
  if (__first2 == __last2)
    return __last1;
  _ForwardIterator1 __result = __last1;
  while (1)
    {
      _ForwardIterator1 __new_result
	= cxx14::search(__first1, __last1, __first2, __last2, __comp);
      if (__new_result == __last1)
	return __result;
      __result = __new_result;
      __first1 = __new_result;
      ++__first1;
    }
}

template<typename _BidirectionalIterator1, typename _BidirectionalIterator2,
	 typename _BinaryPredicate>
_BidirectionalIterator1
__find_end(_BidirectionalIterator1 __first1,
	   _BidirectionalIterator1 __last1,
	   _BidirectionalIterator2 __first2,
	   _BidirectionalIterator2 __last2,
	   bidirectional_iterator_tag, bidirectional_iterator_tag,
	   _BinaryPredicate __comp)
{
  return cxx14::__find_end(__first1, __last1, __first2, __last2,
			   forward_iterator_tag(), forward_iterator_tag(),
			   __comp);
}

template<typename _ForwardIterator1, typename _ForwardIterator2,
	 typename _BinaryPredicate>
inline _ForwardIterator1
find_end(_ForwardIterator1 __first1, _ForwardIterator1 __last1,
	 _ForwardIterator2 __first2, _ForwardIterator2 __last2,
	 _BinaryPredicate __comp)
{
  return cxx14::__find_end(__first1, __last1, __first2, __last2,
			   cxx14::__iterator_category(__first1),
			   cxx14::__iterator_category(__first2),
			   __comp);
}

template<typename _InputIterator, typename _ForwardIterator>
inline _InputIterator
find_first_of(_InputIterator __first1, _InputIterator __last1,
	      _ForwardIterator __first2, _ForwardIterator __last2)
{
  for (; __first1 != __last1; ++__first1)
    for (_ForwardIterator __iter = __first2; __iter != __last2; ++__iter)
      if (*__first1 == *__iter)
	return __first1;
  return __last1;
}

template<typename _InputIterator, typename _ForwardIterator,
	 typename _BinaryPredicate>
_InputIterator
find_first_of(_InputIterator __first1, _InputIterator __last1,
	      _ForwardIterator __first2, _ForwardIterator __last2,
	      _BinaryPredicate __comp)
{
  for (; __first1 != __last1; ++__first1)
    for (_ForwardIterator __iter = __first2; __iter != __last2; ++__iter)
      if (__comp(*__first1, *__iter))
	return __first1;
  return __last1;
}

template<typename _ForwardIterator>
inline _ForwardIterator
adjacent_find(_ForwardIterator __first, _ForwardIterator __last)
{
  if (__first == __last) return __last;
  _ForwardIterator __next = __first;
  while (++__next != __last)
    {
      if (*__first == *__next) return __first;
      __first = __next;
    }
  return __last;
}

template<typename _ForwardIterator, typename _BinaryPredicate>
_ForwardIterator
adjacent_find(_ForwardIterator __first, _ForwardIterator __last,
	      _BinaryPredicate __binary_pred)
{
  if (__first == __last) return __last;
  _ForwardIterator __next = __first;
  while (++__next != __last)
    {
      if (__binary_pred(*__first, *__next)) return __first;
      __first = __next;
    }
  return __last;
}

template<typename _InputIterator1, typename _InputIterator2>
pair<_InputIterator1, _InputIterator2>
mismatch(_InputIterator1 __first1, _InputIterator1 __last1,
	 _InputIterator2 __first2)
{
  while (__first1 != __last1 && *__first1 == *__first2)
    { ++__first1; ++__first2; }
  return pair<_InputIterator1, _InputIterator2>(__first1, __first2);
}

template<typename _InputIterator1, typename _InputIterator2,
	 typename _BinaryPredicate>
pair<_InputIterator1, _InputIterator2>
mismatch(_InputIterator1 __first1, _InputIterator1 __last1,
	 _InputIterator2 __first2, _BinaryPredicate __predicate)
{
  while (__first1 != __last1 && __predicate(*__first1, *__first2))
    { ++__first1; ++__first2; }
  return pair<_InputIterator1, _InputIterator2>(__first1, __first2);
}

template<typename _InputIterator1, typename _InputIterator2,
	 typename _BinaryPredicate>
pair<_InputIterator1, _InputIterator2>
mismatch(_InputIterator1 __first1, _InputIterator1 __last1,
	 _InputIterator2 __first2, _InputIterator2 __last2,
	 _BinaryPredicate __predicate)
{
  while (__first1 != __last1 && __first2 != __last2
	 && __predicate(*__first1, *__first2))
    { ++__first1; ++__first2; }
  return pair<_InputIterator1, _InputIterator2>(__first1, __first2);
}

template<typename _InputIterator1, typename _InputIterator2>
pair<_InputIterator1, _InputIterator2>
mismatch(_InputIterator1 __first1, _InputIterator1 __last1,
	 _InputIterator2 __first2, _InputIterator2 __last2)
{
  while (__first1 != __last1 && __first2 != __last2
	 && *__first1 == *__first2)
    { ++__first1; ++__first2; }
  return pair<_InputIterator1, _InputIterator2>(__first1, __first2);
}

template<typename _InputIterator1, typename _InputIterator2,
	 typename _BinaryPredicate>
bool
equal(_InputIterator1 __first1, _InputIterator1 __last1,
      _InputIterator2 __first2, _InputIterator2 __last2,
      _BinaryPredicate __predicate)
{
  for (; __first1 != __last1 && __first2 != __last2;
       ++__first1, ++__first2)
    if (!__predicate(*__first1, *__first2))
      return false;
  return __first1 == __last1 && __first2 == __last2;
}

template<typename _ForwardIterator1, typename _ForwardIterator2>
_ForwardIterator1
search(_ForwardIterator1 __first1, _ForwardIterator1 __last1,
       _ForwardIterator2 __first2, _ForwardIterator2 __last2)
{
  if (__first2 == __last2) return __first1;
  _ForwardIterator2 __next = __first2;
  ++__next;
  if (__next == __last2)
    return cxx14::find(__first1, __last1, *__first2);
  while (__first1 != __last1)
    {
      __first1 = cxx14::find(__first1, __last1, *__first2);
      if (__first1 == __last1) return __last1;
      _ForwardIterator1 __p1 = __first1;
      _ForwardIterator2 __p2 = __first2;
      ++__p1; ++__p2;
      while (__p1 != __last1 && __p2 != __last2 && *__p1 == *__p2)
	{ ++__p1; ++__p2; }
      if (__p2 == __last2) return __first1;
      ++__first1;
    }
  return __last1;
}

template<typename _ForwardIterator1, typename _ForwardIterator2,
	 typename _BinaryPredicate>
_ForwardIterator1
search(_ForwardIterator1 __first1, _ForwardIterator1 __last1,
       _ForwardIterator2 __first2, _ForwardIterator2 __last2,
       _BinaryPredicate __predicate)
{
  if (__first2 == __last2) return __first1;
  _ForwardIterator2 __next = __first2;
  ++__next;
  if (__next == __last2)
    {
      while (__first1 != __last1 && !__predicate(*__first1, *__first2))
	++__first1;
      return __first1;
    }
  while (__first1 != __last1)
    {
      while (__first1 != __last1 && !__predicate(*__first1, *__first2))
	++__first1;
      if (__first1 == __last1) return __last1;
      _ForwardIterator1 __p1 = __first1;
      _ForwardIterator2 __p2 = __first2;
      ++__p1; ++__p2;
      while (__p1 != __last1 && __p2 != __last2
	     && __predicate(*__p1, *__p2))
	{ ++__p1; ++__p2; }
      if (__p2 == __last2) return __first1;
      ++__first1;
    }
  return __last1;
}

template<typename _ForwardIterator, typename _Integer, typename _Tp>
_ForwardIterator
search_n(_ForwardIterator __first, _ForwardIterator __last,
	 _Integer __count, const _Tp& __val)
{
  if (__count <= 0) return __first;
  __first = cxx14::find(__first, __last, __val);
  while (__first != __last)
    {
      _Integer __n = __count - 1;
      _ForwardIterator __i = __first;
      ++__i;
      while (__i != __last && __n != 0 && *__i == __val)
	{ ++__i; --__n; }
      if (__n == 0) return __first;
      if (__i == __last) return __last;
      __first = cxx14::find(__i, __last, __val);
    }
  return __last;
}

template<typename _ForwardIterator, typename _Integer, typename _Tp,
	 typename _BinaryPredicate>
_ForwardIterator
search_n(_ForwardIterator __first, _ForwardIterator __last,
	 _Integer __count, const _Tp& __val, _BinaryPredicate __binary_pred)
{
  if (__count <= 0) return __first;
  while (__first != __last)
    {
      if (__binary_pred(*__first, __val)) break;
      ++__first;
    }
  while (__first != __last)
    {
      _Integer __n = __count - 1;
      _ForwardIterator __i = __first;
      ++__i;
      while (__i != __last && __n != 0 && __binary_pred(*__i, __val))
	{ ++__i; --__n; }
      if (__n == 0) return __first;
      if (__i == __last) return __last;
      while (__i != __last)
	{
	  if (__binary_pred(*__i, __val)) break;
	  ++__i;
	}
      __first = __i;
    }
  return __last;
}

template<typename _ForwardIterator1, typename _ForwardIterator2>
bool
is_permutation(_ForwardIterator1 __first1, _ForwardIterator1 __last1,
	       _ForwardIterator2 __first2)
{
  typedef typename iterator_traits<_ForwardIterator1>::difference_type _D;
  const _D __d1 = cxx14::distance(__first1, __last1);
  for (_ForwardIterator1 __i = __first1; __i != __last1; ++__i)
    {
      _ForwardIterator1 __scan = __first1;
      bool __seen = false;
      for (; __scan != __i; ++__scan)
	if (*__scan == *__i) { __seen = true; break; }
      if (__seen) continue;
      _D __c1 = 0;
      for (_ForwardIterator1 __j = __first1; __j != __last1; ++__j)
	if (*__j == *__i) ++__c1;
      _D __c2 = 0;
      _ForwardIterator2 __k = __first2;
      for (_D __n = 0; __n < __d1; ++__n, ++__k)
	if (*__k == *__i) ++__c2;
      if (__c1 != __c2) return false;
    }
  return true;
}

template<typename _ForwardIterator1, typename _ForwardIterator2,
	 typename _BinaryPredicate>
bool
is_permutation(_ForwardIterator1 __first1, _ForwardIterator1 __last1,
	       _ForwardIterator2 __first2, _BinaryPredicate __pred)
{
  typedef typename iterator_traits<_ForwardIterator1>::difference_type _D;
  const _D __d1 = cxx14::distance(__first1, __last1);
  for (_ForwardIterator1 __i = __first1; __i != __last1; ++__i)
    {
      _ForwardIterator1 __scan = __first1;
      bool __seen = false;
      for (; __scan != __i; ++__scan)
	if (__pred(*__scan, *__i)) { __seen = true; break; }
      if (__seen) continue;
      _D __c1 = 0;
      for (_ForwardIterator1 __j = __first1; __j != __last1; ++__j)
	if (__pred(*__j, *__i)) ++__c1;
      _D __c2 = 0;
      _ForwardIterator2 __k = __first2;
      for (_D __n = 0; __n < __d1; ++__n, ++__k)
	if (__pred(*__k, *__i)) ++__c2;
      if (__c1 != __c2) return false;
    }
  return true;
}

template<typename _ForwardIterator1, typename _ForwardIterator2>
bool
is_permutation(_ForwardIterator1 __first1, _ForwardIterator1 __last1,
	       _ForwardIterator2 __first2, _ForwardIterator2 __last2)
{
  typedef typename iterator_traits<_ForwardIterator1>::difference_type _D1;
  typedef typename iterator_traits<_ForwardIterator2>::difference_type _D2;
  const _D1 __d1 = cxx14::distance(__first1, __last1);
  const _D2 __d2 = cxx14::distance(__first2, __last2);
  if (static_cast< ::std::ptrdiff_t>(__d1) !=
      static_cast< ::std::ptrdiff_t>(__d2))
    return false;
  return cxx14::is_permutation(__first1, __last1, __first2);
}

template<typename _ForwardIterator1, typename _ForwardIterator2,
	 typename _BinaryPredicate>
bool
is_permutation(_ForwardIterator1 __first1, _ForwardIterator1 __last1,
	       _ForwardIterator2 __first2, _ForwardIterator2 __last2,
	       _BinaryPredicate __pred)
{
  typedef typename iterator_traits<_ForwardIterator1>::difference_type _D1;
  typedef typename iterator_traits<_ForwardIterator2>::difference_type _D2;
  const _D1 __d1 = cxx14::distance(__first1, __last1);
  const _D2 __d2 = cxx14::distance(__first2, __last2);
  if (static_cast< ::std::ptrdiff_t>(__d1) !=
      static_cast< ::std::ptrdiff_t>(__d2))
    return false;
  return cxx14::is_permutation(__first1, __last1, __first2, __pred);
}

template<typename _InputIterator, typename _OutputIterator,
	 typename _Predicate>
_OutputIterator
copy_if(_InputIterator __first, _InputIterator __last,
	_OutputIterator __result, _Predicate __pred)
{
  for (; __first != __last; ++__first)
    if (__pred(*__first))
      { *__result = *__first; ++__result; }
  return __result;
}

template<typename _InputIterator, typename _OutputIterator>
inline _OutputIterator
__move_forward_dispatch(_InputIterator __first, _InputIterator __last,
			_OutputIterator __result, cxx14::true_type)
{
  for (; __first != __last; ++__first, ++__result)
    *__result = *__first;
  return __result;
}

template<typename _InputIterator, typename _OutputIterator>
inline _OutputIterator
__move_forward_dispatch(_InputIterator __first, _InputIterator __last,
			_OutputIterator __result, cxx14::false_type)
{
  for (; __first != __last; ++__first, ++__result)
    *__result = cxx14::move(*__first);
  return __result;
}

template<typename _InputIterator, typename _OutputIterator>
_OutputIterator
move(_InputIterator __first, _InputIterator __last, _OutputIterator __result)
{
  typedef cxx14::integral_constant<bool,
      __is_proxy_reference<
	  typename iterator_traits<_InputIterator>::reference>::value> _IsProxy;
  return cxx14::__move_forward_dispatch(__first, __last, __result, _IsProxy());
}

template<typename _BidirectionalIterator1, typename _BidirectionalIterator2>
inline _BidirectionalIterator2
__move_backward_dispatch(_BidirectionalIterator1 __first,
			 _BidirectionalIterator1 __last,
			 _BidirectionalIterator2 __result, cxx14::true_type)
{
  while (__first != __last)
    {
      --__last; --__result;
      *__result = *__last;
    }
  return __result;
}

template<typename _BidirectionalIterator1, typename _BidirectionalIterator2>
inline _BidirectionalIterator2
__move_backward_dispatch(_BidirectionalIterator1 __first,
			 _BidirectionalIterator1 __last,
			 _BidirectionalIterator2 __result, cxx14::false_type)
{
  while (__first != __last)
    {
      --__last; --__result;
      *__result = cxx14::move(*__last);
    }
  return __result;
}

template<typename _BidirectionalIterator1, typename _BidirectionalIterator2>
_BidirectionalIterator2
move_backward(_BidirectionalIterator1 __first,
	      _BidirectionalIterator1 __last,
	      _BidirectionalIterator2 __result)
{
  typedef cxx14::integral_constant<bool,
      __is_proxy_reference<
	  typename iterator_traits<_BidirectionalIterator1>::reference>::value>
    _IsProxy;
  return cxx14::__move_backward_dispatch(__first, __last, __result, _IsProxy());
}

template<typename _InputIterator, typename _OutputIterator,
	 typename _UnaryOperation>
_OutputIterator
transform(_InputIterator __first, _InputIterator __last,
	  _OutputIterator __result, _UnaryOperation __unary_op)
{
  for (; __first != __last; ++__first, ++__result)
    *__result = __unary_op(*__first);
  return __result;
}

template<typename _InputIterator1, typename _InputIterator2,
	 typename _OutputIterator, typename _BinaryOperation>
_OutputIterator
transform(_InputIterator1 __first1, _InputIterator1 __last1,
	  _InputIterator2 __first2, _OutputIterator __result,
	  _BinaryOperation __binary_op)
{
  for (; __first1 != __last1; ++__first1, ++__first2, ++__result)
    *__result = __binary_op(*__first1, *__first2);
  return __result;
}

template<typename _ForwardIterator, typename _Generator>
void
generate(_ForwardIterator __first, _ForwardIterator __last,
	 _Generator __gen)
{
  for (; __first != __last; ++__first)
    *__first = __gen();
}

template<typename _OutputIterator, typename _Size, typename _Generator>
_OutputIterator
generate_n(_OutputIterator __first, _Size __n, _Generator __gen)
{
  for (; __n > 0; --__n, ++__first)
    *__first = __gen();
  return __first;
}

template<typename _ForwardIterator, typename _Generator>
inline void
generate(_ForwardIterator __first, _ForwardIterator __last,
	 const cxx14::tag<_Generator>& __gen)
{
  _Generator __g(cxx14::move_if_noexcept(__gen.get()));
  for (; __first != __last; ++__first)
    *__first = __g();
}

template<typename _OutputIterator, typename _Size, typename _Generator>
inline _OutputIterator
generate_n(_OutputIterator __first, _Size __n,
	   const cxx14::tag<_Generator>& __gen)
{
  _Generator __g(cxx14::move_if_noexcept(__gen.get()));
  for (; __n > 0; --__n, ++__first)
    *__first = __g();
  return __first;
}

template<typename _ForwardIterator, typename _Tp>
_ForwardIterator
remove(_ForwardIterator __first, _ForwardIterator __last, const _Tp& __value)
{
  __first = cxx14::find(__first, __last, __value);
  if (__first == __last) return __first;
  _ForwardIterator __result = __first;
  ++__first;
  for (; __first != __last; ++__first)
    if (!(*__first == __value))
      {
	cxx14::__move_assign(*__result, *__first);
	++__result;
      }
  return __result;
}

template<typename _ForwardIterator, typename _Predicate>
_ForwardIterator
remove_if(_ForwardIterator __first, _ForwardIterator __last,
	  _Predicate __pred)
{
  __first = cxx14::__find_if(__first, __last, __pred);
  if (__first == __last) return __first;
  _ForwardIterator __result = __first;
  ++__first;
  for (; __first != __last; ++__first)
    if (!__pred(*__first))
      {
	cxx14::__move_assign(*__result, *__first);
	++__result;
      }
  return __result;
}

template<typename _InputIterator, typename _OutputIterator, typename _Tp>
_OutputIterator
remove_copy(_InputIterator __first, _InputIterator __last,
	    _OutputIterator __result, const _Tp& __value)
{
  for (; __first != __last; ++__first)
    if (!(*__first == __value))
      { *__result = *__first; ++__result; }
  return __result;
}

template<typename _InputIterator, typename _OutputIterator,
	 typename _Predicate>
_OutputIterator
remove_copy_if(_InputIterator __first, _InputIterator __last,
	       _OutputIterator __result, _Predicate __pred)
{
  for (; __first != __last; ++__first)
    if (!__pred(*__first))
      { *__result = *__first; ++__result; }
  return __result;
}

template<typename _ForwardIterator, typename _Tp>
void
replace(_ForwardIterator __first, _ForwardIterator __last,
	const _Tp& __old_value, const _Tp& __new_value)
{
  for (; __first != __last; ++__first)
    if (*__first == __old_value)
      *__first = __new_value;
}

template<typename _ForwardIterator, typename _Predicate, typename _Tp>
void
replace_if(_ForwardIterator __first, _ForwardIterator __last,
	   _Predicate __pred, const _Tp& __new_value)
{
  for (; __first != __last; ++__first)
    if (__pred(*__first))
      *__first = __new_value;
}

template<typename _InputIterator, typename _OutputIterator, typename _Tp>
_OutputIterator
replace_copy(_InputIterator __first, _InputIterator __last,
	     _OutputIterator __result,
	     const _Tp& __old_value, const _Tp& __new_value)
{
  for (; __first != __last; ++__first, ++__result)
    *__result = *__first == __old_value ? __new_value : *__first;
  return __result;
}

template<typename _InputIterator, typename _OutputIterator,
	 typename _Predicate, typename _Tp>
_OutputIterator
replace_copy_if(_InputIterator __first, _InputIterator __last,
		_OutputIterator __result,
		_Predicate __pred, const _Tp& __new_value)
{
  for (; __first != __last; ++__first, ++__result)
    *__result = __pred(*__first) ? __new_value : *__first;
  return __result;
}

template<typename _ForwardIterator>
_ForwardIterator
__rotate(_ForwardIterator __first, _ForwardIterator __middle,
	 _ForwardIterator __last, forward_iterator_tag)
{
  if (__first == __middle) return __last;
  if (__middle == __last) return __first;

  _ForwardIterator __first2 = __middle;
  do
    {
      cxx14::iter_swap(__first, __first2);
      ++__first; ++__first2;
      if (__first == __middle)
	__middle = __first2;
    }
  while (__first2 != __last);

  _ForwardIterator __ret = __first;
  __first2 = __middle;
  while (__first2 != __last)
    {
      cxx14::iter_swap(__first, __first2);
      ++__first; ++__first2;
      if (__first == __middle)
	__middle = __first2;
      else if (__first2 == __last)
	__first2 = __middle;
    }
  return __ret;
}

template<typename _BidirectionalIterator>
_BidirectionalIterator
__rotate(_BidirectionalIterator __first, _BidirectionalIterator __middle,
	 _BidirectionalIterator __last, bidirectional_iterator_tag)
{
  if (__first == __middle) return __last;
  if (__middle == __last) return __first;
  cxx14::__reverse(__first, __middle, bidirectional_iterator_tag());
  cxx14::__reverse(__middle, __last, bidirectional_iterator_tag());
  while (__first != __middle && __middle != __last)
    {
      cxx14::iter_swap(__first, --__last);
      ++__first;
    }
  if (__first == __middle)
    {
      cxx14::__reverse(__middle, __last, bidirectional_iterator_tag());
      return __last;
    }
  else
    {
      cxx14::__reverse(__first, __middle, bidirectional_iterator_tag());
      return __first;
    }
}

template<typename _RandomAccessIterator>
_RandomAccessIterator
__rotate(_RandomAccessIterator __first, _RandomAccessIterator __middle,
	 _RandomAccessIterator __last, random_access_iterator_tag)
{
  if (__first == __middle) return __last;
  if (__middle == __last) return __first;
  cxx14::__reverse(__first, __middle, random_access_iterator_tag());
  cxx14::__reverse(__middle, __last, random_access_iterator_tag());
  cxx14::__reverse(__first, __last, random_access_iterator_tag());
  return __first + (__last - __middle);
}

template<typename _ForwardIterator>
inline _ForwardIterator
rotate(_ForwardIterator __first, _ForwardIterator __middle,
       _ForwardIterator __last)
{
  return cxx14::__rotate(__first, __middle, __last,
			 cxx14::__iterator_category(__first));
}

template<typename _ForwardIterator, typename _OutputIterator>
_OutputIterator
rotate_copy(_ForwardIterator __first, _ForwardIterator __middle,
	    _ForwardIterator __last, _OutputIterator __result)
{
  _OutputIterator __r = cxx14::copy(__middle, __last, __result);
  return cxx14::copy(__first, __middle, __r);
}

template<typename _RandomAccessIterator, typename _UniformRandomNumberGenerator>
void
shuffle(_RandomAccessIterator __first, _RandomAccessIterator __last,
	_UniformRandomNumberGenerator& __g)
{
  if (__first == __last) return;
  for (_RandomAccessIterator __i = __first + 1; __i != __last; ++__i)
    cxx14::iter_swap(__i, __first +
                     __g(static_cast<unsigned long>((__i - __first) + 1)));
}

template<typename _ForwardIterator>
_ForwardIterator
unique(_ForwardIterator __first, _ForwardIterator __last)
{
  __first = cxx14::adjacent_find(__first, __last);
  if (__first == __last) return __last;
  _ForwardIterator __dest = __first;
  ++__first;
  while (++__first != __last)
    if (!(*__dest == *__first))
      {
	++__dest;
	cxx14::__move_assign(*__dest, *__first);
      }
  return ++__dest;
}

template<typename _ForwardIterator, typename _BinaryPredicate>
_ForwardIterator
unique(_ForwardIterator __first, _ForwardIterator __last,
       _BinaryPredicate __binary_pred)
{
  __first = cxx14::adjacent_find(__first, __last, __binary_pred);
  if (__first == __last) return __last;
  _ForwardIterator __dest = __first;
  ++__first;
  while (++__first != __last)
    if (!__binary_pred(*__dest, *__first))
      {
	++__dest;
	cxx14::__move_assign(*__dest, *__first);
      }
  return ++__dest;
}

template<typename _InputIterator, typename _OutputIterator>
_OutputIterator
unique_copy(_InputIterator __first, _InputIterator __last,
	    _OutputIterator __result)
{
  if (__first == __last) return __result;
  typedef typename iterator_traits<_InputIterator>::value_type _ValueType;
  _ValueType __value = *__first;
  *__result = __value;
  while (++__first != __last)
    if (!(__value == *__first))
      { __value = *__first; ++__result; *__result = __value; }
  ++__result;
  return __result;
}

template<typename _InputIterator, typename _OutputIterator,
	 typename _BinaryPredicate>
_OutputIterator
unique_copy(_InputIterator __first, _InputIterator __last,
	    _OutputIterator __result, _BinaryPredicate __binary_pred)
{
  if (__first == __last) return __result;
  typedef typename iterator_traits<_InputIterator>::value_type _ValueType;
  _ValueType __value = *__first;
  *__result = __value;
  while (++__first != __last)
    if (!__binary_pred(__value, *__first))
      { __value = *__first; ++__result; *__result = __value; }
  ++__result;
  return __result;
}

template<typename _ForwardIterator, typename _Predicate>
_ForwardIterator
partition(_ForwardIterator __first, _ForwardIterator __last,
	  _Predicate __pred)
{
  __first = cxx14::__find_if_not(__first, __last, __pred);
  if (__first == __last) return __first;
  _ForwardIterator __next = __first;
  while (++__next != __last)
    {
      if (__pred(*__next))
	{
	  cxx14::iter_swap(__first, __next);
	  ++__first;
	}
    }
  return __first;
}

template<typename _ForwardIterator, typename _Predicate>
bool
is_partitioned(_ForwardIterator __first, _ForwardIterator __last,
	       _Predicate __pred)
{
  __first = cxx14::__find_if_not(__first, __last, __pred);
  return cxx14::__find_if(__first, __last, __pred) == __last;
}

template<typename _ForwardIterator, typename _Predicate>
_ForwardIterator
partition_point(_ForwardIterator __first, _ForwardIterator __last,
		_Predicate __pred)
{
  typedef typename iterator_traits<_ForwardIterator>::difference_type _D;
  _D __len = cxx14::distance(__first, __last);
  while (__len > 0)
    {
      _D __half = __len >> 1;
      _ForwardIterator __middle = __first;
      cxx14::advance(__middle, __half);
      if (__pred(*__middle))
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

template<typename _InputIterator, typename _OutputIterator1,
	 typename _OutputIterator2, typename _Predicate>
pair<_OutputIterator1, _OutputIterator2>
partition_copy(_InputIterator __first, _InputIterator __last,
	       _OutputIterator1 __out_true, _OutputIterator2 __out_false,
	       _Predicate __pred)
{
  for (; __first != __last; ++__first)
    if (__pred(*__first))
      { *__out_true = *__first; ++__out_true; }
    else
      { *__out_false = *__first; ++__out_false; }
  return pair<_OutputIterator1, _OutputIterator2>(__out_true, __out_false);
}

template<typename _ForwardIterator, typename _Pointer, typename _Predicate,
	 typename _Distance>
_ForwardIterator
__stable_partition_adaptive(_ForwardIterator __first, _ForwardIterator __last,
			    _Predicate __pred, _Distance __len,
			    _Pointer __buffer, _Distance __buffer_size)
{
  if (__len == 1)
    return __first;

  if (__len <= __buffer_size)
    {
      _ForwardIterator __result1 = __first;
      _Pointer __result2 = __buffer;

      cxx14::__move_assign(*__result2, *__first);
      ++__result2;
      ++__first;
      for (; __first != __last; ++__first)
	if (__pred(*__first))
	  {
	    cxx14::__move_assign(*__result1, *__first);
	    ++__result1;
	  }
	else
	  {
	    cxx14::__move_assign(*__result2, *__first);
	    ++__result2;
	  }

      cxx14::__move(__buffer, __result2, __result1);
      return __result1;
    }

  _ForwardIterator __middle = __first;
  cxx14::advance(__middle, __len / 2);
  _ForwardIterator __left_split
    = cxx14::__stable_partition_adaptive(__first, __middle, __pred,
					 __len / 2, __buffer,
					 __buffer_size);
  _Distance __right_len = __len - __len / 2;
  _ForwardIterator __right_split
    = cxx14::__find_if_not_n(__middle, __right_len, __pred);

  if (__right_len)
    __right_split
      = cxx14::__stable_partition_adaptive(__right_split, __last, __pred,
					   __right_len,
					   __buffer, __buffer_size);

  cxx14::rotate(__left_split, __middle, __right_split);
  cxx14::advance(__left_split, cxx14::distance(__middle, __right_split));
  return __left_split;
}

template<typename _ForwardIterator, typename _Predicate>
_ForwardIterator
__stable_partition(_ForwardIterator __first, _ForwardIterator __last,
		   _Predicate __pred)
{
  __first = cxx14::__find_if_not(__first, __last, __pred);

  if (__first == __last)
    return __first;

  typedef typename iterator_traits<_ForwardIterator>::value_type _ValueType;
  typedef typename iterator_traits<_ForwardIterator>::difference_type _DistanceType;

  _Temporary_buffer<_ForwardIterator, _ValueType> __buf(__first, __last);
  return cxx14::__stable_partition_adaptive(__first, __last, __pred,
					    _DistanceType(__buf.requested_size()),
					    __buf.begin(),
					    _DistanceType(__buf.size()));
}

template<typename _ForwardIterator, typename _Predicate>
inline _ForwardIterator
stable_partition(_ForwardIterator __first, _ForwardIterator __last,
		 _Predicate __pred)
{
  return cxx14::__stable_partition(__first, __last, __pred);
}

template<typename _RandomAccessIterator, typename _Compare>
void
__move_median_to_first(_RandomAccessIterator __result,
		       _RandomAccessIterator __a, _RandomAccessIterator __b,
		       _RandomAccessIterator __c, _Compare __comp)
{
  if (__comp(*__a, *__b))
    {
      if (__comp(*__b, *__c)) cxx14::iter_swap(__result, __b);
      else if (__comp(*__a, *__c)) cxx14::iter_swap(__result, __c);
      else cxx14::iter_swap(__result, __a);
    }
  else if (__comp(*__a, *__c)) cxx14::iter_swap(__result, __a);
  else if (__comp(*__b, *__c)) cxx14::iter_swap(__result, __c);
  else cxx14::iter_swap(__result, __b);
}

template<typename _RandomAccessIterator, typename _Compare>
_RandomAccessIterator
__unguarded_partition(_RandomAccessIterator __first,
		      _RandomAccessIterator __last,
		      _RandomAccessIterator __pivot, _Compare __comp)
{
  while (true)
    {
      while (__comp(*__first, *__pivot))
	++__first;
      --__last;
      while (__comp(*__pivot, *__last))
	--__last;
      if (!(__first < __last))
	return __first;
      cxx14::iter_swap(__first, __last);
      ++__first;
    }
}

template<typename _RandomAccessIterator, typename _Compare>
inline _RandomAccessIterator
__unguarded_partition_pivot(_RandomAccessIterator __first,
			    _RandomAccessIterator __last, _Compare __comp)
{
  _RandomAccessIterator __mid = __first + (__last - __first) / 2;
  cxx14::__move_median_to_first(__first, __first + 1, __mid, __last - 1,
				__comp);
  return cxx14::__unguarded_partition(__first + 1, __last, __first, __comp);
}

template<typename _RandomAccessIterator, typename _Compare>
void
__unguarded_linear_insert(_RandomAccessIterator __last, _Compare __comp)
{
  typename iterator_traits<_RandomAccessIterator>::value_type __val(
      cxx14::__move_value(__last));
  _RandomAccessIterator __next = __last;
  --__next;
  while (__comp(__val, *__next))
    {
      cxx14::__move_assign(*__last, *__next);
      __last = __next;
      --__next;
    }
  cxx14::__move_assign(*__last, __val);
}

template<typename _RandomAccessIterator, typename _Compare>
void
__insertion_sort(_RandomAccessIterator __first,
		 _RandomAccessIterator __last, _Compare __comp)
{
  if (__first == __last) return;
  for (_RandomAccessIterator __i = __first + 1; __i != __last; ++__i)
    {
      if (__comp(*__i, *__first))
	{
	  typename iterator_traits<_RandomAccessIterator>::value_type __val(
	      cxx14::__move_value(__i));
	  cxx14::__move_backward(__first, __i, __i + 1);
	  cxx14::__move_assign(*__first, __val);
	}
      else
	cxx14::__unguarded_linear_insert(__i, __comp);
    }
}

template<typename _RandomAccessIterator, typename _Compare>
void
__unguarded_insertion_sort(_RandomAccessIterator __first,
			   _RandomAccessIterator __last, _Compare __comp)
{
  for (_RandomAccessIterator __i = __first; __i != __last; ++__i)
    cxx14::__unguarded_linear_insert(__i, __comp);
}

enum { _S_threshold = 16 };

template<typename _RandomAccessIterator, typename _Compare>
void
__final_insertion_sort(_RandomAccessIterator __first,
		       _RandomAccessIterator __last, _Compare __comp)
{
  if (__last - __first > _S_threshold)
    {
      cxx14::__insertion_sort(__first, __first + _S_threshold, __comp);
      cxx14::__unguarded_insertion_sort(__first + _S_threshold, __last, __comp);
    }
  else
    cxx14::__insertion_sort(__first, __last, __comp);
}

template<typename _RandomAccessIterator, typename _Size, typename _Compare>
void
__introsort_loop(_RandomAccessIterator __first, _RandomAccessIterator __last,
		 _Size __depth_limit, _Compare __comp)
{
  while (__last - __first > int(_S_threshold))
    {
      if (__depth_limit == 0)
	{
	  cxx14::__partial_sort(__first, __last, __last, __comp);
	  return;
	}
      --__depth_limit;
      _RandomAccessIterator __cut
	= cxx14::__unguarded_partition_pivot(__first, __last, __comp);
      cxx14::__introsort_loop(__cut, __last, __depth_limit, __comp);
      __last = __cut;
    }
}

template<typename _RandomAccessIterator, typename _Compare>
inline void
__sort(_RandomAccessIterator __first, _RandomAccessIterator __last,
       _Compare __comp)
{
  if (__first != __last)
    {
      cxx14::__introsort_loop(__first, __last,
			      cxx14::__lg(__last - __first) * 2, __comp);
      cxx14::__final_insertion_sort(__first, __last, __comp);
    }
}

template<typename _RandomAccessIterator>
void
__proxy_iter_swap(_RandomAccessIterator __a, _RandomAccessIterator __b)
{
  typedef typename iterator_traits<_RandomAccessIterator>::value_type _ValueType;
  _ValueType __x = *__a;
  _ValueType __y = *__b;
  *__a = __y;
  *__b = __x;
}

template<typename _RandomAccessIterator, typename _Compare>
void
__proxy_sift_down(_RandomAccessIterator __first,
                  typename iterator_traits<_RandomAccessIterator>::difference_type __start,
                  typename iterator_traits<_RandomAccessIterator>::difference_type __n,
                  _Compare __comp)
{
  typedef typename iterator_traits<_RandomAccessIterator>::difference_type _Diff;
  _Diff __root = __start;
  while (true)
    {
      _Diff __child = __root * 2 + 1;
      if (__child >= __n) return;
      if (__child + 1 < __n
          && __comp(*(__first + __child), *(__first + __child + 1)))
        ++__child;
      if (!__comp(*(__first + __root), *(__first + __child)))
        return;
      __proxy_iter_swap(__first + __root, __first + __child);
      __root = __child;
    }
}

template<typename _RandomAccessIterator, typename _Compare>
void
__proxy_sort(_RandomAccessIterator __first, _RandomAccessIterator __last,
             _Compare __comp)
{
  typedef typename iterator_traits<_RandomAccessIterator>::difference_type _Diff;
  const _Diff __n = __last - __first;
  for (_Diff __start = __n / 2; __start > 0; --__start)
    __proxy_sift_down(__first, __start - 1, __n, __comp);
  for (_Diff __end = __n; __end > 1; --__end)
    {
      __proxy_iter_swap(__first, __first + __end - 1);
      __proxy_sift_down(__first, 0, __end - 1, __comp);
    }
}

template<typename _RandomAccessIterator, typename _Compare>
inline void
__sort_dispatch(_RandomAccessIterator __first, _RandomAccessIterator __last,
                _Compare __comp, cxx14::true_type)
{ __proxy_sort(__first, __last, __comp); }

template<typename _RandomAccessIterator, typename _Compare>
inline void
__sort_dispatch(_RandomAccessIterator __first, _RandomAccessIterator __last,
                _Compare __comp, cxx14::false_type)
{ cxx14::__sort(__first, __last, __comp); }

template<typename _RandomAccessIterator>
inline void
sort(_RandomAccessIterator __first, _RandomAccessIterator __last)
{
  typedef typename iterator_traits<_RandomAccessIterator>::value_type _ValueType;
  typedef cxx14::integral_constant<bool,
      __is_proxy_reference<
          typename iterator_traits<_RandomAccessIterator>::reference>::value>
      _IsProxy;
  ::cxx14::container::less<_ValueType> __comp;
  cxx14::__sort_dispatch(__first, __last, __comp, _IsProxy());
}

template<typename _RandomAccessIterator, typename _Compare>
inline void
sort(_RandomAccessIterator __first, _RandomAccessIterator __last,
     _Compare __comp)
{
  typedef cxx14::integral_constant<bool,
      __is_proxy_reference<
          typename iterator_traits<_RandomAccessIterator>::reference>::value>
      _IsProxy;
  cxx14::__sort_dispatch(__first, __last, __comp, _IsProxy());
}

template<typename _RandomAccessIterator, typename _Compare>
void
__heap_select(_RandomAccessIterator __first, _RandomAccessIterator __middle,
	      _RandomAccessIterator __last, _Compare __comp)
{
  cxx14::__make_heap(__first, __middle, __comp);
  for (_RandomAccessIterator __i = __middle; __i < __last; ++__i)
    if (__comp(*__i, *__first))
      {
	typename iterator_traits<_RandomAccessIterator>::value_type __tmp(
	    cxx14::__move_value(__i));
	cxx14::__pop_heap(__first, __middle, __i, __tmp, __comp);
      }
}

template<typename _RandomAccessIterator, typename _Compare>
void
__partial_sort(_RandomAccessIterator __first, _RandomAccessIterator __middle,
	       _RandomAccessIterator __last, _Compare __comp)
{
  cxx14::__heap_select(__first, __middle, __last, __comp);
  cxx14::__sort_heap(__first, __middle, __comp);
}

template<typename _RandomAccessIterator, typename _Compare>
void
partial_sort(_RandomAccessIterator __first, _RandomAccessIterator __middle,
	     _RandomAccessIterator __last, _Compare __comp)
{
  if (__first == __middle) return;
  cxx14::__partial_sort(__first, __middle, __last, __comp);
}

template<typename _RandomAccessIterator>
inline void
partial_sort(_RandomAccessIterator __first, _RandomAccessIterator __middle,
	     _RandomAccessIterator __last)
{
  typedef typename iterator_traits<_RandomAccessIterator>::value_type _ValueType;
  ::cxx14::container::less<_ValueType> __comp;
  cxx14::partial_sort(__first, __middle, __last, __comp);
}

template<typename _InputIterator, typename _RandomAccessIterator,
	 typename _Compare>
_RandomAccessIterator
__partial_sort_copy(_InputIterator __first, _InputIterator __last,
		    _RandomAccessIterator __result_first,
		    _RandomAccessIterator __result_last, _Compare __comp)
{
  if (__result_first == __result_last) return __result_last;
  _RandomAccessIterator __result_real_last = __result_first;
  for (; __first != __last && __result_real_last != __result_last;
       ++__first, ++__result_real_last)
    *__result_real_last = *__first;
  cxx14::__make_heap(__result_first, __result_real_last, __comp);
  for (; __first != __last; ++__first)
    if (__comp(*__first, *__result_first))
      {
	typename iterator_traits<_RandomAccessIterator>::value_type __tmp = *__first;
	cxx14::__pop_heap(__result_first, __result_real_last, __result_first,
			  __tmp, __comp);
      }
  cxx14::__sort_heap(__result_first, __result_real_last, __comp);
  return __result_real_last;
}

template<typename _InputIterator, typename _RandomAccessIterator>
_RandomAccessIterator
partial_sort_copy(_InputIterator __first, _InputIterator __last,
		  _RandomAccessIterator __result_first,
		  _RandomAccessIterator __result_last)
{
  typedef typename iterator_traits<_RandomAccessIterator>::value_type _ValueType;
  ::cxx14::container::less<_ValueType> __comp;
  return cxx14::__partial_sort_copy(__first, __last, __result_first,
				    __result_last, __comp);
}

template<typename _InputIterator, typename _RandomAccessIterator,
	 typename _Compare>
_RandomAccessIterator
partial_sort_copy(_InputIterator __first, _InputIterator __last,
		  _RandomAccessIterator __result_first,
		  _RandomAccessIterator __result_last, _Compare __comp)
{ return cxx14::__partial_sort_copy(__first, __last, __result_first,
				    __result_last, __comp); }

template<typename _RandomAccessIterator, typename _Size, typename _Compare>
void
__introselect(_RandomAccessIterator __first, _RandomAccessIterator __nth,
	      _RandomAccessIterator __last, _Size __depth_limit,
	      _Compare __comp)
{
  while (__last - __first > 3)
    {
      if (__depth_limit == 0)
	{
	  cxx14::__heap_select(__first, __nth + 1, __last, __comp);
	  cxx14::iter_swap(__first, __nth);
	  return;
	}
      --__depth_limit;
      _RandomAccessIterator __cut
	= cxx14::__unguarded_partition_pivot(__first, __last, __comp);
      if (__cut <= __nth)
	__first = __cut;
      else
	__last = __cut;
    }
  cxx14::__insertion_sort(__first, __last, __comp);
}

template<typename _RandomAccessIterator>
inline void
nth_element(_RandomAccessIterator __first, _RandomAccessIterator __nth,
	    _RandomAccessIterator __last)
{
  if (__first == __last || __nth == __last) return;
  typedef typename iterator_traits<_RandomAccessIterator>::value_type _ValueType;
  ::cxx14::container::less<_ValueType> __comp;
  cxx14::__introselect(__first, __nth, __last,
		       cxx14::__lg(__last - __first) * 2, __comp);
}

template<typename _RandomAccessIterator, typename _Compare>
inline void
nth_element(_RandomAccessIterator __first, _RandomAccessIterator __nth,
	    _RandomAccessIterator __last, _Compare __comp)
{
  if (__first == __last || __nth == __last) return;
  cxx14::__introselect(__first, __nth, __last,
		       cxx14::__lg(__last - __first) * 2, __comp);
}

template<typename _ForwardIterator>
_ForwardIterator
is_sorted_until(_ForwardIterator __first, _ForwardIterator __last)
{
  typedef typename iterator_traits<_ForwardIterator>::value_type _ValueType;
  ::cxx14::container::less<_ValueType> __comp;
  return cxx14::__is_sorted_until(__first, __last, __comp);
}

template<typename _ForwardIterator, typename _Compare>
_ForwardIterator
__is_sorted_until(_ForwardIterator __first, _ForwardIterator __last,
		  _Compare __comp)
{
  if (__first == __last) return __last;
  _ForwardIterator __next = __first;
  for (++__next; __next != __last; __first = __next, ++__next)
    if (__comp(*__next, *__first))
      return __next;
  return __next;
}

template<typename _ForwardIterator, typename _Compare>
inline _ForwardIterator
is_sorted_until(_ForwardIterator __first, _ForwardIterator __last,
		_Compare __comp)
{ return cxx14::__is_sorted_until(__first, __last, __comp); }

template<typename _ForwardIterator>
inline bool
is_sorted(_ForwardIterator __first, _ForwardIterator __last)
{ return cxx14::is_sorted_until(__first, __last) == __last; }

template<typename _ForwardIterator, typename _Compare>
inline bool
is_sorted(_ForwardIterator __first, _ForwardIterator __last, _Compare __comp)
{ return cxx14::is_sorted_until(__first, __last, __comp) == __last; }

template<typename _BidirectionalIterator, typename _Compare>
void __inplace_merge(_BidirectionalIterator, _BidirectionalIterator,
		     _BidirectionalIterator, _Compare);
template<typename _RandomAccessIterator, typename _Compare>
void __stable_sort(_RandomAccessIterator, _RandomAccessIterator, _Compare);

template<typename _BidirectionalIterator, typename _Distance,
	 typename _Compare>
void
__merge_without_buffer(_BidirectionalIterator __first,
		       _BidirectionalIterator __middle,
		       _BidirectionalIterator __last,
		       _Distance __len1, _Distance __len2, _Compare __comp)
{
  if (__len1 == 0 || __len2 == 0) return;
  if (__len1 + __len2 == 2)
    {
      if (__comp(*__middle, *__first))
	cxx14::iter_swap(__first, __middle);
      return;
    }
  _BidirectionalIterator __first_cut = __first;
  _BidirectionalIterator __second_cut = __middle;
  _Distance __len11 = 0;
  _Distance __len22 = 0;
  if (__len1 > __len2)
    {
      __len11 = __len1 / 2;
      cxx14::advance(__first_cut, __len11);
      __second_cut = cxx14::lower_bound(__middle, __last, *__first_cut, __comp);
      __len22 = cxx14::distance(__middle, __second_cut);
    }
  else
    {
      __len22 = __len2 / 2;
      cxx14::advance(__second_cut, __len22);
      __first_cut = cxx14::upper_bound(__first, __middle, *__second_cut, __comp);
      __len11 = cxx14::distance(__first, __first_cut);
    }
  _BidirectionalIterator __new_middle
    = cxx14::rotate(__first_cut, __middle, __second_cut);
  cxx14::__merge_without_buffer(__first, __first_cut, __new_middle,
				__len11, __len22, __comp);
  cxx14::__merge_without_buffer(__new_middle, __second_cut, __last,
				__len1 - __len11, __len2 - __len22, __comp);
}

template<typename _InputIterator1, typename _InputIterator2,
	 typename _OutputIterator, typename _Compare>
_OutputIterator
__move_merge(_InputIterator1 __first1, _InputIterator1 __last1,
	     _InputIterator2 __first2, _InputIterator2 __last2,
	     _OutputIterator __result, _Compare __comp)
{
  while (__first1 != __last1 && __first2 != __last2)
    {
      if (__comp(*__first2, *__first1))
	{
	  cxx14::__move_assign(*__result, *__first2);
	  ++__first2;
	}
      else
	{
	  cxx14::__move_assign(*__result, *__first1);
	  ++__first1;
	}
      ++__result;
    }
  return cxx14::__move(__first2, __last2,
		       cxx14::__move(__first1, __last1, __result));
}

template<typename _BidirectionalIterator1, typename _BidirectionalIterator2,
	 typename _BidirectionalIterator3, typename _Compare>
_BidirectionalIterator3
__move_merge_backward(_BidirectionalIterator1 __first1, _BidirectionalIterator1 __last1,
		      _BidirectionalIterator2 __first2, _BidirectionalIterator2 __last2,
		      _BidirectionalIterator3 __result, _Compare __comp)
{
  if (__first1 == __last1) return cxx14::__move_backward(__first2, __last2, __result);
  if (__first2 == __last2) return __result;
  --__last1; --__last2;
  while (true)
    {
      if (__comp(*__last2, *__last1))
	{
	  --__result; cxx14::__move_assign(*__result, *__last1);
	  if (__first1 == __last1)
	    return cxx14::__move_backward(__first2, ++__last2, __result);
	  --__last1;
	}
      else
	{
	  --__result; cxx14::__move_assign(*__result, *__last2);
	  if (__first2 == __last2) return __result;
	  --__last2;
	}
    }
}

template<typename _BidirectionalIterator, typename _Distance,
	 typename _Pointer, typename _Compare>
void
__merge_adaptive(_BidirectionalIterator __first,
		 _BidirectionalIterator __middle,
		 _BidirectionalIterator __last,
		 _Distance __len1, _Distance __len2,
		 _Pointer __buffer, _Distance __buffer_size, _Compare __comp)
{
  if (__len1 <= __len2 && __len1 <= __buffer_size)
    {
      _Pointer __buffer_end = cxx14::__move(__first, __middle, __buffer);
      cxx14::__move_merge(__buffer, __buffer_end, __middle, __last, __first,
			  __comp);
    }
  else if (__len2 <= __buffer_size)
    {
      _Pointer __buffer_end = cxx14::__move(__middle, __last, __buffer);
      cxx14::__move_merge_backward(__first, __middle, __buffer,
				   __buffer_end, __last, __comp);
    }
  else
    cxx14::__merge_without_buffer(__first, __middle, __last, __len1, __len2,
				  __comp);
}

template<typename _InputIterator, typename _OutputIterator, typename _Compare>
_OutputIterator
__copy_merge(_InputIterator __first1, _InputIterator __last1,
	     _InputIterator __first2, _InputIterator __last2,
	     _OutputIterator __result, _Compare __comp)
{
  while (__first1 != __last1 && __first2 != __last2)
    {
      if (__comp(*__first2, *__first1))
	{
	  *__result = *__first2;
	  ++__first2;
	}
      else
	{
	  *__result = *__first1;
	  ++__first1;
	}
      ++__result;
    }
  return cxx14::copy(__first2, __last2, cxx14::copy(__first1, __last1,
						    __result));
}

template<typename _RandomAccessIterator1, typename _RandomAccessIterator2,
	 typename _Distance, typename _Compare>
void
__merge_sort_loop(_RandomAccessIterator1 __first,
		  _RandomAccessIterator1 __last,
		  _RandomAccessIterator2 __result, _Distance __step_size,
		  _Compare __comp)
{
  const _Distance __two_step = 2 * __step_size;

  while (__last - __first >= __two_step)
    {
      __result = cxx14::__move_merge(__first, __first + __step_size,
				     __first + __step_size,
				     __first + __two_step,
				     __result, __comp);
      __first += __two_step;
    }
  __step_size = (cxx14::min)(_Distance(__last - __first), __step_size);

  cxx14::__move_merge(__first, __first + __step_size,
		      __first + __step_size, __last, __result, __comp);
}

template<typename _RandomAccessIterator, typename _Distance,
	 typename _Compare>
void
__chunk_insertion_sort(_RandomAccessIterator __first,
		       _RandomAccessIterator __last,
		       _Distance __chunk_size, _Compare __comp)
{
  while (__last - __first >= __chunk_size)
    {
      cxx14::__insertion_sort(__first, __first + __chunk_size, __comp);
      __first += __chunk_size;
    }
  cxx14::__insertion_sort(__first, __last, __comp);
}

enum { _S_chunk_size = 7 };

template<typename _RandomAccessIterator, typename _Pointer, typename _Compare>
void
__merge_sort_with_buffer(_RandomAccessIterator __first,
			 _RandomAccessIterator __last,
			 _Pointer __buffer, _Compare __comp)
{
  typedef typename iterator_traits<_RandomAccessIterator>::difference_type
    _Distance;

  const _Distance __len = __last - __first;
  const _Pointer __buffer_last = __buffer + __len;

  _Distance __step_size = _S_chunk_size;
  cxx14::__chunk_insertion_sort(__first, __last, __step_size, __comp);

  while (__step_size < __len)
    {
      cxx14::__merge_sort_loop(__first, __last, __buffer,
			       __step_size, __comp);
      __step_size *= 2;
      cxx14::__merge_sort_loop(__buffer, __buffer_last, __first,
			       __step_size, __comp);
      __step_size *= 2;
    }
}

template<typename _RandomAccessIterator, typename _Compare>
void
__inplace_stable_sort(_RandomAccessIterator __first,
		      _RandomAccessIterator __last, _Compare __comp)
{
  if (__last - __first < 15)
    {
      cxx14::__insertion_sort(__first, __last, __comp);
      return;
    }
  _RandomAccessIterator __middle = __first + (__last - __first) / 2;
  cxx14::__inplace_stable_sort(__first, __middle, __comp);
  cxx14::__inplace_stable_sort(__middle, __last, __comp);
  cxx14::__merge_without_buffer(__first, __middle, __last,
				__middle - __first,
				__last - __middle,
				__comp);
}

template<typename _BidirectionalIterator>
void
__inplace_merge(_BidirectionalIterator __first,
		_BidirectionalIterator __middle,
		_BidirectionalIterator __last)
{
  typedef typename iterator_traits<_BidirectionalIterator>::value_type _ValueType;
  cxx14::__inplace_merge(__first, __middle, __last,
			 ::cxx14::container::less<_ValueType>());
}

template<typename _BidirectionalIterator>
inline void
inplace_merge(_BidirectionalIterator __first, _BidirectionalIterator __middle,
	      _BidirectionalIterator __last)
{ cxx14::__inplace_merge(__first, __middle, __last); }

template<typename _BidirectionalIterator, typename _Compare>
void
__inplace_merge(_BidirectionalIterator __first,
		_BidirectionalIterator __middle,
		_BidirectionalIterator __last,
		_Compare __comp)
{
  typedef typename iterator_traits<_BidirectionalIterator>::difference_type _Distance;
  typedef typename iterator_traits<_BidirectionalIterator>::value_type _ValueType;

  if (__first == __middle || __middle == __last)
    return;

  const _Distance __len1 = cxx14::distance(__first, __middle);
  const _Distance __len2 = cxx14::distance(__middle, __last);

  _Temporary_buffer<_BidirectionalIterator, _ValueType> __buf(__first, __last);
  if (__buf.begin() == 0)
    cxx14::__merge_without_buffer(__first, __middle, __last, __len1, __len2,
				  __comp);
  else
    cxx14::__merge_adaptive(__first, __middle, __last, __len1, __len2,
			    __buf.begin(), _Distance(__buf.size()), __comp);
}

template<typename _BidirectionalIterator, typename _Compare>
inline void
inplace_merge(_BidirectionalIterator __first, _BidirectionalIterator __middle,
	      _BidirectionalIterator __last, _Compare __comp)
{ cxx14::__inplace_merge(__first, __middle, __last, __comp); }

template<typename _RandomAccessIterator, typename _Compare>
void
__stable_sort_adaptive(_RandomAccessIterator __first,
		       _RandomAccessIterator __last,
		       typename iterator_traits<_RandomAccessIterator>::value_type* __buffer,
		       typename iterator_traits<_RandomAccessIterator>::difference_type __buffer_size,
		       _Compare __comp)
{
  typedef typename iterator_traits<_RandomAccessIterator>::difference_type _Distance;
  _Distance __len = (__last - __first + 1) / 2;
  _RandomAccessIterator __middle = __first + __len;
  if (__len > __buffer_size)
    {
      cxx14::__stable_sort_adaptive(__first, __middle, __buffer, __buffer_size,
				    __comp);
      cxx14::__stable_sort_adaptive(__middle, __last, __buffer, __buffer_size,
				    __comp);
    }
  else
    {
      cxx14::__merge_sort_with_buffer(__first, __middle, __buffer, __comp);
      cxx14::__merge_sort_with_buffer(__middle, __last, __buffer, __comp);
    }
  cxx14::__merge_adaptive(__first, __middle, __last,
			  __middle - __first, __last - __middle,
			  __buffer, __buffer_size, __comp);
}

template<typename _RandomAccessIterator>
void
__stable_sort(_RandomAccessIterator __first, _RandomAccessIterator __last)
{
  typedef typename iterator_traits<_RandomAccessIterator>::value_type _ValueType;
  cxx14::__stable_sort(__first, __last, ::cxx14::container::less<_ValueType>());
}

template<typename _RandomAccessIterator, typename _Compare>
void
__stable_sort(_RandomAccessIterator __first, _RandomAccessIterator __last,
	      _Compare __comp)
{
  typedef typename iterator_traits<_RandomAccessIterator>::value_type _ValueType;
  typedef typename iterator_traits<_RandomAccessIterator>::difference_type _Distance;

  _Temporary_buffer<_RandomAccessIterator, _ValueType> __buf(__first, __last);

  if (__buf.begin() == 0)
    cxx14::__inplace_stable_sort(__first, __last, __comp);
  else
    cxx14::__stable_sort_adaptive(__first, __last, __buf.begin(),
				  _Distance(__buf.size()), __comp);
}

template<typename _RandomAccessIterator>
inline void
stable_sort(_RandomAccessIterator __first, _RandomAccessIterator __last)
{ cxx14::__stable_sort(__first, __last); }

template<typename _RandomAccessIterator, typename _Compare>
inline void
stable_sort(_RandomAccessIterator __first, _RandomAccessIterator __last,
	    _Compare __comp)
{ cxx14::__stable_sort(__first, __last, __comp); }

template<typename _RandomAccessIterator, typename _Compare>
_RandomAccessIterator
__is_heap_until(_RandomAccessIterator __first, _RandomAccessIterator __last,
		_Compare __comp)
{
  typedef typename iterator_traits<_RandomAccessIterator>::difference_type _Distance;
  _Distance __parent = 0;
  for (_Distance __child = 1; __child < __last - __first; ++__child)
    {
      if (__child & 1)
	__parent = (__child - 1) / 2;
      if (__comp(__first[__parent], __first[__child]))
	return __first + __child;
    }
  return __last;
}

template<typename _RandomAccessIterator>
inline _RandomAccessIterator
is_heap_until(_RandomAccessIterator __first, _RandomAccessIterator __last)
{
  typedef typename iterator_traits<_RandomAccessIterator>::value_type _ValueType;
  ::cxx14::container::less<_ValueType> __comp;
  return cxx14::__is_heap_until(__first, __last, __comp);
}

template<typename _RandomAccessIterator, typename _Compare>
inline _RandomAccessIterator
is_heap_until(_RandomAccessIterator __first, _RandomAccessIterator __last,
	      _Compare __comp)
{ return cxx14::__is_heap_until(__first, __last, __comp); }

template<typename _RandomAccessIterator>
inline bool
is_heap(_RandomAccessIterator __first, _RandomAccessIterator __last)
{ return cxx14::is_heap_until(__first, __last) == __last; }

template<typename _RandomAccessIterator, typename _Compare>
inline bool
is_heap(_RandomAccessIterator __first, _RandomAccessIterator __last,
	_Compare __comp)
{ return cxx14::is_heap_until(__first, __last, __comp) == __last; }

template<typename _InputIterator1, typename _InputIterator2,
	 typename _OutputIterator, typename _Compare>
_OutputIterator
__merge(_InputIterator1 __first1, _InputIterator1 __last1,
	_InputIterator2 __first2, _InputIterator2 __last2,
	_OutputIterator __result, _Compare __comp)
{
  while (__first1 != __last1 && __first2 != __last2)
    {
      if (__comp(*__first2, *__first1))
	{ *__result = *__first2; ++__first2; }
      else
	{ *__result = *__first1; ++__first1; }
      ++__result;
    }
  return cxx14::copy(__first2, __last2, cxx14::copy(__first1, __last1, __result));
}

template<typename _InputIterator1, typename _InputIterator2,
	 typename _OutputIterator>
inline _OutputIterator
merge(_InputIterator1 __first1, _InputIterator1 __last1,
      _InputIterator2 __first2, _InputIterator2 __last2,
      _OutputIterator __result)
{
  cxx14::__less_hetero __comp;
  return cxx14::__merge(__first1, __last1, __first2, __last2, __result, __comp);
}

template<typename _InputIterator1, typename _InputIterator2,
	 typename _OutputIterator, typename _Compare>
inline _OutputIterator
merge(_InputIterator1 __first1, _InputIterator1 __last1,
      _InputIterator2 __first2, _InputIterator2 __last2,
      _OutputIterator __result, _Compare __comp)
{ return cxx14::__merge(__first1, __last1, __first2, __last2, __result, __comp); }

template<typename _BidirectionalIterator1, typename _BidirectionalIterator2,
	 typename _BidirectionalIterator3, typename _Compare>
_BidirectionalIterator3
__merge_backward(_BidirectionalIterator1 __first1,
		 _BidirectionalIterator1 __last1,
		 _BidirectionalIterator2 __first2,
		 _BidirectionalIterator2 __last2,
		 _BidirectionalIterator3 __result, _Compare __comp)
{
  if (__first1 == __last1) return cxx14::copy_backward(__first2, __last2, __result);
  if (__first2 == __last2) return cxx14::copy_backward(__first1, __last1, __result);
  --__last1; --__last2;
  while (true)
    {
      if (__comp(*__last2, *__last1))
	{
	  *--__result = *__last1;
	  if (__first1 == __last1)
	    return cxx14::copy_backward(__first2, ++__last2, __result);
	  --__last1;
	}
      else
	{
	  *--__result = *__last2;
	  if (__first2 == __last2)
	    return cxx14::copy_backward(__first1, ++__last1, __result);
	  --__last2;
	}
    }
}

template<typename _InputIterator1, typename _InputIterator2,
	 typename _Compare>
bool
__includes(_InputIterator1 __first1, _InputIterator1 __last1,
	   _InputIterator2 __first2, _InputIterator2 __last2,
	   _Compare __comp)
{
  while (__first1 != __last1 && __first2 != __last2)
    if (__comp(*__first2, *__first1))
      return false;
    else if (__comp(*__first1, *__first2))
      ++__first1;
    else
      { ++__first1; ++__first2; }
  return __first2 == __last2;
}

template<typename _InputIterator1, typename _InputIterator2>
inline bool
includes(_InputIterator1 __first1, _InputIterator1 __last1,
	 _InputIterator2 __first2, _InputIterator2 __last2)
{
  cxx14::__less_hetero __comp;
  return cxx14::__includes(__first1, __last1, __first2, __last2, __comp);
}

template<typename _InputIterator1, typename _InputIterator2,
	 typename _Compare>
inline bool
includes(_InputIterator1 __first1, _InputIterator1 __last1,
	 _InputIterator2 __first2, _InputIterator2 __last2, _Compare __comp)
{ return cxx14::__includes(__first1, __last1, __first2, __last2, __comp); }

template<typename _InputIterator1, typename _InputIterator2,
	 typename _OutputIterator, typename _Compare>
_OutputIterator
__set_union(_InputIterator1 __first1, _InputIterator1 __last1,
	    _InputIterator2 __first2, _InputIterator2 __last2,
	    _OutputIterator __result, _Compare __comp)
{
  while (__first1 != __last1 && __first2 != __last2)
    {
      if (__comp(*__first1, *__first2))
	{ *__result = *__first1; ++__first1; }
      else if (__comp(*__first2, *__first1))
	{ *__result = *__first2; ++__first2; }
      else
	{ *__result = *__first1; ++__first1; ++__first2; }
      ++__result;
    }
  return cxx14::copy(__first2, __last2, cxx14::copy(__first1, __last1, __result));
}

template<typename _InputIterator1, typename _InputIterator2,
	 typename _OutputIterator>
inline _OutputIterator
set_union(_InputIterator1 __first1, _InputIterator1 __last1,
	  _InputIterator2 __first2, _InputIterator2 __last2,
	  _OutputIterator __result)
{
  cxx14::__less_hetero __comp;
  return cxx14::__set_union(__first1, __last1, __first2, __last2,
			    __result, __comp);
}

template<typename _InputIterator1, typename _InputIterator2,
	 typename _OutputIterator, typename _Compare>
inline _OutputIterator
set_union(_InputIterator1 __first1, _InputIterator1 __last1,
	  _InputIterator2 __first2, _InputIterator2 __last2,
	  _OutputIterator __result, _Compare __comp)
{ return cxx14::__set_union(__first1, __last1, __first2, __last2,
			    __result, __comp); }

template<typename _InputIterator1, typename _InputIterator2,
	 typename _OutputIterator, typename _Compare>
_OutputIterator
__set_intersection(_InputIterator1 __first1, _InputIterator1 __last1,
		   _InputIterator2 __first2, _InputIterator2 __last2,
		   _OutputIterator __result, _Compare __comp)
{
  while (__first1 != __last1 && __first2 != __last2)
    if (__comp(*__first1, *__first2))
      ++__first1;
    else if (__comp(*__first2, *__first1))
      ++__first2;
    else
      { *__result = *__first1; ++__first1; ++__first2; ++__result; }
  return __result;
}

template<typename _InputIterator1, typename _InputIterator2,
	 typename _OutputIterator>
inline _OutputIterator
set_intersection(_InputIterator1 __first1, _InputIterator1 __last1,
		 _InputIterator2 __first2, _InputIterator2 __last2,
		 _OutputIterator __result)
{
  cxx14::__less_hetero __comp;
  return cxx14::__set_intersection(__first1, __last1, __first2, __last2,
				   __result, __comp);
}

template<typename _InputIterator1, typename _InputIterator2,
	 typename _OutputIterator, typename _Compare>
inline _OutputIterator
set_intersection(_InputIterator1 __first1, _InputIterator1 __last1,
		 _InputIterator2 __first2, _InputIterator2 __last2,
		 _OutputIterator __result, _Compare __comp)
{ return cxx14::__set_intersection(__first1, __last1, __first2, __last2,
				   __result, __comp); }

template<typename _InputIterator1, typename _InputIterator2,
	 typename _OutputIterator, typename _Compare>
_OutputIterator
__set_difference(_InputIterator1 __first1, _InputIterator1 __last1,
		 _InputIterator2 __first2, _InputIterator2 __last2,
		 _OutputIterator __result, _Compare __comp)
{
  while (__first1 != __last1 && __first2 != __last2)
    if (__comp(*__first1, *__first2))
      { *__result = *__first1; ++__first1; ++__result; }
    else if (__comp(*__first2, *__first1))
      ++__first2;
    else
      { ++__first1; ++__first2; }
  return cxx14::copy(__first1, __last1, __result);
}

template<typename _InputIterator1, typename _InputIterator2,
	 typename _OutputIterator>
inline _OutputIterator
set_difference(_InputIterator1 __first1, _InputIterator1 __last1,
	       _InputIterator2 __first2, _InputIterator2 __last2,
	       _OutputIterator __result)
{
  cxx14::__less_hetero __comp;
  return cxx14::__set_difference(__first1, __last1, __first2, __last2,
				 __result, __comp);
}

template<typename _InputIterator1, typename _InputIterator2,
	 typename _OutputIterator, typename _Compare>
inline _OutputIterator
set_difference(_InputIterator1 __first1, _InputIterator1 __last1,
	       _InputIterator2 __first2, _InputIterator2 __last2,
	       _OutputIterator __result, _Compare __comp)
{ return cxx14::__set_difference(__first1, __last1, __first2, __last2,
				 __result, __comp); }

template<typename _InputIterator1, typename _InputIterator2,
	 typename _OutputIterator, typename _Compare>
_OutputIterator
__set_symmetric_difference(_InputIterator1 __first1, _InputIterator1 __last1,
			   _InputIterator2 __first2, _InputIterator2 __last2,
			   _OutputIterator __result, _Compare __comp)
{
  while (__first1 != __last1 && __first2 != __last2)
    if (__comp(*__first1, *__first2))
      { *__result = *__first1; ++__first1; ++__result; }
    else if (__comp(*__first2, *__first1))
      { *__result = *__first2; ++__first2; ++__result; }
    else
      { ++__first1; ++__first2; }
  return cxx14::copy(__first2, __last2, cxx14::copy(__first1, __last1, __result));
}

template<typename _InputIterator1, typename _InputIterator2,
	 typename _OutputIterator>
inline _OutputIterator
set_symmetric_difference(_InputIterator1 __first1, _InputIterator1 __last1,
			 _InputIterator2 __first2, _InputIterator2 __last2,
			 _OutputIterator __result)
{
  cxx14::__less_hetero __comp;
  return cxx14::__set_symmetric_difference(__first1, __last1, __first2,
					   __last2, __result, __comp);
}

template<typename _InputIterator1, typename _InputIterator2,
	 typename _OutputIterator, typename _Compare>
inline _OutputIterator
set_symmetric_difference(_InputIterator1 __first1, _InputIterator1 __last1,
			 _InputIterator2 __first2, _InputIterator2 __last2,
			 _OutputIterator __result, _Compare __comp)
{ return cxx14::__set_symmetric_difference(__first1, __last1, __first2,
					   __last2, __result, __comp); }

template<typename _ForwardIterator>
CXX14_DETAIL_CONSTEXPR _ForwardIterator
min_element(_ForwardIterator __first, _ForwardIterator __last)
{
  if (__first == __last) return __last;
  _ForwardIterator __result = __first;
  while (++__first != __last)
    if (*__first < *__result)
      __result = __first;
  return __result;
}

template<typename _ForwardIterator, typename _Compare>
CXX14_DETAIL_CONSTEXPR _ForwardIterator
min_element(_ForwardIterator __first, _ForwardIterator __last,
	    _Compare __comp)
{
  if (__first == __last) return __last;
  _ForwardIterator __result = __first;
  while (++__first != __last)
    if (__comp(*__first, *__result))
      __result = __first;
  return __result;
}

template<typename _ForwardIterator>
CXX14_DETAIL_CONSTEXPR _ForwardIterator
max_element(_ForwardIterator __first, _ForwardIterator __last)
{
  if (__first == __last) return __last;
  _ForwardIterator __result = __first;
  while (++__first != __last)
    if (*__result < *__first)
      __result = __first;
  return __result;
}

template<typename _ForwardIterator, typename _Compare>
CXX14_DETAIL_CONSTEXPR _ForwardIterator
max_element(_ForwardIterator __first, _ForwardIterator __last,
	    _Compare __comp)
{
  if (__first == __last) return __last;
  _ForwardIterator __result = __first;
  while (++__first != __last)
    if (__comp(*__result, *__first))
      __result = __first;
  return __result;
}

template<typename _ForwardIterator>
CXX14_DETAIL_CONSTEXPR pair<_ForwardIterator, _ForwardIterator>
minmax_element(_ForwardIterator __first, _ForwardIterator __last)
{
  typedef typename iterator_traits<_ForwardIterator>::value_type _ValueType;
  ::cxx14::container::less<_ValueType> __comp;
  return cxx14::__minmax_element(__first, __last, __comp);
}

template<typename _ForwardIterator, typename _Compare>
CXX14_DETAIL_CONSTEXPR pair<_ForwardIterator, _ForwardIterator>
__minmax_element(_ForwardIterator __first, _ForwardIterator __last,
		 _Compare __comp)
{
  pair<_ForwardIterator, _ForwardIterator> __result(__first, __first);
  if (__first == __last || ++__first == __last) return __result;
  if (__comp(*__first, *__result.first)) __result.first = __first;
  else __result.second = __first;
  while (++__first != __last)
    {
      _ForwardIterator __i = __first;
      if (++__first == __last)
	{
	  if (__comp(*__i, *__result.first)) __result.first = __i;
	  else if (!__comp(*__i, *__result.second)) __result.second = __i;
	  break;
	}
      else
	{
	  if (__comp(*__first, *__i))
	    {
	      if (__comp(*__first, *__result.first)) __result.first = __first;
	      if (!__comp(*__i, *__result.second)) __result.second = __i;
	    }
	  else
	    {
	      if (__comp(*__i, *__result.first)) __result.first = __i;
	      if (!__comp(*__first, *__result.second)) __result.second = __first;
	    }
	}
    }
  return __result;
}

template<typename _ForwardIterator, typename _Compare>
CXX14_DETAIL_CONSTEXPR inline pair<_ForwardIterator, _ForwardIterator>
minmax_element(_ForwardIterator __first, _ForwardIterator __last,
	       _Compare __comp)
{ return cxx14::__minmax_element(__first, __last, __comp); }

template<typename _Tp>
CXX14_DETAIL_CONSTEXPR inline pair<const _Tp&, const _Tp&>
minmax(const _Tp& __a, const _Tp& __b)
{
  return __b < __a ? pair<const _Tp&, const _Tp&>(__b, __a)
		   : pair<const _Tp&, const _Tp&>(__a, __b);
}

template<typename _Tp, typename _Compare>
CXX14_DETAIL_CONSTEXPR inline pair<const _Tp&, const _Tp&>
minmax(const _Tp& __a, const _Tp& __b, _Compare __comp)
{
  return __comp(__b, __a) ? pair<const _Tp&, const _Tp&>(__b, __a)
			  : pair<const _Tp&, const _Tp&>(__a, __b);
}

template<typename _BidirectionalIterator, typename _Compare>
bool
__next_permutation(_BidirectionalIterator __first,
		   _BidirectionalIterator __last, _Compare __comp)
{
  if (__first == __last) return false;
  _BidirectionalIterator __i = __first;
  ++__i;
  if (__i == __last) return false;
  __i = __last;
  --__i;
  while (true)
    {
      _BidirectionalIterator __ii = __i;
      --__i;
      if (__comp(*__i, *__ii))
	{
	  _BidirectionalIterator __j = __last;
	  while (!__comp(*__i, *--__j)) { }
	  cxx14::iter_swap(__i, __j);
	  cxx14::reverse(__ii, __last);
	  return true;
	}
      if (__i == __first)
	{
	  cxx14::reverse(__first, __last);
	  return false;
	}
    }
}

template<typename _BidirectionalIterator>
inline bool
next_permutation(_BidirectionalIterator __first,
		 _BidirectionalIterator __last)
{
  typedef typename iterator_traits<_BidirectionalIterator>::value_type _ValueType;
  ::cxx14::container::less<_ValueType> __comp;
  return cxx14::__next_permutation(__first, __last, __comp);
}

template<typename _BidirectionalIterator, typename _Compare>
inline bool
next_permutation(_BidirectionalIterator __first,
		 _BidirectionalIterator __last, _Compare __comp)
{ return cxx14::__next_permutation(__first, __last, __comp); }

template<typename _BidirectionalIterator, typename _Compare>
bool
__prev_permutation(_BidirectionalIterator __first,
		   _BidirectionalIterator __last, _Compare __comp)
{
  if (__first == __last) return false;
  _BidirectionalIterator __i = __first;
  ++__i;
  if (__i == __last) return false;
  __i = __last;
  --__i;
  while (true)
    {
      _BidirectionalIterator __ii = __i;
      --__i;
      if (__comp(*__ii, *__i))
	{
	  _BidirectionalIterator __j = __last;
	  while (!__comp(*--__j, *__i)) { }
	  cxx14::iter_swap(__i, __j);
	  cxx14::reverse(__ii, __last);
	  return true;
	}
      if (__i == __first)
	{
	  cxx14::reverse(__first, __last);
	  return false;
	}
    }
}

template<typename _BidirectionalIterator>
inline bool
prev_permutation(_BidirectionalIterator __first,
		 _BidirectionalIterator __last)
{
  typedef typename iterator_traits<_BidirectionalIterator>::value_type _ValueType;
  ::cxx14::container::less<_ValueType> __comp;
  return cxx14::__prev_permutation(__first, __last, __comp);
}

template<typename _BidirectionalIterator, typename _Compare>
inline bool
prev_permutation(_BidirectionalIterator __first,
		 _BidirectionalIterator __last, _Compare __comp)
{ return cxx14::__prev_permutation(__first, __last, __comp); }

}

#include <cxx14/algorithm/numeric.hpp>

CXX14_DIAGNOSTIC_POP_MSVC()
#endif
