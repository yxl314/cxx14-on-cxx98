#ifndef CXX14_ALGORITHM_ALGORITHM_HPP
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
//
#define CXX14_ALGORITHM_ALGORITHM_HPP 1

// cxx14/algorithm/algorithm.hpp —— <algorithm> 公开面（GCC 6.4 C++14 源改造）
//
// 来源：GCC 6.4 的 bits/stl_algobase.h、bits/stl_algo.h、bits/stl_heap.h；
// 复用 detail/container/algorithm.hpp 已改造的 copy/fill/equal/lexicographical_
// compare/iter_swap/min/max/find/count/二分查找/堆算法等实体，本头不重复定义。
//
// 边界（B = 部分可模拟，必须按此使用）：
//   - move/move_backward 经 cxx14::move 载体搬运：类类型元素得到 tag<value_type>
//     由 tag 移动赋值真正搬走；平凡类型退化为拷贝；无 tag 移动赋值的类类型编译
//     失败（诚实失败，改用 copy）。排序/归并/remove/unique/stable_partition 经
//     __move_assign 支持 move-only 元素，公开 merge 仍用 __copy_merge 拷贝语义。
//   - shuffle 适配为接受 `operator()(n)`（[0,n) 均匀整数）的引擎，与 C++11
//     UniformRandomBitGenerator 接口不同；SFINAE 迭代器约束用整型 tag 分派近似，
//     非法实参诊断与 GCC 不同，合法实参语义一致。
//   - 不提供：C++17 execution policy、C++20 ranges、initializer_list 重载
//     （min/max/minmax({...})）、constexpr 求值、random_shuffle（C++14 弃用）；
//     随机重排请用 shuffle。

#include <cstddef>
#include <cstdlib>
#include <cstring>
#include <new>

#include <cxx14/detail/platform/platform.hpp>
#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/variadic/variadic.hpp>
#include <cxx14/container/container.hpp>
/* R18：MSVC /W4 的「模板实例化点 / 异常规范」专有告警面（C4702 不可达
 * 代码、C4244 同型转换、C4121 联合体成员对齐、C4290 忽略异常规范）。
 * 这些站点在 GCC/Clang 下无对应告警，且是 MSVC 的模板实例化产物而非库代码
 * 缺陷；按「库头不产生 MSVC 告警」边界，在本头作用域内定点关闭后恢复
 * （宏在非 MSVC 展开为空，公共头不含平台分支）。 */
CXX14_DIAGNOSTIC_PUSH_MSVC()
CXX14_DIAGNOSTIC_IGNORE_MSVC(4702)
CXX14_DIAGNOSTIC_IGNORE_MSVC(4244)
CXX14_DIAGNOSTIC_IGNORE_MSVC(4121)
CXX14_DIAGNOSTIC_IGNORE_MSVC(4290)




/* 旧 GCC（4.4/4.5）不支持 #pragma GCC diagnostic push/pop；这两类告警在
 * 实例化点触发、无法用 push/pop 限定作用域 → 对包含本头的 TU 关闭该单类
 * 告警（仅 GCC<4.6；gcc5+/clang/MSVC 不受影响）。introsort 的 __partial_sort/
 * 递归调用在 gcc4.4 -O2 下有 -Wuninitialized 假阳性。 */
