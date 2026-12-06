#ifndef _CXX14_CONTAINER_ALGORITHM_HPP
#define _CXX14_CONTAINER_ALGORITHM_HPP 1

//
// 版权与许可 —— 本文件改造自 GCC 6.4 libstdc++ <bits/stl_algobase.h>（third_party 只读参考），
// 属 GNU ISO C++ Library 的衍生作品，版权与许可随原文件：
//
// // Copyright (C) 2001-2016 Free Software Foundation, Inc.
// This file is part of the GNU ISO C++ Library.  This library is free
// software; you can redistribute it and/or modify it under the
// terms of the GNU General Public License as published by the
// Free Software Foundation; either version 3, or (at your option)
// any later version.
//
// This library is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// Under Section 7 of GPL version 3, you are granted additional
// permissions described in the GCC Runtime Library Exception, version
// 3.1, as published by the Free Software Foundation.
//
// You should have received a copy of the GNU General Public License and
// a copy of the GCC Runtime Library Exception along with this program;
// see the files COPYING3 and COPYING.RUNTIME respectively.  If not, see
// <http://www.gnu.org/licenses/>.
//

// ===========================================================================
// cxx14/detail/container/algorithm.hpp —— 容器支撑层：算法子集 + 堆算法
//
// 来源（GCC 6.4 libstdc++，third_party 只读参考）：
//   - bits/stl_algobase.h （copy/copy_backward/copy_n/fill/fill_n/equal/
//                          lexicographical_compare/min/max/iter_swap/swap_ranges
//                          以及 lower_bound/upper_bound/equal_range 的骨架）
//   - bits/stl_algo.h     （binary_search；只取二分查找段）
//   - bits/stl_heap.h     （push_heap/pop_heap/make_heap/sort_heap 及内部
//                          __push_heap/__adjust_heap/__pop_heap/__make_heap）
//
// C++98 改造约定：
//   - namespace std → cxx14（算法是容器公共词汇，放顶层；与现有模块无重名）。
//   - GCC 的迭代器分类快速路径（__copy_move_a 的 pointer/memmove 优化、
//     __is_trivial 分派）需要类型/指针 SFINAE，C++98 不便全量移植 →
//     统一逐元素循环（语义等价，仅性能略降；文档写明）。
//   - C++11 的 move 重载、C++17 的并行重载、initializer_list 重载跳过。
//   - rotate/stable_sort 等未列入容器所需子集，不移植（见文档 §3 跳过清单）。
// ===========================================================================

#include <cxx14/detail/container/iterator.hpp>
#include <cxx14/detail/container/pair.hpp>
#include <cxx14/detail/container/functional.hpp>
/* 移动感知搬移原语（GCC _GLIBCXX_MOVE/_GLIBCXX_MOVE_BACKWARD 的 C++98 等价：
 * 元素有 tag 移动入口则移动，否则拷贝）→ 排序/堆算法支持 move-only 元素。 */
#include <cxx14/move/move.hpp>

