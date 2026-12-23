#ifndef CXX14_CONTAINER_FUNCTIONAL_HPP
#define CXX14_CONTAINER_FUNCTIONAL_HPP 1

#include <cxx14/detail/platform/compiler/constexpr_spec.hpp>

//
// 版权与许可 —— 本文件改造自 GCC 6.4 libstdc++ <bits/stl_function.h>（third_party 只读参考），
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
//

// cxx14/detail/container/functional.hpp —— 容器支撑层：函数对象
// 来源（GCC 6.4 libstdc++，third_party 只读参考）：bits/stl_function.h
//
// C++98 改造约定：
//   - namespace std → cxx14::detail::container（普通函数对象放这个命名空间，
//     顶层对无冲突的名字做 using 引入）。
//   - 1.1.9 起 `less` 主模板统一在 cxx14 顶层定义（见下方），容器侧仅
//     `using ::cxx14::less;`；map/multimap/set/multiset/priority_queue 默认
//     比较器与公开 `cxx14::less` 为同一实体（对齐 GCC 6.4 的 std::less）。
//   - C++11 的透明函数对象（less<void> 等）不实现。
//   - C++17 废弃接口**不实现**：unary_function/binary_function 基类、
//     bind1st/bind2nd/binder1st/binder2nd、not1/not2、pointer_to_unary_function/
//     pointer_to_binary_function/ptr_fun、mem_fun*/mem_fun_ref* 等。
//     函数对象自带 result_type/argument_type 等 typedef（C++14 公开面）。

namespace cxx14
{

// cxx14::less：GCC bits/stl_function.h 第 381-405 行主模板逐段改造。
// C++14 透明比较器契约（docs/test-contract/functional.md #2）：主模板带
// `= void` 默认实参，使 `cxx14::less<>` 在 C++98/11/14 下都合法；空模板
// 实参由 function_objects.hpp 的 less<void> 特化提供透明语义，非空实参仍走
// 同质比较。1.1.9 从 functional/function_objects.hpp 迁到此处统一实体：
// 容器默认比较器、smart_ptr 的 less 偏特化与公开 cxx14::less 不再分裂；
// detail::container 与 cxx14::container 通过 using 引用同一实体。
template <typename _Tp = void>
struct less
{
	typedef _Tp first_argument_type;
	typedef _Tp second_argument_type;
	typedef bool result_type;

	CXX14_DETAIL_CONSTEXPR bool
	operator()(const _Tp &__x, const _Tp &__y) const
	{
		return __x < __y;
	}
};

namespace detail
{
namespace container
{

// 算术运算
template <typename _Tp>
struct plus
{
	typedef _Tp first_argument_type;
	typedef _Tp second_argument_type;
	typedef _Tp result_type;

	CXX14_DETAIL_CONSTEXPR _Tp
	operator()(const _Tp &__x, const _Tp &__y) const
	{
		return __x + __y;
	}
};

template <typename _Tp>
struct minus
{
	typedef _Tp first_argument_type;
	typedef _Tp second_argument_type;
	typedef _Tp result_type;

	CXX14_DETAIL_CONSTEXPR _Tp
	operator()(const _Tp &__x, const _Tp &__y) const
	{
		return __x - __y;
	}
};

template <typename _Tp>
struct multiplies
{
	typedef _Tp first_argument_type;
	typedef _Tp second_argument_type;
	typedef _Tp result_type;

	CXX14_DETAIL_CONSTEXPR _Tp
	operator()(const _Tp &__x, const _Tp &__y) const
	{
		return __x * __y;
	}
};

template <typename _Tp>
struct divides
{
	typedef _Tp first_argument_type;
	typedef _Tp second_argument_type;
	typedef _Tp result_type;

	CXX14_DETAIL_CONSTEXPR _Tp
	operator()(const _Tp &__x, const _Tp &__y) const
	{
		return __x / __y;
	}
};

template <typename _Tp>
struct modulus
{
	typedef _Tp first_argument_type;
	typedef _Tp second_argument_type;
	typedef _Tp result_type;

	CXX14_DETAIL_CONSTEXPR _Tp
	operator()(const _Tp &__x, const _Tp &__y) const
	{
		return __x % __y;
	}
};

template <typename _Tp>
struct negate
{
	typedef _Tp argument_type;
	typedef _Tp result_type;

	CXX14_DETAIL_CONSTEXPR _Tp
	operator()(const _Tp &__x) const
	{
		return -__x;
	}
};

// 1.1.9：less 主模板统一在 cxx14 顶层；容器支撑层与容器公开命名空间引用同一实体。
using ::cxx14::less;

// C++14 透明比较器：主模板带 `= void` 默认实参，`cxx14::greater<>` 等合法；
// 空实参由 function_objects.hpp 的 <T>void 特化提供透明语义（equal_to/not_equal_to/
// greater_equal/less_equal 同此）。
template <typename _Tp = void>
struct greater
{
	typedef _Tp first_argument_type;
	typedef _Tp second_argument_type;
	typedef bool result_type;

	CXX14_DETAIL_CONSTEXPR bool
	operator()(const _Tp &__x, const _Tp &__y) const
	{
		return __x > __y;
	}
};

template <typename _Tp = void>
struct equal_to
{
	typedef _Tp first_argument_type;
	typedef _Tp second_argument_type;
	typedef bool result_type;