#if CXX14_COMPILER_GNU_BEFORE_4006
# pragma GCC diagnostic ignored "-Wuninitialized"
#endif
namespace cxx14
{

// GCC 原文中这些内部函数按文件顺序定义；C++98 单头需要在首次使用前声明。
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

// 0. 迭代器类别 tag：复用 detail/container/iterator.hpp 已提供的
//    cxx14::__iterator_category（GCC: std::__iterator_category）。

// GCC: std::__lg（bits/stl_algobase.h）
inline int
__lg(int __n)
{ return sizeof(int) * 8 - 1 - CXX14_BUILTIN_CLZ(__n); }

inline long
__lg(long __n)
{ return sizeof(long) * 8 - 1 - CXX14_BUILTIN_CLZL(__n); }

// GCC 6.4 在 C++11 分支另有 __lg(long long)/(unsigned long long) 重载；本移植
// 不引入 long long 拼写（-pedantic），改用**模板兜底**：模板精确匹配优先于
// int/long 重载的整型提升，既消除 LLP64 上 __lg(__last-__first) 的二义，又保留
// int/long 内建快速路径；语义与 GCC 的 long long 重载一致（向下取 log2）。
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

// GCC: std::__copy_n（bits/stl_algo.h 内部 copy_n；公开 copy_n 已在支撑层）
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

// GCC: std::__reverse（bits/stl_algo.h）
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

// GCC: std::__find_if / __find_if_not（bits/stl_algo.h）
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
      // fall through
    case 2:
      if (__pred(*__first)) return __first;
      ++__first;
      // fall through
    case 1:
      if (__pred(*__first)) return __first;
      ++__first;
      // fall through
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

// GCC: std::__find_if_not_n（bits/stl_algo.h）
template<typename _InputIterator, typename _Distance, typename _Predicate>
_InputIterator
__find_if_not_n(_InputIterator __first, _Distance& __len, _Predicate __pred)
{
  for (; __len; --__len, ++__first)
    if (!__pred(*__first))
      break;
  return __first;
}

// 0.5 内部临时缓冲区（GCC: bits/stl_tempbuf.h 的 _Temporary_buffer）
//
// 只做**算法内部**等价设施（__ 前缀、不进入公开面）：GCC 公开的
// get_temporary_buffer/return_temporary_buffer 属 C++17 废弃，本库 D 类不提供。
// 用 ::operator new 取原始存储再逐元素**拷贝构造**（C++98 无移动语义，GCC 6.4
// 在 -std=c++98 下 move 宏(x) 亦展开为 x），避免 `new _ValueType[n]` 额外
// 要求 DefaultConstructible；分配失败按 GCC 语义折半重试直到 0，调用方回退到
// __inplace_stable_sort/__merge_without_buffer（不抛 bad_alloc）。
//
// 对齐（1.1.8 P0，非 GCC 6.4 原文的 cxx14 适配）：元素直接在原始存储上构造，
// 而 ::operator new 在本库标准档（C++98/C++11/C++14）只保证基础对齐（C++17 起
// 才有带对齐参数的 operator new 重载），over-aligned 元素（alignof(_Tp) >
// alignof(long double)）会被静默放在未对齐地址上（对齐错误）。这里与
// cxx14::allocator 的扩展对齐路径（detail/container/allocator.hpp）保持同一
// 判据与分配助手：over-aligned 类型改走 __aligned_alloc/__aligned_free 手工
// 对齐；基础对齐类型仍走 ::operator new/delete，分配失败折半重试、全局
// operator new 替换与回退语义完全不变。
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
  // 与 __get_temporary_buffer 的分配分支对称（1.1.8 P0，非 GCC 6.4 原文）。
  // 空指针无害：与 ::operator delete(0) 语义对齐，避免 __aligned_free(0) 读
  // 隐藏指针槽时解引用空指针前地址（__aligned_free 非空前置）。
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

// GCC 6.4 __uninitialized_construct_buf 的 C++98 等价（bits/stl_tempbuf.h）：
// 以 *__seed 为首元素做一次“经由缓冲区的旋转”——缓冲区元素按移动（无 tag
// 移动入口则拷贝）逐个构造，最后把末元素搬回 *__seed，使原区间内容保持
// 不变（只被搬空的中间副本留在缓冲区），从而 move-only 元素也能用临时缓冲。
// 异常时销毁已构造成员并重抛（GCC 同结构）。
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

// 1. 非修改序列算法（GCC: bits/stl_algo.h）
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

// GCC: std::find_if_not（C++11 新增；A 类，语义等价）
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
  // GCC 6.4 的 bidirectional 版用 reverse_iterator + __search 反向搜索；
  // 语义等价，这里委托 forward 版实现（正确性相同，仅常数差异）。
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

// C++14 四迭代器重载补齐：GCC 6.4 / C++14 的 <algorithm> 新增四个四迭代器
// 形态（equal / mismatch 各带/不带谓词）。其中 equal 无谓词版与 mismatch 带
// 谓词版由容器支撑层 detail/container/algorithm.hpp 提供；本头补齐另外两个
// （公开面归属 algorithm 模块，避免与支撑层重复定义）。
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
      // 已检查过的等价值跳过（避免重复计数）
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

// C++14 新增：四迭代器 is_permutation（两版本）。GCC 6.4 C++14 分支
// bits/stl_algo.h 的 4 迭代器形态：先比较两个区间长度（不等即 false，且
// 不越界读第二区间），长度相等后退化为 3 迭代器版本的多重集比较语义。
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

// 2. 修改序列算法（GCC: bits/stl_algo.h）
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

// GCC: std::move（C++14 bits/stl_algobase.h 的 move 算法）
//
// B 边界：C++14 的 `*__result = std::move(*__first)` 在本库写成
// `*__result = cxx14::move(*__first)`（move 模块载体），实际效果：
//     - 类类型元素 → 右侧是 tag<value_type>，由元素类型的 `operator=(const
//       tag<T>&)` 消费，真正搬走资源（cxx14 容器/自研 tag 移动类型）；
//     - 平凡类型（算术/指针等）→ cxx14::move 返回副本，等价于拷贝；
//     - const 元素 → 返回 const T&，等价于拷贝；
//     - 其它类类型且无 tag 移动赋值 → 编译失败（诚实失败：C++98 无法表达
//       通用移动；改用 copy 或为类型补 tag 移动赋值）。
// 代理迭代器（vector<bool> 位迭代器）分派：解引用返回按值代理，绑不上
// cxx14::move 的 T& 形参（HUNT-R1-C3-01）。代理的 value_type 是标量（bool），
// 直接按值赋值即与 std::move 的可观察语义一致（经代理写回真实位）。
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

// GCC: std::move_backward（C++14 bits/stl_algobase.h；B 边界同 move：元素经
// cxx14::move 载体搬运，向后处理保证重叠区间安全）。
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

// 1.1.4 P0（move-only）：C++14 `generate(first,last,Generator g)` /
// `generate_n(first,n,Generator g)` 的 Generator 只要求 MoveConstructible，
// 右值 move-only 生成器合法（[alg.generate]）。C++98 目标档无法按值传递
// move-only 对象，本库以公开 tag 载体（`cxx14::move(gen)`）作为 C++14 右值
// 实参的等价调用点；通用按值重载会把实参推导成 `tag<F>` 而无法调用
// `__gen()`（1.1.3 及更早：编译失败）。下面两个重载在 tag 形参上以
// `move_if_noexcept(__gen.get())` 就地构造生成器副本：
//   * F 有 tag 移动构造 → 真正搬移（源对象 moved-from，等价 C++14 rvalue）；
//   * F 可拷贝（无 tag 移动）→ 拷贝回退（等价 C++14 对可拷贝类型的右值实参）；
// 循环内联执行，不复制生成器（move-only 不要求 CopyConstructible）。
// `for_each` 的 C++14 返回值是 Function 本身，C++98 无法按值返回 move-only
// 对象 → 仍登记 B（可用 cxx14::ref(functor) 近似，见 docs/验证/1.1.4/algorithm.md）。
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

// GCC 6.4: __remove_if（bits/stl_algo.h:857；C++14 用 move 宏搬移）。
// 搬移方向恒为 __result < __first（被删元素先被 __find_if 跳过，__result
// 由 __first 之前起步且只在保留元素时前进），不存在身份搬移；经
// __move_assign 统一走 tag 移动入口：move-only 元素可搬移，纯拷贝类型回退
// 拷贝赋值。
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

// GCC: std::__rotate（bits/stl_algo.h；forward 用 gcd 环移动，均保留结构）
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

// [D 类删除] random_shuffle（C++14 起弃用、C++17 移除）：按兼容说明 P6 与
// 差分-02 §7 不实现/不转发，`cxx14::random_shuffle` 不存在；随机重排请用 shuffle。

// shuffle（C++11；GCC 6.4 用 uniform_int_distribution。C++98 适配：引擎
// 接受 operator()(n) 的 0..n-1 均匀整数——本库测试用自写引擎验证分布性质）
template<typename _RandomAccessIterator, typename _UniformRandomNumberGenerator>
void
shuffle(_RandomAccessIterator __first, _RandomAccessIterator __last,
	_UniformRandomNumberGenerator& __g)
{
  if (__first == __last) return;
  for (_RandomAccessIterator __i = __first + 1; __i != __last; ++__i)
    /* 引擎接口 operator()(n) 的 n 取 unsigned long；difference_type 在 LLP64
     * (Windows 64) 为 __int64 → 显式转换避免 MSVC /W4 C4244（区间长度受
     * 随机访问容器大小限制，转换语义等价）。 */
    cxx14::iter_swap(__i, __first +
                     __g(static_cast<unsigned long>((__i - __first) + 1)));
}

// GCC 6.4: __unique（bits/stl_algo.h:959；C++14 经 move 宏搬移）。
// 先跳过“前导已唯一段”，再从首个相邻等价组之后开始搬移：__dest 恒严格
// 落后于 __first（起点是首个等价组的首元素，且该组至少两个元素），因此
// 不存在“先搬空自己再写回”的身份搬移。逐对搬移的写法在第一对不相等时会出现
// __result+1 == __first，move-only 元素会被自移动搬空。搬移经 __move_assign：
// move-only 可搬移，纯拷贝类型回退拷贝赋值。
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

// 3. 划分（GCC: bits/stl_algo.h）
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

// GCC: __stable_partition_adaptive（GCC 6.4 原文用 move 宏搬移；
// 本移植经 __move_assign 的 tag 移动入口：move-only 元素可搬移，纯拷贝
// 类型回退拷贝赋值/构造）。
//
// 原文前置条件（见 GCC 6.4 stl_algo.h:1540 注释）：
//   __first != __last、!__pred(__first)、__len == distance(__first,__last)。
// 公开层 __stable_partition 先做 __find_if_not，保证进入本函数时首元素不满足
// 谓词——这正是单元素基例 `if (__len == 1) return __first;` 正确的前提（缺该
// 前置时单元素 pred=true 会返回 begin 而非 end）。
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

