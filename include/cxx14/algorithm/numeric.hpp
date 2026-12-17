#ifndef CXX14_ALGORITHM_NUMERIC_HPP
// 版权与许可 —— 本文件改造自 GCC 6.4 libstdc++ bits/stl_numeric.h、<numeric>（third_party 只读参考），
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
#define CXX14_ALGORITHM_NUMERIC_HPP 1

// cxx14/algorithm/numeric.hpp —— <numeric> 公开面（GCC 6.4 bits/stl_numeric.h 改造）
//
// 来源：bits/stl_numeric.h（C++14 分支）。保留 GCC 的算法结构与参数名：
// accumulate(2 形态) / inner_product(2 形态) / partial_sum(2 形态) /
// adjacent_difference(2 形态) / iota。
// C++98 词汇替换：constexpr/noexcept 去掉；无 std::move（C++98 拷贝语义）；
// initializer_list 重载不做；C++17 并行/reduce/transform_reduce 不做。

#include <cxx14/container/container.hpp>

namespace cxx14
{

template<typename _InputIterator, typename _Tp>
_Tp
accumulate(_InputIterator __first, _InputIterator __last, _Tp __init)
{
  for (; __first != __last; ++__first)
    __init = __init + *__first;
  return __init;
}

template<typename _InputIterator, typename _Tp, typename _BinaryOperation>
_Tp
accumulate(_InputIterator __first, _InputIterator __last, _Tp __init,
	   _BinaryOperation __binary_op)
{
  for (; __first != __last; ++__first)
    __init = __binary_op(__init, *__first);
  return __init;
}

template<typename _InputIterator1, typename _InputIterator2, typename _Tp>
_Tp
inner_product(_InputIterator1 __first1, _InputIterator1 __last1,
	      _InputIterator2 __first2, _Tp __init)
{
  for (; __first1 != __last1; ++__first1, ++__first2)
    __init = __init + (*__first1 * *__first2);
  return __init;
}

template<typename _InputIterator1, typename _InputIterator2, typename _Tp,
	 typename _BinaryOperation1, typename _BinaryOperation2>
_Tp
inner_product(_InputIterator1 __first1, _InputIterator1 __last1,
	      _InputIterator2 __first2, _Tp __init,
	      _BinaryOperation1 __binary_op1,
	      _BinaryOperation2 __binary_op2)
{
  for (; __first1 != __last1; ++__first1, ++__first2)
    __init = __binary_op1(__init, __binary_op2(*__first1, *__first2));
  return __init;
}

template<typename _InputIterator, typename _OutputIterator>
_OutputIterator
partial_sum(_InputIterator __first, _InputIterator __last,
	    _OutputIterator __result)
{
  if (__first == __last) return __result;
  typedef typename iterator_traits<_InputIterator>::value_type _ValueType;
  _ValueType __value = *__first;
  *__result = __value;
  while (++__first != __last)
    {
      __value = __value + *__first;
      ++__result;
      *__result = __value;
    }
  ++__result;
  return __result;
}

template<typename _InputIterator, typename _OutputIterator,
	 typename _BinaryOperation>
_OutputIterator
partial_sum(_InputIterator __first, _InputIterator __last,
	    _OutputIterator __result, _BinaryOperation __binary_op)
{
  if (__first == __last) return __result;
  typedef typename iterator_traits<_InputIterator>::value_type _ValueType;
  _ValueType __value = *__first;
  *__result = __value;
  while (++__first != __last)
    {
      __value = __binary_op(__value, *__first);
      ++__result;
      *__result = __value;
    }
  ++__result;
  return __result;
}

template<typename _InputIterator, typename _OutputIterator>
_OutputIterator
adjacent_difference(_InputIterator __first, _InputIterator __last,
		    _OutputIterator __result)
{
  if (__first == __last) return __result;
  typedef typename iterator_traits<_InputIterator>::value_type _ValueType;
  _ValueType __value = *__first;
  *__result = __value;
  while (++__first != __last)
    {
      _ValueType __tmp = *__first;
      __value = __tmp - __value;
      ++__result;
      *__result = __value;
      __value = __tmp;
    }
  ++__result;
  return __result;
}

template<typename _InputIterator, typename _OutputIterator,
	 typename _BinaryOperation>
_OutputIterator
adjacent_difference(_InputIterator __first, _InputIterator __last,
		    _OutputIterator __result, _BinaryOperation __binary_op)
{
  if (__first == __last) return __result;
  typedef typename iterator_traits<_InputIterator>::value_type _ValueType;
  _ValueType __value = *__first;
  *__result = __value;
  while (++__first != __last)
    {
      _ValueType __tmp = *__first;
      __value = __binary_op(__tmp, __value);
      ++__result;
      *__result = __value;
      __value = __tmp;
    }
  ++__result;
  return __result;
}

template<typename _ForwardIterator, typename _Tp>
void
iota(_ForwardIterator __first, _ForwardIterator __last, _Tp __value)
{
  while (__first != __last)
    {
      *__first = __value;
      ++__first;
      ++__value;
    }
}

} // namespace cxx14

#endif // CXX14_ALGORITHM_NUMERIC_HPP
