#ifndef _CXX14_CONTAINER_PAIR_HPP
#define _CXX14_CONTAINER_PAIR_HPP 1

//
// 版权与许可 —— 本文件改造自 GCC 6.4 libstdc++ <bits/stl_pair.h>（third_party 只读参考），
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
// cxx14/detail/container/pair.hpp —— 容器支撑层：pair
//
// 来源（GCC 6.4 libstdc++，third_party 只读参考）：bits/stl_pair.h
//
// C++98 改造约定：
//   - namespace std → cxx14；pair 放顶层（与 smart_ptr/其它模块无重名）。
//   - C++11 的移动构造/移动赋值/完美转发 → 跳过（本库移动走 tag/rvalue，
//     容器任务在需要时用 tag 版本；pair 保持 C++98 值语义）。
//   - std::get<pair>（C++14 新增）不实现；容器只用 first/second。
//   - 比较运算保留 stl_pair.h 的 ==/!=/</>/<=/>= 六件套。
// ===========================================================================

#include <cxx14/detail/container/memory.hpp>

namespace cxx14
{

template <typename _T1, typename _T2>
struct pair
{
	typedef _T1 first_type;
	typedef _T2 second_type;

	_T1 first;
	_T2 second;

	pair() : first(), second() {}

	pair(const _T1 &__a, const _T2 &__b) : first(__a), second(__b) {}

	template <typename _U1, typename _U2>
	pair(const pair<_U1, _U2> &__p) : first(__p.first), second(__p.second)
	{
	}

	template <typename _U1, typename _U2>
	pair &operator=(const pair<_U1, _U2> &__p)
	{
		first = __p.first;
		second = __p.second;
		return *this;
	}

	void
	swap(pair &__p)
	{
		// C++98 的 std::swap 只在 <algorithm>/<utility> 里；为避免把真实标准库
		// 容器头引进来，这里手写三段交换（与 std::swap 语义等价）。
		_T1 __tmp1 = first;
		first = __p.first;
		__p.first = __tmp1;
		_T2 __tmp2 = second;
		second = __p.second;
		__p.second = __tmp2;
	}
};

template <typename _T1, typename _T2>
inline pair<_T1, _T2>
make_pair(_T1 __x, _T2 __y)
{
	return pair<_T1, _T2>(__x, __y);
}

template <typename _T1, typename _T2>
inline bool
operator==(const pair<_T1, _T2> &__x, const pair<_T1, _T2> &__y)
{
	return __x.first == __y.first && __x.second == __y.second;
}

template <typename _T1, typename _T2>
inline bool
operator!=(const pair<_T1, _T2> &__x, const pair<_T1, _T2> &__y)
{
	return !(__x == __y);
}

template <typename _T1, typename _T2>
inline bool
operator<(const pair<_T1, _T2> &__x, const pair<_T1, _T2> &__y)
{
	return __x.first < __y.first ||
		   (!(__y.first < __x.first) && __x.second < __y.second);
}

template <typename _T1, typename _T2>
inline bool
operator>(const pair<_T1, _T2> &__x, const pair<_T1, _T2> &__y)
{
	return __y < __x;
}

template <typename _T1, typename _T2>
inline bool
operator<=(const pair<_T1, _T2> &__x, const pair<_T1, _T2> &__y)
{
	return !(__y < __x);
}

template <typename _T1, typename _T2>
inline bool
operator>=(const pair<_T1, _T2> &__x, const pair<_T1, _T2> &__y)
{
	return !(__x < __y);
}

} // namespace cxx14

#endif // _CXX14_CONTAINER_PAIR_HPP