      // 前置条件保证 !__pred(*__first)：先把它搬到缓冲区，保证每个元素
      // 只调用一次谓词（与 GCC 6.4 原文一致）。此后 __result1 严格落后于
      // __first（首元素已进缓冲区），不会出现身份搬移。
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

      // 缓冲区（与区间不重叠）里的 false 段搬回 true 段之后（GCC: move3 宏）。
      cxx14::__move(__buffer, __result2, __result1);
      return __result1;
    }

  _ForwardIterator __middle = __first;
  cxx14::advance(__middle, __len / 2);
  _ForwardIterator __left_split
    = cxx14::__stable_partition_adaptive(__first, __middle, __pred,
					 __len / 2, __buffer,
					 __buffer_size);
  // 跳过右侧前导 true 值以满足递归前置条件（GCC: __find_if_not_n）。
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

// GCC: __stable_partition（C++98 版；缓冲区为 _Temporary_buffer 原始存储）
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

// 4. 排序（GCC: bits/stl_algo.h 的 introsort/插入排序/堆选择）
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

// GCC: __unguarded_partition_pivot（bits/stl_algo.h:1914）
// 先把首/中/尾三点的中位数换到 *__first 作为哨兵 pivot，再对
// [__first+1, __last) 做无守卫划分。pivot 值是 __first 位置的元素值，
// __unguarded_partition 内部只交换 __first+1 之后的迭代器，不会再改写
// *__pivot —— 这是 introsort O(n log n) 的关键（把内部分区点的迭代器 mid
// 直接当 pivot 传入会在划分中被 iter_swap 改写，破坏“左半 <= 右半”不变量，
// __final_insertion_sort 前提失效 → O(n²)）。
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