	CXX14_DETAIL_CONSTEXPR bool
	operator()(const _Tp &__x, const _Tp &__y) const
	{
		return __x == __y;
	}
};

template <typename _Tp = void>
struct not_equal_to
{
	typedef _Tp first_argument_type;
	typedef _Tp second_argument_type;
	typedef bool result_type;

	CXX14_DETAIL_CONSTEXPR bool
	operator()(const _Tp &__x, const _Tp &__y) const
	{
		return __x != __y;
	}
};

template <typename _Tp = void>
struct greater_equal
{
	typedef _Tp first_argument_type;
	typedef _Tp second_argument_type;
	typedef bool result_type;

	CXX14_DETAIL_CONSTEXPR bool
	operator()(const _Tp &__x, const _Tp &__y) const
	{
		return __x >= __y;
	}
};

template <typename _Tp = void>
struct less_equal
{
	typedef _Tp first_argument_type;
	typedef _Tp second_argument_type;
	typedef bool result_type;

	CXX14_DETAIL_CONSTEXPR bool
	operator()(const _Tp &__x, const _Tp &__y) const
	{
		return __x <= __y;
	}
};

// 逻辑运算 / 位运算
//
// C++14 透明逻辑特化（logical_and<void>/logical_or<void>/logical_not<void>）的主
// 模板带 `= void` 默认实参（[logical.operations] 20.9.7 的 `template<class T = void>`）；
// 与比较族一致，空实参 `cxx14::logical_and<>` 选择 function_objects.hpp 的 <void>
// 特化。1.0.7 A 复审修正：此前三个主模板缺默认实参，`logical_and<>` 在 std 合法
// 的拼写在本库编译失败（仅能写 `<void>`），与 C++14 公开面不一致。
template <typename _Tp = void>
struct logical_and
{
	typedef _Tp first_argument_type;
	typedef _Tp second_argument_type;
	typedef bool result_type;

	CXX14_DETAIL_CONSTEXPR bool
	operator()(const _Tp &__x, const _Tp &__y) const
	{
		return __x && __y;
	}
};

template <typename _Tp = void>
struct logical_or
{
	typedef _Tp first_argument_type;
	typedef _Tp second_argument_type;
	typedef bool result_type;

	CXX14_DETAIL_CONSTEXPR bool
	operator()(const _Tp &__x, const _Tp &__y) const
	{
		return __x || __y;
	}
};

template <typename _Tp = void>
struct logical_not
{
	typedef _Tp argument_type;
	typedef bool result_type;

	CXX14_DETAIL_CONSTEXPR bool
	operator()(const _Tp &__x) const
	{
		return !__x;
	}
};

template <typename _Tp>
struct bit_and
{
	typedef _Tp first_argument_type;
	typedef _Tp second_argument_type;
	typedef _Tp result_type;

	CXX14_DETAIL_CONSTEXPR _Tp
	operator()(const _Tp &__x, const _Tp &__y) const
	{
		return __x & __y;
	}
};

template <typename _Tp>
struct bit_or
{
	typedef _Tp first_argument_type;
	typedef _Tp second_argument_type;
	typedef _Tp result_type;

	CXX14_DETAIL_CONSTEXPR _Tp
	operator()(const _Tp &__x, const _Tp &__y) const
	{
		return __x | __y;
	}
};

template <typename _Tp>
struct bit_xor
{
	typedef _Tp first_argument_type;
	typedef _Tp second_argument_type;
	typedef _Tp result_type;

	CXX14_DETAIL_CONSTEXPR _Tp
	operator()(const _Tp &__x, const _Tp &__y) const
	{
		return __x ^ __y;
	}
};

// 非透明一元位取反（C++14 [bitwise.operations] p4；GCC 6.4 第 644-651 行的
// `unary_function<_Tp, _Tp>` 基类在 C++17 已移除，这里按 C++14 公开面直接给
// argument_type/result_type 别名）。透明特化 bit_not<void> 属 C 类不提供
// （C++98 无 decltype/完美转发，见 docs/test-contract/functional.md #58）。
template <typename _Tp>
struct bit_not
{
	typedef _Tp argument_type;
	typedef _Tp result_type;

	CXX14_DETAIL_CONSTEXPR _Tp
	operator()(const _Tp &__x) const
	{
		return ~__x;
	}
};

// 恒等（GCC 6.4 的 __identity 等价物；C++98 顶层无重名）。
template <typename _Tp>
struct identity
{
	typedef _Tp argument_type;
	typedef _Tp result_type;

	CXX14_DETAIL_CONSTEXPR const _Tp &
	operator()(const _Tp &__x) const
	{
		return __x;
	}
};

} // namespace container
} // namespace detail

// 顶层引入（`less` 已由上方 cxx14 顶层主模板提供，不在此重复 using）
using detail::container::bit_and;
using detail::container::bit_not;
using detail::container::bit_or;
using detail::container::bit_xor;
using detail::container::divides;
using detail::container::equal_to;
using detail::container::greater;
using detail::container::greater_equal;
using detail::container::identity;
using detail::container::less_equal;
using detail::container::logical_and;
using detail::container::logical_not;
using detail::container::logical_or;
using detail::container::minus;
using detail::container::modulus;
using detail::container::multiplies;
using detail::container::negate;
using detail::container::not_equal_to;
using detail::container::plus;

} // namespace cxx14

#endif // CXX14_CONTAINER_FUNCTIONAL_HPP