namespace cxx14
{

// ---------------------------------------------------------------------------
// 0. 默认“异构比较器”（GCC 6.4: bits/predefined_ops.h 的
//    __gnu_cxx::__ops::__iter_less_val / __val_less_iter / __iter_less_iter）
//
// 标准要求二分查找/集合算法的默认比较按“两个操作数各自的类型”进行：
//   lower_bound 默认：*it < val      （不是 value_type(*it) < value_type(val)）
//   upper_bound 默认：val < *it
//   merge/set_*/includes 默认：*it1 < *it2
// 若先把两个操作数统一到同一 value_type 再比较，则
//   - 可转换但有损时（double 区间查 int 键）结果错误；
//   - 不可转换时（string 区间查 const char*）直接编译失败。
// GCC 6.4 用 __gnu_cxx::__ops 的空标签仿函数实现，其内部算法按**迭代器**
// 调用比较器；本移植的内部算法（__lower_bound/__upper_bound/__merge/__set_*/
// __includes）按**值**调用比较器（与公开定制点一致），故这里的等价物是
// 两参数全模板的值比较器：两操作数各自保持原类型，不做统一的 value_type
// 转换，从而得到与 GCC 相同的异构语义。
// ---------------------------------------------------------------------------
struct __less_hetero
{
	template<typename _Tp1, typename _Tp2>
	bool operator()(const _Tp1 &__a, const _Tp2 &__b) const
	{ return __a < __b; }
};

// ---------------------------------------------------------------------------
// 0b. 移动感知搬移原语（GCC 6.4 _GLIBCXX_MOVE / _GLIBCXX_MOVE_BACKWARD）
//
// C++14 的排序/堆实现用 std::move 搬移元素，只要求 MoveConstructible +
// MoveAssignable（[alg.sorting]），因此 move-only 元素（unique_ptr 等）合法。
// 本库的等价物是 cxx14::move_if_noexcept：元素有 tag 移动入口
// （move_traits<T>::nothrow_move）时返回 tag<T> 真搬移，否则返回 const T&
// 拷贝回退（纯拷贝类型行为与旧实现一致）。下面的 __move_assign/__move/
// __move_backward/__construct_move 即这些调用点的 C++98 词汇。
//
// 自赋值守卫（R4 A-R4-ALGO-001/002）：归并的“尾部搬移”在结果区间与源区间
// 重合时会出现身份搬移（__result == __first，例如 __move_merge 尾部
// __move(first1,last1,result) 且两者逐元素对齐）。C++14 std::move 算法对
// MoveAssignable 元素做身份搬移依赖 T 的自移动赋值不破坏自身状态；标准只
// 要求 MoveAssignable，不保证自移动安全（本库探针类型搬空源即丢元素）。
// GCC 6.4 的归并路径用 __move_merge_adaptive（尾部带 if (__first1 != __last1)
// 守卫或只在缓冲区→区间方向搬移）避免了身份搬移；本移植沿用统一
// __move_merge 结构，故在搬移原语处统一加守卫：同对象搬移为 no-op。
// 该守卫也使 __move/__move_backward 对“完全重合区间”退化为无操作，
// 与 make_move_iterator 下 GCC 对自移动安全类型的行为一致（对自移动不安全
// 类型是行为修正，不是语义放宽：元素不被搬空）。
// ---------------------------------------------------------------------------
template <typename _Tp>
inline void
__move_assign(_Tp &__dst, _Tp &__src)
{
	if (::cxx14::addressof(__dst) != ::cxx14::addressof(__src))
		__dst = cxx14::move_if_noexcept(__src);
}

template <typename _Tp>
inline void
__construct_move(_Tp *__p, _Tp &__src)
{ ::new (static_cast<void *>(__p)) _Tp(cxx14::move_if_noexcept(__src)); }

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

// ---------------------------------------------------------------------------
// 1. iter_swap / swap_ranges（GCC: stl_algobase.h）
// ---------------------------------------------------------------------------
template <typename _ForwardIterator1, typename _ForwardIterator2>
inline void
iter_swap(_ForwardIterator1 __a, _ForwardIterator2 __b)
{
	typedef typename iterator_traits<_ForwardIterator1>::value_type _ValueType;
	_ValueType __tmp(cxx14::move_if_noexcept(*__a));
	cxx14::__move_assign(*__a, *__b);
	cxx14::__move_assign(*__b, __tmp);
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

// ---------------------------------------------------------------------------
// 2. copy / copy_n / copy_backward（GCC: stl_algobase.h）
// ---------------------------------------------------------------------------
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

// ---------------------------------------------------------------------------
// 3. fill / fill_n（GCC: stl_algobase.h）
// ---------------------------------------------------------------------------
template <typename _ForwardIterator, typename _Tp>
inline void
fill(_ForwardIterator __first, _ForwardIterator __last, const _Tp &__value)
{
	for (; __first != __last; ++__first)
		*__first = __value;
}

template <typename _OutputIterator, typename _Size, typename _Tp>
inline _OutputIterator
fill_n(_OutputIterator __first, _Size __n, const _Tp &__value)
{
	for (; __n > 0; --__n, ++__first)
		*__first = __value;
	return __first;
}

// ---------------------------------------------------------------------------
// 4. equal / lexicographical_compare / max / min（GCC: stl_algobase.h）
// ---------------------------------------------------------------------------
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

// ---------------------------------------------------------------------------
// 5. find / find_if / count / count_if（GCC: stl_algo.h 的线性查找段）
// ---------------------------------------------------------------------------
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
count(_InputIterator __first, _InputIterator __last, const _Tp &__value)
{
	typename iterator_traits<_InputIterator>::difference_type __n = 0;
	for (; __first != __last; ++__first)
		if (*__first == __value)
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

// ---------------------------------------------------------------------------
// 6. 二分查找（GCC: stl_algobase.h 的 __lower_bound/__upper_bound +
//    stl_algo.h 的 binary_search/equal_range）
// ---------------------------------------------------------------------------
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

// ---------------------------------------------------------------------------
// 7. 堆算法（GCC: stl_heap.h，逐行对照移植，去掉 static_assert/移动）
// ---------------------------------------------------------------------------
template <typename _RandomAccessIterator, typename _Distance, typename _Tp,
		  typename _Compare>
void
__push_heap(_RandomAccessIterator __first, _Distance __holeIndex,
			_Distance __topIndex, _Tp &__value, _Compare &__comp)
{
	_Distance __parent = (__holeIndex - 1) / 2;
	while (__holeIndex > __topIndex &&
		   __comp(*(__first + __parent), __value))
	{
		cxx14::__move_assign(*(__first + __holeIndex),
							 *(__first + __parent));
		__holeIndex = __parent;
		__parent = (__holeIndex - 1) / 2;
	}
	cxx14::__move_assign(*(__first + __holeIndex), __value);
}

template <typename _RandomAccessIterator, typename _Distance, typename _Tp,
		  typename _Compare>
inline void
__push_heap_aux(_RandomAccessIterator __first, _RandomAccessIterator __last,
				_Distance *, _Tp &__value, _Compare &__comp)
{
	cxx14::__push_heap(__first, _Distance((__last - __first) - 1), _Distance(0),
					   __value, __comp);
}

template <typename _RandomAccessIterator, typename _Compare>
inline void
push_heap(_RandomAccessIterator __first, _RandomAccessIterator __last,
		  _Compare __comp)
{
	typedef typename iterator_traits<_RandomAccessIterator>::value_type _ValueType;
	typedef typename iterator_traits<_RandomAccessIterator>::difference_type _DistanceType;
	_ValueType __value(cxx14::move_if_noexcept(*(__last - 1)));
	cxx14::__push_heap_aux(__first, __last,
						   static_cast<_DistanceType *>(0), __value,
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
			  _Distance __len, _Tp &__value, _Compare __comp)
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
	cxx14::__push_heap(__first, __holeIndex, __topIndex, __value, __comp);
}

template <typename _RandomAccessIterator, typename _Tp, typename _Compare>
inline void
__pop_heap(_RandomAccessIterator __first, _RandomAccessIterator __last,
		   _RandomAccessIterator __result, _Tp &__value, _Compare &__comp)
{
	typedef typename iterator_traits<_RandomAccessIterator>::difference_type _DistanceType;
	cxx14::__move_assign(*__result, *__first);
	cxx14::__adjust_heap(__first, _DistanceType(0),
						 _DistanceType(__last - __first), __value, __comp);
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
		_ValueType __value(cxx14::move_if_noexcept(*__last));
		cxx14::__pop_heap(__first, __last, __last, __value, __comp);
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
		_ValueType __value(cxx14::move_if_noexcept(*(__first + __parent)));
		cxx14::__adjust_heap(__first, __parent, __len, __value, __comp);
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
		_ValueType __value(cxx14::move_if_noexcept(*__last));
		cxx14::__pop_heap(__first, __last, __last, __value, __comp);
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

} // namespace cxx14

#endif // _CXX14_CONTAINER_ALGORITHM_HPP