// 代理迭代器（vector<bool>）排序：使用纯 value_type 临时量与直接代理赋值
// 的堆排序，绕开 __move_* 路径在部分优化器上的代理赋值问题。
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

// GCC: __heap_select（bits/stl_algo.h:1885；partial_sort/nth_element 的
// 深度限制回退共用）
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

// GCC: __partial_sort（make_heap + 逐个 pop_heap）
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

// GCC: __introselect（bits/stl_algo.h:1974，逐段移植）
//
// 与 __introsort_loop 的结构差异：划分后只递归（迭代）**包含 nth 的一侧**，
// 因此平均比较次数 = O(N)；深度用尽时改用堆选择 __heap_select 兜底，保证最坏
// O(N log N)（直接复用完整 introsort + 插入排序会退化为全排序且继承 O(N²)）。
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
	  // Place the nth largest element in its final position.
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

// 5. 稳定排序（GCC: __merge_sort_loop/__merge_without_buffer/
//    __merge_adaptive/__stable_sort_adaptive/inplace_merge）
// comp 重载定义在本段之后；C++98 模板函数调用要求先见声明（非依赖名不延迟查找）。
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

// GCC: __move_merge（bits/stl_algo.h:2651；C++14 用 move 宏搬移，
// 本库经 __move_assign 的 tag 移动入口真搬移，纯拷贝类型回退拷贝）。
// 注意：输入区间被搬空（stable_sort 的缓冲区路径要求；公开 merge 仍用
// __copy_merge 拷贝语义）。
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

