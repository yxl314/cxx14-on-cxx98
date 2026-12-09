#ifndef CXX14_CONTAINER_FUNCTIONAL_HPP
#define CXX14_CONTAINER_FUNCTIONAL_HPP 1

//
// 版权与许可 —— 本文件改造自 GCC 6.4 libstdc++ <bits/stl_function.h>（third_party 只读参考），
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
// cxx14/detail/container/functional.hpp —— 容器支撑层：函数对象
//
// 来源（GCC 6.4 libstdc++，third_party 只读参考）：bits/stl_function.h
//
// C++98 改造约定：
//   - namespace std → cxx14::detail::container（**全部函数对象都放这个命名
//     空间**：cxx14 顶层的 `less` 已被 smart_ptr 兼容层 ext_shim.hpp 占用，
//     为不重复定义，顶层只对无冲突的名字做 using 引入，`less` 留在 detail；
//     冲突点与整合建议见 docs/cxx14差分-02-STL.md §6）。
//   - C++11 的透明函数对象（less<void> 等）不实现。
//   - C++17 废弃接口**不实现**：unary_function/binary_function 基类、
//     bind1st/bind2nd/binder1st/binder2nd、not1/not2、pointer_to_unary_function/
//     pointer_to_binary_function/ptr_fun、mem_fun*/mem_fun_ref* 等。
//     函数对象自带 result_type/argument_type 等 typedef（C++14 公开面）。
// ===========================================================================

namespace cxx14
{
namespace detail
{
namespace container
{

// ---------------------------------------------------------------------------
// 算术运算
// ---------------------------------------------------------------------------
template <typename _Tp>
struct plus
{
	typedef _Tp first_argument_type;
	typedef _Tp second_argument_type;
	typedef _Tp result_type;

	_Tp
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

	_Tp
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

	_Tp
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

	_Tp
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

	_Tp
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

	_Tp
	operator()(const _Tp &__x) const
	{
		return -__x;
	}
};

// ---------------------------------------------------------------------------
// 比较运算（less 放 detail：顶层被 smart_ptr 兼容层占用，见文件头）
// ---------------------------------------------------------------------------
template <typename _Tp>
struct less
{
	typedef _Tp first_argument_type;
	typedef _Tp second_argument_type;
	typedef bool result_type;

	bool
	operator()(const _Tp &__x, const _Tp &__y) const
	{
		return __x < __y;
	}
};

// C++14 透明比较器：主模板带 `= void` 默认实参，`cxx14::greater<>` 合法；
// 空实参由 function_objects.hpp 的 greater<void> 特化提供透明语义。
template <typename _Tp = void>
struct greater
{
	typedef _Tp first_argument_type;
	typedef _Tp second_argument_type;
	typedef bool result_type;

	bool
	operator()(const _Tp &__x, const _Tp &__y) const
	{
		return __x > __y;
	}
};

// C++14 透明比较器：主模板带 `= void` 默认实参，`cxx14::equal_to<>` 合法；
// 空实参由 function_objects.hpp 的 equal_to<void> 特化提供透明语义。
template <typename _Tp = void>
struct equal_to
{
	typedef _Tp first_argument_type;
	typedef _Tp second_argument_type;
	typedef bool result_type;

	bool
	operator()(const _Tp &__x, const _Tp &__y) const
	{
		return __x == __y;
	}
};

// C++14 透明比较器：主模板带 `= void` 默认实参，`cxx14::not_equal_to<>` 合法；
// 空实参由 function_objects.hpp 的 not_equal_to<void> 特化提供透明语义。
template <typename _Tp = void>
struct not_equal_to
{
	typedef _Tp first_argument_type;
	typedef _Tp second_argument_type;
	typedef bool result_type;

	bool
	operator()(const _Tp &__x, const _Tp &__y) const
	{
		return __x != __y;
	}
};

// C++14 透明比较器：主模板带 `= void` 默认实参，`cxx14::greater_equal<>` 合法；
// 空实参由 function_objects.hpp 的 greater_equal<void> 特化提供透明语义。
template <typename _Tp = void>
struct greater_equal
{
	typedef _Tp first_argument_type;
	typedef _Tp second_argument_type;
	typedef bool result_type;

	bool
	operator()(const _Tp &__x, const _Tp &__y) const
	{
		return __x >= __y;
	}
};

// C++14 透明比较器：主模板带 `= void` 默认实参，`cxx14::less_equal<>` 合法；
// 空实参由 function_objects.hpp 的 less_equal<void> 特化提供透明语义。
template <typename _Tp = void>
struct less_equal
{
	typedef _Tp first_argument_type;
	typedef _Tp second_argument_type;
	typedef bool result_type;

	bool
	operator()(const _Tp &__x, const _Tp &__y) const
	{
		return __x <= __y;
	}
};

// ---------------------------------------------------------------------------
// 逻辑运算 / 位运算
// ---------------------------------------------------------------------------
template <typename _Tp>
struct logical_and
{
	typedef _Tp first_argument_type;
	typedef _Tp second_argument_type;
	typedef bool result_type;

	bool
	operator()(const _Tp &__x, const _Tp &__y) const
	{
		return __x && __y;
	}
};

template <typename _Tp>
struct logical_or
{
	typedef _Tp first_argument_type;
	typedef _Tp second_argument_type;
	typedef bool result_type;

	bool
	operator()(const _Tp &__x, const _Tp &__y) const
	{
		return __x || __y;
	}
};

template <typename _Tp>
struct logical_not
{
	typedef _Tp argument_type;
	typedef bool result_type;

	bool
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

	_Tp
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

	_Tp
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

	_Tp
	operator()(const _Tp &__x, const _Tp &__y) const
	{
		return __x ^ __y;
	}
};

// 恒等（GCC 6.4 的 __identity 等价物；C++98 顶层无重名）。
template <typename _Tp>
struct identity
{
	typedef _Tp argument_type;
	typedef _Tp result_type;

	const _Tp &
	operator()(const _Tp &__x) const
	{
		return __x;
	}
};

} // namespace container
} // namespace detail

// ---------------------------------------------------------------------------
// 顶层引入（`less` 除外：顶层 cxx14::less 由 smart_ptr 兼容层提供）
// ---------------------------------------------------------------------------
using detail::container::bit_and;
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