// GCC: __move_merge_adaptive_backward（bits/stl_algo.h:2323）：双向迭代器安全——
// 预减 --__last（非 -1）+ 空半区提前返回；[alg.merge] 公开 inplace_merge 须接受 std::list。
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

// GCC: __move_merge 在 C++98 下改名为 __copy_merge（结构不变；GCC 6.4
// -std=c++98 下 move 宏(x) 即 x）。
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

// GCC: __merge_sort_loop（bits/stl_algo.h:2662）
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

// GCC: __chunk_insertion_sort（bits/stl_algo.h:2685）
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

// GCC: __merge_sort_with_buffer（bits/stl_algo.h:2702）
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

// GCC: __inplace_stable_sort（缓冲分配失败时的就地回退，bits/stl_algo.h:2758）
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

  // GCC: _Temporary_buffer（原始存储 + 拷贝构造），不要求 DefaultConstructible；
  // 分配失败时回退到 __merge_without_buffer（GCC 语义：不抛 bad_alloc）。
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
      // GCC: 半区可整段放入缓冲区时用带缓冲的自底向上归并（O(n log n)），
      // 而非插入排序（误用 __insertion_sort 会使整体退化为 O(n²)）。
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

  // GCC: _Temporary_buffer（原始存储，不要求 DefaultConstructible）；分配失败回退 __inplace_stable_sort（不抛 bad_alloc）。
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

// 6. 堆补充：is_heap / is_heap_until（GCC: bits/stl_heap.h）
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

// 7. 集合算法（GCC: bits/stl_algo.h）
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
  // GCC: __ops::__iter_less_iter（逐操作数异构比较）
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

// GCC: __merge_backward（inplace_merge 的缓冲用；C++98 用 copy_backward 结构）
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

// 8. 极值
// 1.1.6（P0）：N4140 [alg.min.max] 与 GCC 6.4 `_GLIBCXX14_CONSTEXPR` 基线把
// min/max/minmax 与 min_element/max_element/minmax_element 全部声明为
// constexpr；本模块自有的 minmax（两值）与 *_element 在此用 CXX14_DETAIL_CONSTEXPR
// 恢复（C++14 模式真实 constexpr，C++98 展开为空）。min/max 两值族定义在
// container 归属的 detail/container/algorithm.hpp，跨模块登记见 1.1.6 报告 X-1。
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

// GCC: std::minmax(initializer_list) 跳过；保留两值形态（支撑层只有 min/max）。
// 返回类型与 C++14 std::minmax 一致：pair<const _Tp&, const _Tp&>（引用对，
// 不拷贝、保留实参身份与 const 属性；const 非可拷贝类型也可用）。
// 1.1.1 修复（P0）：1.1.0 及更早返回按值 pair<_Tp, _Tp>，注释称「C++98 的 pair
// 不能承载引用成员」——该判断不成立：支撑层 pair 经 detail::__pair_param 折叠
// “引用的引用”，pair<const T&, const T&> 可持有引用成员并被返回（见
// detail/container/pair.hpp 顶部差异说明）。按值返回会拷贝实参（C++14 不允许
// 的额外要求），并使 const 非可拷贝对象无法调用 minmax。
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

// 9. 排列（GCC: bits/stl_algo.h）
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

} // namespace cxx14

#include <cxx14/algorithm/numeric.hpp>

CXX14_DIAGNOSTIC_POP_MSVC()
#endif // CXX14_ALGORITHM_ALGORITHM_HPP
