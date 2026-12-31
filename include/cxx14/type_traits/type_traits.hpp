// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#ifndef CXX14_TYPE_TRAITS_HPP
#define CXX14_TYPE_TRAITS_HPP 1



#include <cstddef>

#include <cxx14/detail/platform/platform.hpp>

#include <cxx14/type_traits/detail/variadic_pp_include.hpp>

namespace cxx14
{

template <typename T, T V>
struct integral_constant
{
	static const T value = V;
	typedef T value_type;
	typedef integral_constant<T, V> type;

	operator value_type() const
	{
		return value;
	}

	value_type operator()() const
	{
		return value;
	}
};

template <typename T, T V>
const T integral_constant<T, V>::value;

typedef integral_constant<bool, true> true_type;
typedef integral_constant<bool, false> false_type;

template <typename T>
struct is_void;

template <typename T>
struct is_reference;

template <typename T>
struct is_member_pointer;

template <typename T>
struct is_class;

template <typename T>
struct is_union;

template <typename T>
struct is_abstract;

template <typename T>
struct is_enum;

template <typename B, typename D>
struct is_base_of;

template <typename T>
struct is_destructible;

template <typename From, typename To>
struct is_convertible;

namespace detail
{
template <typename T>
struct is_pointer_formable
{
	template <typename U>
	static char test(U *);

	template <typename U>
	static char (&test(...))[2];

	static const bool value = (sizeof(test<T>(0)) == 1);
};

template <typename T>
const bool is_pointer_formable<T>::value;

template <typename T>
struct is_cv_function_probe : false_type
{
};

#if !CXX14_COMPILER_MSVC_BEFORE_1900
template <typename R>
struct is_cv_function_probe<R() const> : true_type
{
};

template <typename R, typename A1>
struct is_cv_function_probe<R(A1) const> : true_type
{
};
template <typename R, typename A1, typename A2>
struct is_cv_function_probe<R(A1, A2) const> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3>
struct is_cv_function_probe<R(A1, A2, A3) const> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4>
struct is_cv_function_probe<R(A1, A2, A3, A4) const> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5) const> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6) const> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7) const> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8) const> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9) const> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10) const> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11) const> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12) const> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12, typename A13>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, A13) const> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12, typename A13, typename A14>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, A13, A14) const> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12, typename A13, typename A14, typename A15>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, A13, A14, A15) const> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12, typename A13, typename A14, typename A15, typename A16>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, A13, A14, A15, A16) const> : true_type
{
};

template <typename R>
struct is_cv_function_probe<R() volatile> : true_type
{
};

template <typename R, typename A1>
struct is_cv_function_probe<R(A1) volatile> : true_type
{
};
template <typename R, typename A1, typename A2>
struct is_cv_function_probe<R(A1, A2) volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3>
struct is_cv_function_probe<R(A1, A2, A3) volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4>
struct is_cv_function_probe<R(A1, A2, A3, A4) volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5) volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6) volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7) volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8) volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9) volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10) volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11) volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12) volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12, typename A13>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, A13) volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12, typename A13, typename A14>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, A13, A14) volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12, typename A13, typename A14, typename A15>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, A13, A14, A15) volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12, typename A13, typename A14, typename A15, typename A16>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, A13, A14, A15, A16) volatile> : true_type
{
};

template <typename R>
struct is_cv_function_probe<R() const volatile> : true_type
{
};

template <typename R, typename A1>
struct is_cv_function_probe<R(A1) const volatile> : true_type
{
};
template <typename R, typename A1, typename A2>
struct is_cv_function_probe<R(A1, A2) const volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3>
struct is_cv_function_probe<R(A1, A2, A3) const volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4>
struct is_cv_function_probe<R(A1, A2, A3, A4) const volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5) const volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6) const volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7) const volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8) const volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9) const volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10) const volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11) const volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12) const volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12, typename A13>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, A13) const volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12, typename A13, typename A14>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, A13, A14) const volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12, typename A13, typename A14, typename A15>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, A13, A14, A15) const volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12, typename A13, typename A14, typename A15, typename A16>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, A13, A14, A15, A16) const volatile> : true_type
{
};

template <typename R>
struct is_cv_function_probe<R(...) const> : true_type
{
};

template <typename R>
struct is_cv_function_probe<R(...) volatile> : true_type
{
};

template <typename R>
struct is_cv_function_probe<R(...) const volatile> : true_type
{
};

template <typename R, typename A1>
struct is_cv_function_probe<R(A1, ...) const> : true_type
{
};
template <typename R, typename A1, typename A2>
struct is_cv_function_probe<R(A1, A2, ...) const> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3>
struct is_cv_function_probe<R(A1, A2, A3, ...) const> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4>
struct is_cv_function_probe<R(A1, A2, A3, A4, ...) const> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, ...) const> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, ...) const> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, ...) const> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, ...) const> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, ...) const> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, ...) const> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, ...) const> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, ...) const> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12, typename A13>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, A13, ...) const> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12, typename A13, typename A14>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, A13, A14, ...) const> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12, typename A13, typename A14, typename A15>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, A13, A14, A15, ...) const> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12, typename A13, typename A14, typename A15, typename A16>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, A13, A14, A15, A16, ...) const> : true_type
{
};

template <typename R, typename A1>
struct is_cv_function_probe<R(A1, ...) volatile> : true_type
{
};
template <typename R, typename A1, typename A2>
struct is_cv_function_probe<R(A1, A2, ...) volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3>
struct is_cv_function_probe<R(A1, A2, A3, ...) volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4>
struct is_cv_function_probe<R(A1, A2, A3, A4, ...) volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, ...) volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, ...) volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, ...) volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, ...) volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, ...) volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, ...) volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, ...) volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, ...) volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12, typename A13>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, A13, ...) volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12, typename A13, typename A14>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, A13, A14, ...) volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12, typename A13, typename A14, typename A15>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, A13, A14, A15, ...) volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12, typename A13, typename A14, typename A15, typename A16>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, A13, A14, A15, A16, ...) volatile> : true_type
{
};

template <typename R, typename A1>
struct is_cv_function_probe<R(A1, ...) const volatile> : true_type
{
};
template <typename R, typename A1, typename A2>
struct is_cv_function_probe<R(A1, A2, ...) const volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3>
struct is_cv_function_probe<R(A1, A2, A3, ...) const volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4>
struct is_cv_function_probe<R(A1, A2, A3, A4, ...) const volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, ...) const volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, ...) const volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, ...) const volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, ...) const volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, ...) const volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, ...) const volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, ...) const volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, ...) const volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12, typename A13>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, A13, ...) const volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12, typename A13, typename A14>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, A13, A14, ...) const volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12, typename A13, typename A14, typename A15>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, A13, A14, A15, ...) const volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12, typename A13, typename A14, typename A15, typename A16>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, A13, A14, A15, A16, ...) const volatile> : true_type
{
};
#endif


template <typename P>
struct pointer_converts_to_voidp
{
	static char test(void *);

	static char test(const void *);

	static char test(volatile void *);

	static char test(const volatile void *);

	static char (&test(...))[2];

	static const bool value = sizeof(test(*static_cast<P *>(0))) == 1;
};

template <typename P>
const bool pointer_converts_to_voidp<P>::value;

template <typename T, bool = is_class<T>::value>
struct is_abstract_class_impl : false_type
{
};

template <typename T>
struct is_abstract_class_impl<T, true>
	: integral_constant<bool, is_abstract<T>::value>
{
};

template <typename T>
struct is_abstract_class : is_abstract_class_impl<T>
{
};
}

template <bool B, typename T = void>
struct enable_if : detail::minimal::enable_if<B, T>
{
};

template <bool B, typename T, typename F>
struct conditional : detail::minimal::conditional<B, T, F>
{
};

template <typename T, typename U>
struct is_same : integral_constant<bool, detail::minimal::is_same<T, U>::value>
{
};

template <typename T>
struct is_const : integral_constant<bool, detail::minimal::is_const<T>::value>
{
};

template <typename T>
struct is_volatile : integral_constant<bool, detail::minimal::is_volatile<T>::value>
{
};

template <typename T>
struct remove_const : detail::minimal::remove_const<T>
{
};

template <typename T>
struct remove_volatile : detail::minimal::remove_volatile<T>
{
};

template <typename T>
struct remove_cv : detail::minimal::remove_cv<T>
{
};

template <typename T>
struct remove_reference
{
	typedef T type;
};

template <typename T>
struct remove_reference<T &>
{
	typedef T type;
};


template <typename T>
struct remove_pointer
{
	typedef T type;
};

template <typename T>
struct remove_pointer<T *>
{
	typedef T type;
};

template <typename T>
struct remove_pointer<T *const>
{
	typedef T type;
};

template <typename T>
struct remove_pointer<T *volatile>
{
	typedef T type;
};

template <typename T>
struct remove_pointer<T *const volatile>
{
	typedef T type;
};


namespace detail
{
template <typename T>
struct is_pointer_impl : false_type
{
};

template <typename T>
struct is_pointer_impl<T *> : true_type
{
};
}

template <typename T>
struct is_pointer
	: integral_constant<bool, detail::is_pointer_impl<typename remove_cv<T>::type>::value>
{
};

template <typename T>
struct is_reference : false_type
{
};

template <typename T>
struct is_reference<T &> : true_type
{
};


template <typename T>
struct is_array : false_type
{
};

template <typename T>
struct is_array<T[]> : true_type
{
};

template <typename T, ::std::size_t N>
struct is_array<T[N]> : true_type
{
};

template <typename T>
struct is_void
	: integral_constant<bool, is_same<typename remove_cv<T>::type, void>::value>
{
};

namespace detail
{
template <typename T>
struct is_integral_impl : false_type
{
};

template <>
struct is_integral_impl<bool> : true_type
{
};

template <>
struct is_integral_impl<char> : true_type
{
};

template <>
struct is_integral_impl<signed char> : true_type
{
};

template <>
struct is_integral_impl<unsigned char> : true_type
{
};

template <>
struct is_integral_impl<wchar_t> : true_type
{
};

template <>
struct is_integral_impl<short> : true_type
{
};

template <>
struct is_integral_impl<unsigned short> : true_type
{
};

template <>
struct is_integral_impl<int> : true_type
{
};

template <>
struct is_integral_impl<unsigned int> : true_type
{
};

template <>
struct is_integral_impl<long> : true_type
{
};

template <>
struct is_integral_impl<unsigned long> : true_type
{
};

template <>
struct is_integral_impl<platform::compiler::long_long> : true_type
{
};

template <>
struct is_integral_impl<platform::compiler::unsigned_long_long> : true_type
{
};

}

template <typename T>
struct is_integral
	: integral_constant<bool, 
		  detail::is_integral_impl<typename remove_cv<T>::type>::value>
{
};

namespace detail
{
template <typename T>
struct is_floating_point_impl : false_type
{
};

template <>
struct is_floating_point_impl<float> : true_type
{
};

template <>
struct is_floating_point_impl<double> : true_type
{
};

template <>
struct is_floating_point_impl<long double> : true_type
{
};
}

template <typename T>
struct is_floating_point
	: integral_constant<bool, 
		  detail::is_floating_point_impl<typename remove_cv<T>::type>::value>
{
};


template <typename T>
struct is_arithmetic
	: integral_constant<bool, is_integral<T>::value || is_floating_point<T>::value>
{
};

template <typename T>
struct is_fundamental
	: integral_constant<bool, is_arithmetic<T>::value || is_void<T>::value>
{
};

namespace detail
{
template <typename T>
struct is_signed_impl : false_type
{
};

template <>
struct is_signed_impl<signed char> : true_type
{
};

template <>
struct is_signed_impl<short> : true_type
{
};

template <>
struct is_signed_impl<int> : true_type
{
};

template <>
struct is_signed_impl<long> : true_type
{
};

template <>
struct is_signed_impl<platform::compiler::long_long> : true_type
{
};

template <>
struct is_signed_impl<char> : integral_constant<bool, ((char)-1 < 0)>
{
};

template <>
struct is_signed_impl<wchar_t> : integral_constant<bool, ((wchar_t)-1 < 0)>
{
};
}

template <typename T>
struct is_signed
	: integral_constant<bool, is_floating_point<T>::value
	                || detail::is_signed_impl<
	                       typename remove_cv<T>::type>::value>
{
};

template <typename T>
struct is_unsigned
	: integral_constant<bool, is_integral<T>::value && !is_signed<T>::value>
{
};

template <typename T>
struct is_lvalue_reference : is_reference<T>
{
};

template <typename T>
struct is_rvalue_reference : false_type
{
};

template <typename T>
struct remove_extent
{
	typedef T type;
};

template <typename T, ::std::size_t N>
struct remove_extent<T[N]>
{
	typedef T type;
};

template <typename T>
struct remove_extent<T[]>
{
	typedef T type;
};

template <typename T>
struct remove_all_extents
{
	typedef T type;
};

template <typename T, ::std::size_t N>
struct remove_all_extents<T[N]>
{
	typedef typename remove_all_extents<T>::type type;
};

template <typename T>
struct remove_all_extents<T[]>
{
	typedef typename remove_all_extents<T>::type type;
};

template <typename T, unsigned Dim = 0>
struct extent : integral_constant< ::std::size_t, 0>
{
};

template <typename T, ::std::size_t N, unsigned Dim>
struct extent<T[N], Dim>
	: integral_constant< ::std::size_t,
	                    Dim == 0 ? N : extent<T, Dim - 1>::value>
{
};

template <typename T, unsigned Dim>
struct extent<T[], Dim>
	: integral_constant< ::std::size_t,
	                    Dim == 0 ? 0 : extent<T, Dim - 1>::value>
{
};

template <typename T>
struct rank : integral_constant< ::std::size_t, 0>
{
};

template <typename T, ::std::size_t N>
struct rank<T[N]> : integral_constant< ::std::size_t, 1 + rank<T>::value>
{
};

template <typename T>
struct rank<T[]> : integral_constant< ::std::size_t, 1 + rank<T>::value>
{
};

namespace detail
{
#if defined(CXX14_DETAIL_FUNCTION_SIZE_PROBE)
template <typename T>
struct is_function_size_probe
{
	template <typename U>
	static char test(char (*)[sizeof(U)]);

	template <typename U>
	static char (&test(...))[2];

	static const bool value = sizeof(test<T>(0)) == 1;
};

template <typename T>
const bool is_function_size_probe<T>::value;

template <typename T>
struct is_function_dispatch
	: integral_constant<bool,
	    !is_void<T>::value && !is_reference<T>::value
	        && !is_array<T>::value && !is_function_size_probe<T>::value
	        && !__is_class(T) && !__is_union(T) && !__is_enum(T)>
{
};
#else
#if CXX14_COMPILER_MSVC_BEFORE_1900
template <typename T, bool = is_pointer_formable<T>::value>
struct is_function_dispatch
	: integral_constant<bool,
	    !is_array<T>::value && !is_const<const T>::value>
{
};

template <typename T>
struct is_function_dispatch<T, false> : true_type
{
};
#else
template <typename T, bool = is_pointer_formable<T>::value>
struct is_function_dispatch
	: integral_constant<bool, !pointer_converts_to_voidp<T *>::value>
{
};

template <typename T>
struct is_function_dispatch<T, false> : true_type
{
};
#endif
#endif

template <typename T, bool = is_cv_function_probe<T>::value>
struct is_function_shape_dispatch : is_function_dispatch<T>
{
};

template <typename T>
struct is_function_shape_dispatch<T, true> : true_type
{
};
}

template <typename T>
struct is_function
	: integral_constant<bool, !is_reference<T>::value && !is_void<T>::value
	                && !is_member_pointer<T>::value
	                && detail::is_function_shape_dispatch<T>::value>
{
};

#if CXX14_COMPILER_MSVC_BEFORE_1900
namespace detail
{
template <typename T>
struct is_abominable_function : is_function<T>
{
};
template <typename R>
struct is_abominable_function<R()> : false_type {};
template <typename R, typename A1>
struct is_abominable_function<R(A1)> : false_type {};
template <typename R, typename A1, typename A2>
struct is_abominable_function<R(A1, A2)> : false_type {};
template <typename R, typename A1, typename A2, typename A3>
struct is_abominable_function<R(A1, A2, A3)> : false_type {};
template <typename R, typename A1, typename A2, typename A3, typename A4>
struct is_abominable_function<R(A1, A2, A3, A4)> : false_type {};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5>
struct is_abominable_function<R(A1, A2, A3, A4, A5)> : false_type {};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6>
struct is_abominable_function<R(A1, A2, A3, A4, A5, A6)> : false_type {};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7>
struct is_abominable_function<R(A1, A2, A3, A4, A5, A6, A7)> : false_type {};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8>
struct is_abominable_function<R(A1, A2, A3, A4, A5, A6, A7, A8)> : false_type {};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9>
struct is_abominable_function<R(A1, A2, A3, A4, A5, A6, A7, A8, A9)> : false_type {};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10>
struct is_abominable_function<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10)> : false_type {};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11>
struct is_abominable_function<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11)> : false_type {};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12>
struct is_abominable_function<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12)> : false_type {};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12, typename A13>
struct is_abominable_function<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, A13)> : false_type {};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12, typename A13, typename A14>
struct is_abominable_function<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, A13, A14)> : false_type {};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12, typename A13, typename A14, typename A15>
struct is_abominable_function<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, A13, A14, A15)> : false_type {};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12, typename A13, typename A14, typename A15, typename A16>
struct is_abominable_function<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, A13, A14, A15, A16)> : false_type {};
template <typename R>
struct is_abominable_function<R(...)> : false_type {};
template <typename R, typename A1>
struct is_abominable_function<R(A1, ...)> : false_type {};
template <typename R, typename A1, typename A2>
struct is_abominable_function<R(A1, A2, ...)> : false_type {};
template <typename R, typename A1, typename A2, typename A3>
struct is_abominable_function<R(A1, A2, A3, ...)> : false_type {};
template <typename R, typename A1, typename A2, typename A3, typename A4>
struct is_abominable_function<R(A1, A2, A3, A4, ...)> : false_type {};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5>
struct is_abominable_function<R(A1, A2, A3, A4, A5, ...)> : false_type {};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6>
struct is_abominable_function<R(A1, A2, A3, A4, A5, A6, ...)> : false_type {};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7>
struct is_abominable_function<R(A1, A2, A3, A4, A5, A6, A7, ...)> : false_type {};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8>
struct is_abominable_function<R(A1, A2, A3, A4, A5, A6, A7, A8, ...)> : false_type {};
}
#endif

namespace detail
{
template <typename T, bool = is_abominable_function<T>::value>
struct add_lvalue_reference_impl
{
	typedef T &type;
};

template <typename T>
struct add_lvalue_reference_impl<T, true>
{
	typedef T type;
};
}

template <typename T>
struct add_lvalue_reference : detail::add_lvalue_reference_impl<T>
{
};

template <typename T>
struct add_lvalue_reference<T &>
{
	typedef T &type;
};

template <>
struct add_lvalue_reference<void>
{
	typedef void type;
};

template <>
struct add_lvalue_reference<const void>
{
	typedef const void type;
};

template <>
struct add_lvalue_reference<volatile void>
{
	typedef volatile void type;
};

template <>
struct add_lvalue_reference<const volatile void>
{
	typedef const volatile void type;
};

template <typename T>
struct add_rvalue_reference : add_lvalue_reference<T>
{
};

namespace detail
{
template <typename T, bool = is_abominable_function<T>::value>
struct add_pointer_impl
{
	typedef typename remove_reference<T>::type *type;
};

template <typename T>
struct add_pointer_impl<T, true>
{
	typedef T type;
};
}

template <typename T>
struct add_pointer : detail::add_pointer_impl<T>
{
};

namespace detail
{
#if CXX14_COMPILER_MSVC_BEFORE_1900
template <typename T>
struct _msvc_memfunptr_probe : false_type
{
};
template <typename R, typename C>
struct _msvc_memfunptr_probe<R (C::*)()> : true_type {};
template <typename R, typename C, typename A1>
struct _msvc_memfunptr_probe<R (C::*)(A1)> : true_type {};
template <typename R, typename C, typename A1, typename A2>
struct _msvc_memfunptr_probe<R (C::*)(A1, A2)> : true_type {};
template <typename R, typename C, typename A1, typename A2, typename A3>
struct _msvc_memfunptr_probe<R (C::*)(A1, A2, A3)> : true_type {};
template <typename R, typename C, typename A1, typename A2, typename A3, typename A4>
struct _msvc_memfunptr_probe<R (C::*)(A1, A2, A3, A4)> : true_type {};
template <typename R, typename C, typename A1, typename A2, typename A3, typename A4, typename A5>
struct _msvc_memfunptr_probe<R (C::*)(A1, A2, A3, A4, A5)> : true_type {};
template <typename R, typename C, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6>
struct _msvc_memfunptr_probe<R (C::*)(A1, A2, A3, A4, A5, A6)> : true_type {};
template <typename R, typename C, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7>
struct _msvc_memfunptr_probe<R (C::*)(A1, A2, A3, A4, A5, A6, A7)> : true_type {};
template <typename R, typename C, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8>
struct _msvc_memfunptr_probe<R (C::*)(A1, A2, A3, A4, A5, A6, A7, A8)> : true_type {};
template <typename R, typename C>
struct _msvc_memfunptr_probe<R (C::*)() const> : true_type {};
template <typename R, typename C, typename A1>
struct _msvc_memfunptr_probe<R (C::*)(A1) const> : true_type {};
template <typename R, typename C, typename A1, typename A2>
struct _msvc_memfunptr_probe<R (C::*)(A1, A2) const> : true_type {};
template <typename R, typename C, typename A1, typename A2, typename A3>
struct _msvc_memfunptr_probe<R (C::*)(A1, A2, A3) const> : true_type {};
template <typename R, typename C, typename A1, typename A2, typename A3, typename A4>
struct _msvc_memfunptr_probe<R (C::*)(A1, A2, A3, A4) const> : true_type {};
template <typename R, typename C, typename A1, typename A2, typename A3, typename A4, typename A5>
struct _msvc_memfunptr_probe<R (C::*)(A1, A2, A3, A4, A5) const> : true_type {};
template <typename R, typename C, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6>
struct _msvc_memfunptr_probe<R (C::*)(A1, A2, A3, A4, A5, A6) const> : true_type {};
template <typename R, typename C, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7>
struct _msvc_memfunptr_probe<R (C::*)(A1, A2, A3, A4, A5, A6, A7) const> : true_type {};
template <typename R, typename C, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8>
struct _msvc_memfunptr_probe<R (C::*)(A1, A2, A3, A4, A5, A6, A7, A8) const> : true_type {};
template <typename R, typename C>
struct _msvc_memfunptr_probe<R (C::*)() volatile> : true_type {};
template <typename R, typename C, typename A1>
struct _msvc_memfunptr_probe<R (C::*)(A1) volatile> : true_type {};
template <typename R, typename C, typename A1, typename A2>
struct _msvc_memfunptr_probe<R (C::*)(A1, A2) volatile> : true_type {};
template <typename R, typename C, typename A1, typename A2, typename A3>
struct _msvc_memfunptr_probe<R (C::*)(A1, A2, A3) volatile> : true_type {};
template <typename R, typename C, typename A1, typename A2, typename A3, typename A4>
struct _msvc_memfunptr_probe<R (C::*)(A1, A2, A3, A4) volatile> : true_type {};
template <typename R, typename C, typename A1, typename A2, typename A3, typename A4, typename A5>
struct _msvc_memfunptr_probe<R (C::*)(A1, A2, A3, A4, A5) volatile> : true_type {};
template <typename R, typename C, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6>
struct _msvc_memfunptr_probe<R (C::*)(A1, A2, A3, A4, A5, A6) volatile> : true_type {};
template <typename R, typename C, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7>
struct _msvc_memfunptr_probe<R (C::*)(A1, A2, A3, A4, A5, A6, A7) volatile> : true_type {};
template <typename R, typename C, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8>
struct _msvc_memfunptr_probe<R (C::*)(A1, A2, A3, A4, A5, A6, A7, A8) volatile> : true_type {};
template <typename R, typename C>
struct _msvc_memfunptr_probe<R (C::*)() const volatile> : true_type {};
template <typename R, typename C, typename A1>
struct _msvc_memfunptr_probe<R (C::*)(A1) const volatile> : true_type {};
template <typename R, typename C, typename A1, typename A2>
struct _msvc_memfunptr_probe<R (C::*)(A1, A2) const volatile> : true_type {};
template <typename R, typename C, typename A1, typename A2, typename A3>
struct _msvc_memfunptr_probe<R (C::*)(A1, A2, A3) const volatile> : true_type {};
template <typename R, typename C, typename A1, typename A2, typename A3, typename A4>
struct _msvc_memfunptr_probe<R (C::*)(A1, A2, A3, A4) const volatile> : true_type {};
template <typename R, typename C, typename A1, typename A2, typename A3, typename A4, typename A5>
struct _msvc_memfunptr_probe<R (C::*)(A1, A2, A3, A4, A5) const volatile> : true_type {};
template <typename R, typename C, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6>
struct _msvc_memfunptr_probe<R (C::*)(A1, A2, A3, A4, A5, A6) const volatile> : true_type {};
template <typename R, typename C, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7>
struct _msvc_memfunptr_probe<R (C::*)(A1, A2, A3, A4, A5, A6, A7) const volatile> : true_type {};
template <typename R, typename C, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8>
struct _msvc_memfunptr_probe<R (C::*)(A1, A2, A3, A4, A5, A6, A7, A8) const volatile> : true_type {};

template <typename R, typename C>
struct _msvc_memfunptr_probe<R (C::*)(...)> : true_type {};
template <typename R, typename C, typename A1>
struct _msvc_memfunptr_probe<R (C::*)(A1, ...)> : true_type {};
template <typename R, typename C, typename A1, typename A2>
struct _msvc_memfunptr_probe<R (C::*)(A1, A2, ...)> : true_type {};
template <typename R, typename C, typename A1, typename A2, typename A3>
struct _msvc_memfunptr_probe<R (C::*)(A1, A2, A3, ...)> : true_type {};
template <typename R, typename C, typename A1, typename A2, typename A3, typename A4>
struct _msvc_memfunptr_probe<R (C::*)(A1, A2, A3, A4, ...)> : true_type {};
template <typename R, typename C>
struct _msvc_memfunptr_probe<R (C::*)(...) const> : true_type {};
template <typename R, typename C, typename A1>
struct _msvc_memfunptr_probe<R (C::*)(A1, ...) const> : true_type {};
template <typename R, typename C, typename A1, typename A2>
struct _msvc_memfunptr_probe<R (C::*)(A1, A2, ...) const> : true_type {};
template <typename R, typename C, typename A1, typename A2, typename A3>
struct _msvc_memfunptr_probe<R (C::*)(A1, A2, A3, ...) const> : true_type {};
template <typename R, typename C, typename A1, typename A2, typename A3, typename A4>
struct _msvc_memfunptr_probe<R (C::*)(A1, A2, A3, A4, ...) const> : true_type {};
template <typename R, typename C>
struct _msvc_memfunptr_probe<R (C::*)(...) volatile> : true_type {};
template <typename R, typename C, typename A1>
struct _msvc_memfunptr_probe<R (C::*)(A1, ...) volatile> : true_type {};
template <typename R, typename C, typename A1, typename A2>
struct _msvc_memfunptr_probe<R (C::*)(A1, A2, ...) volatile> : true_type {};
template <typename R, typename C, typename A1, typename A2, typename A3>
struct _msvc_memfunptr_probe<R (C::*)(A1, A2, A3, ...) volatile> : true_type {};
template <typename R, typename C, typename A1, typename A2, typename A3, typename A4>
struct _msvc_memfunptr_probe<R (C::*)(A1, A2, A3, A4, ...) volatile> : true_type {};
template <typename R, typename C>
struct _msvc_memfunptr_probe<R (C::*)(...) const volatile> : true_type {};
template <typename R, typename C, typename A1>
struct _msvc_memfunptr_probe<R (C::*)(A1, ...) const volatile> : true_type {};
template <typename R, typename C, typename A1, typename A2>
struct _msvc_memfunptr_probe<R (C::*)(A1, A2, ...) const volatile> : true_type {};
template <typename R, typename C, typename A1, typename A2, typename A3>
struct _msvc_memfunptr_probe<R (C::*)(A1, A2, A3, ...) const volatile> : true_type {};
template <typename R, typename C, typename A1, typename A2, typename A3, typename A4>
struct _msvc_memfunptr_probe<R (C::*)(A1, A2, A3, A4, ...) const volatile> : true_type {};

template <typename T>
struct is_member_pointer_impl : _msvc_memfunptr_probe<T>
{
};

template <typename M, typename C>
struct is_member_pointer_impl<M C::*> : true_type
{
};

template <typename T>
struct is_member_function_pointer_impl : _msvc_memfunptr_probe<T>
{
};
#else
template <typename T>
struct is_member_pointer_impl : false_type
{
};

template <typename M, typename C>
struct is_member_pointer_impl<M C::*> : true_type
{
};

template <typename T>
struct is_member_function_pointer_impl : false_type
{
};

template <typename M, typename C>
struct is_member_function_pointer_impl<M C::*>
	: integral_constant<bool, is_function<M>::value>
{
};
#endif
}

template <typename T>
struct is_member_pointer
	: integral_constant<bool, 
		  detail::is_member_pointer_impl<typename remove_cv<T>::type>::value>
{
};

template <typename T>
struct is_member_function_pointer
	: integral_constant<bool, detail::is_member_function_pointer_impl<
		  typename remove_cv<T>::type>::value>
{
};

template <typename T>
struct is_member_object_pointer
	: integral_constant<bool, is_member_pointer<T>::value
					&& !is_member_function_pointer<T>::value>
{
};

template <typename T>
struct is_object
	: integral_constant<bool, !is_function<T>::value && !is_reference<T>::value
					&& !is_void<T>::value>
{
};

namespace detail
{
template <typename T, bool = is_function<T>::value>
struct add_const_impl
{
	typedef const T type;
};

template <typename T>
struct add_const_impl<T, true>
{
	typedef T type;
};

template <typename T, bool = is_function<T>::value>
struct add_volatile_impl
{
	typedef volatile T type;
};

template <typename T>
struct add_volatile_impl<T, true>
{
	typedef T type;
};
}

template <typename T>
struct add_const : detail::add_const_impl<T>
{
};

template <typename T>
struct add_volatile : detail::add_volatile_impl<T>
{
};

template <typename T>
struct add_cv
{
	typedef typename add_const<typename add_volatile<T>::type>::type type;
};

namespace detail
{
template <typename T>
struct make_signed_impl
{
};

template <>
struct make_signed_impl<char>
{
	typedef signed char type;
};

template <>
struct make_signed_impl<signed char>
{
	typedef signed char type;
};

template <>
struct make_signed_impl<unsigned char>
{
	typedef signed char type;
};

template <>
struct make_signed_impl<short>
{
	typedef short type;
};

template <>
struct make_signed_impl<unsigned short>
{
	typedef short type;
};

template <>
struct make_signed_impl<int>
{
	typedef int type;
};

template <>
struct make_signed_impl<unsigned int>
{
	typedef int type;
};

template <>
struct make_signed_impl<long>
{
	typedef long type;
};

template <>
struct make_signed_impl<unsigned long>
{
	typedef long type;
};

template <>
struct make_signed_impl<platform::compiler::long_long>
{
	typedef platform::compiler::long_long type;
};

template <>
struct make_signed_impl<platform::compiler::unsigned_long_long>
{
	typedef platform::compiler::long_long type;
};

template <>
struct make_signed_impl<wchar_t>
{
	typedef conditional<(sizeof(wchar_t) >= sizeof(int)), int, short>::type
		type;
};


template <typename T>
struct make_unsigned_impl
{
};

template <>
struct make_unsigned_impl<char>
{
	typedef unsigned char type;
};

template <>
struct make_unsigned_impl<signed char>
{
	typedef unsigned char type;
};

template <>
struct make_unsigned_impl<unsigned char>
{
	typedef unsigned char type;
};

template <>
struct make_unsigned_impl<short>
{
	typedef unsigned short type;
};

template <>
struct make_unsigned_impl<unsigned short>
{
	typedef unsigned short type;
};

template <>
struct make_unsigned_impl<int>
{
	typedef unsigned int type;
};

template <>
struct make_unsigned_impl<unsigned int>
{
	typedef unsigned int type;
};

template <>
struct make_unsigned_impl<long>
{
	typedef unsigned long type;
};

template <>
struct make_unsigned_impl<unsigned long>
{
	typedef unsigned long type;
};

template <>
struct make_unsigned_impl<platform::compiler::long_long>
{
	typedef platform::compiler::unsigned_long_long type;
};

template <>
struct make_unsigned_impl<platform::compiler::unsigned_long_long>
{
	typedef platform::compiler::unsigned_long_long type;
};

template <>
struct make_unsigned_impl<wchar_t>
{
	typedef conditional<(sizeof(wchar_t) >= sizeof(int)), unsigned int,
	                    unsigned short>::type type;
};


template <typename T, bool = is_enum<T>::value>
struct make_signed_dispatch : make_signed_impl<T>
{
};

#if defined(CXX14_DETAIL_UNDERLYING_TYPE)
template <typename T>
struct make_signed_dispatch<T, true> : make_signed_impl<__underlying_type(T)>
{
};
#endif

template <typename T, bool = is_enum<T>::value>
struct make_unsigned_dispatch : make_unsigned_impl<T>
{
};

#if defined(CXX14_DETAIL_UNDERLYING_TYPE)
template <typename T>
struct make_unsigned_dispatch<T, true>
	: make_unsigned_impl<__underlying_type(T)>
{
};
#endif
}

template <typename T>
struct make_signed : detail::make_signed_dispatch<T>
{
};

template <typename T>
struct make_signed<const T>
{
	typedef typename make_signed<T>::type const type;
};

template <typename T>
struct make_signed<volatile T>
{
	typedef typename make_signed<T>::type volatile type;
};

template <typename T>
struct make_signed<const volatile T>
{
	typedef typename make_signed<T>::type const volatile type;
};

template <typename T>
struct make_unsigned : detail::make_unsigned_dispatch<T>
{
};

template <typename T>
struct make_unsigned<const T>
{
	typedef typename make_unsigned<T>::type const type;
};

template <typename T>
struct make_unsigned<volatile T>
{
	typedef typename make_unsigned<T>::type volatile type;
};

template <typename T>
struct make_unsigned<const volatile T>
{
	typedef typename make_unsigned<T>::type const volatile type;
};

namespace detail
{
template <typename T, bool = is_array<typename remove_reference<T>::type>::value,
          bool = is_function<typename remove_reference<T>::type>::value>
struct decay_impl
{
	typedef typename remove_cv<typename remove_reference<T>::type>::type type;
};

template <typename T>
struct decay_impl<T, true, false>
{
	typedef typename remove_extent<typename remove_reference<T>::type>::type
		*type;
};

template <typename T>
struct decay_impl<T, false, true>
{
	typedef typename add_pointer<typename remove_reference<T>::type>::type type;
};
}

template <typename T>
struct decay : detail::decay_impl<T>
{
};

namespace detail
{
template <typename T>
struct declval_result
{
	typedef typename remove_reference<T>::type &type;
};

template <>
struct declval_result<void>
{
	typedef void type;
};

template <>
struct declval_result<const void>
{
	typedef void type;
};

template <>
struct declval_result<volatile void>
{
	typedef void type;
};

template <>
struct declval_result<const volatile void>
{
	typedef void type;
};
}

template <typename T>
typename detail::declval_result<T>::type declval() throw();

namespace detail
{
struct none
{
};
template <typename A, typename B,
          bool = (is_enum<A>::value || is_enum<B>::value)
                 && !is_same<A, B>::value>
struct common_type2_expr
{
	typedef typename decay<CXX14_TYPEOF(false ? declval<A>() : declval<B>())>::type type;
};

template <typename A, typename B>
struct common_type2_expr<A, B, true>
{
	typedef typename decay<CXX14_TYPEOF(false ? +declval<A>() : +declval<B>())>::type type;
};

template <typename A, typename B, bool = is_void<A>::value && is_void<B>::value>
struct common_type2_impl
{
	typedef typename common_type2_expr<A, B>::type type;
};

template <typename A, typename B>
struct common_type2_impl<A, B, true>
{
	typedef void type;
};

template <typename A, typename B>
struct common_type2
	: common_type2_impl<typename decay<A>::type, typename decay<B>::type>
{
};
}

template <typename T1 = detail::none, typename T2 = detail::none,
          typename T3 = detail::none, typename T4 = detail::none,
          typename T5 = detail::none, typename T6 = detail::none,
          typename T7 = detail::none, typename T8 = detail::none>
struct common_type
	: detail::common_type2<
		  typename common_type<T1, T2, T3, T4, T5, T6, T7>::type, T8>
{
};

template <typename T1>
struct common_type<T1, detail::none, detail::none, detail::none, detail::none, detail::none, detail::none, detail::none>
	: decay<T1>
{
};

template <typename T1, typename T2>
struct common_type<T1, T2, detail::none, detail::none, detail::none, detail::none, detail::none, detail::none>
	: detail::common_type2<T1, T2>
{
};

template <typename T1, typename T2, typename T3>
struct common_type<T1, T2, T3, detail::none, detail::none, detail::none, detail::none, detail::none>
	: detail::common_type2<typename common_type<T1, T2>::type, T3>
{
};

template <typename T1, typename T2, typename T3, typename T4>
struct common_type<T1, T2, T3, T4, detail::none, detail::none, detail::none, detail::none>
	: detail::common_type2<typename common_type<T1, T2, T3>::type, T4>
{
};

template <typename T1, typename T2, typename T3, typename T4, typename T5>
struct common_type<T1, T2, T3, T4, T5, detail::none, detail::none, detail::none>
	: detail::common_type2<typename common_type<T1, T2, T3, T4>::type, T5>
{
};

template <typename T1, typename T2, typename T3, typename T4, typename T5, typename T6>
struct common_type<T1, T2, T3, T4, T5, T6, detail::none, detail::none>
	: detail::common_type2<typename common_type<T1, T2, T3, T4, T5>::type, T6>
{
};

template <typename T1, typename T2, typename T3, typename T4, typename T5, typename T6, typename T7>
struct common_type<T1, T2, T3, T4, T5, T6, T7, detail::none>
	: detail::common_type2<typename common_type<T1, T2, T3, T4, T5, T6>::type, T7>
{
};

template <>
struct common_type<detail::none, detail::none, detail::none, detail::none,
                   detail::none, detail::none, detail::none, detail::none>;

namespace detail
{
namespace type_traits
{
template <typename T>
struct copy_construct_probe
	: true_type
{
};

#if defined(CXX14_DETAIL_CLASSIC)
template <typename B, typename D,
          bool = is_class<B>::value && is_class<D>::value>
struct is_base_of_access_agnostic : false_type
{
};

template <typename B, typename D>
struct is_base_of_access_agnostic<B, D, true>
	: integral_constant<bool,
	    __is_base_of(typename remove_cv<B>::type,
	                 typename remove_cv<D>::type)>
{
};
#else
template <typename B, typename D>
struct is_base_of_access_agnostic
	: is_base_of<typename remove_cv<B>::type,
	             typename remove_cv<D>::type>
{
};
#endif

template <typename T, typename A1>
struct constructible1_same_source
	: integral_constant<bool,
	    is_same<typename remove_cv<
	                typename remove_reference<A1>::type>::type,
	            typename remove_cv<T>::type>::value
	        || (is_class<typename remove_cv<
	                 typename remove_reference<A1>::type>::type>::value
	            && is_class<typename remove_cv<T>::type>::value
	            && is_base_of_access_agnostic<
	                   typename remove_cv<T>::type,
	                   typename remove_cv<
	                       typename remove_reference<A1>::type>::type>::value)>
{
};

template <typename From, typename To>
struct constructible_ref_probe
{
	static char test(const To &);

	static char (&test(...))[2];

	static const bool value = (sizeof(test(declval<From>())) == 1);
};

template <typename From, typename To>
const bool constructible_ref_probe<From, To>::value;

template <typename From, typename To,
          bool = is_abominable_function<From>::value>
struct constructible_ref_probe_safe : constructible_ref_probe<From, To>
{
};

template <typename From, typename To>
struct constructible_ref_probe_safe<From, To, true> : false_type
{
};

}
}

namespace detail
{
template <typename From, typename To>
struct is_convertible_probe
{
	static char test(To);
	static char (&test(...))[2];

	static const bool value = sizeof(test(declval<From>())) == 1;
};

template <typename From, typename To>
const bool is_convertible_probe<From, To>::value;

template <typename From, typename To,
          bool = is_abominable_function<From>::value>
struct is_convertible_probe_safe : is_convertible_probe<From, To>
{
};

template <typename From, typename To>
struct is_convertible_probe_safe<From, To, true> : false_type
{
};

template <typename T>
struct is_const_nonvolatile
	: integral_constant<bool, is_const<T>::value && !is_volatile<T>::value>
{
};

template <typename From, typename To>
struct is_convertible_needs_rvalue_probe
	: integral_constant<bool,
	    is_lvalue_reference<To>::value
	    && !is_const_nonvolatile<
	           typename remove_reference<To>::type>::value
	    && !is_lvalue_reference<From>::value>
{
};

template <typename T, typename To>
struct is_convertible_prvalue_probe
{
	static T make_rvalue();

	static char test(To);
	static char (&test(...))[2];

	static const bool value = sizeof(test(make_rvalue())) == 1;
};

template <typename T, typename To>
const bool is_convertible_prvalue_probe<T, To>::value;

#if defined(CXX14_DETAIL_CLASSIC)
template <typename From, bool = is_reference<From>::value>
struct is_convertible_rvalue_category_ref : integral_constant<int, 3>
{
};

template <typename From>
struct is_convertible_rvalue_category_ref<From, false>
	: integral_constant<int,
	    is_array<From>::value
	        ? 0
	        : (is_function<From>::value
	               ? 3
	               : ((__is_class(From) || __is_union(From))
	                      ? (__is_abstract(From) ? 2 : 1)
	                      : 0))>
{
};

template <typename From>
struct is_convertible_rvalue_category
	: is_convertible_rvalue_category_ref<From>
{
};

template <typename From, typename To,
          int = is_convertible_rvalue_category<From>::value>
struct is_convertible_rvalue_dispatch;

template <typename From, typename To>
struct is_convertible_rvalue_dispatch<From, To, 0> : false_type
{
};

template <typename From, typename To>
struct is_convertible_rvalue_dispatch<From, To, 1>
	: integral_constant<bool, is_convertible_prvalue_probe<From, To>::value>
{
};

template <typename From, typename To>
struct is_convertible_rvalue_dispatch<From, To, 2>
	: integral_constant<bool, is_convertible_probe_safe<From, To>::value>
{
};

template <typename From, typename To>
struct is_convertible_rvalue_dispatch<From, To, 3>
	: integral_constant<bool, is_convertible_probe_safe<From, To>::value>
{
};
#endif

template <typename From, typename To>
struct is_convertible_value_probe : is_convertible_probe_safe<From, To>
{
};

template <typename From, typename To,
          bool = is_convertible_needs_rvalue_probe<From, To>::value>
struct is_convertible_probe_select : is_convertible_value_probe<From, To>
{
};

#if defined(CXX14_DETAIL_CLASSIC)
template <typename From, typename To>
struct is_convertible_probe_select<From, To, true>
	: is_convertible_rvalue_dispatch<From, To>
{
};
#endif

template <typename From, typename To,
          int = (is_void<From>::value ? 1 : 0) + (is_void<To>::value ? 2 : 0)>
struct is_convertible_impl;

template <typename From, typename To,
          bool = is_function<To>::value || is_array<To>::value
                 || is_abstract_class<To>::value>
struct is_convertible_impl_0 : false_type
{
};

template <typename From, typename To,
          bool = is_class<To>::value || is_union<To>::value>
struct is_convertible_class_impl : is_convertible_probe_select<From, To>
{
};

template <typename From, typename To,
          bool = detail::type_traits::constructible1_same_source<To, From>::value>
struct is_convertible_class_same_source_impl
	: detail::type_traits::constructible_ref_probe_safe<From, typename remove_cv<To>::type>
{
};

template <typename From, typename To>
struct is_convertible_class_same_source_impl<From, To, true>
	: detail::type_traits::copy_construct_probe<typename remove_cv<To>::type>
{
};

template <typename From, typename To>
struct is_convertible_class_impl<From, To, true>
	: is_convertible_class_same_source_impl<From, To>
{
};

template <typename From, typename To>
struct is_convertible_impl_0<From, To, false>
	: is_convertible_class_impl<From, To>
{
};

template <typename From, typename To>
struct is_convertible_impl<From, To, 0> : is_convertible_impl_0<From, To>
{
};

template <typename From, typename To>
struct is_convertible_impl<From, To, 1> : false_type
{
};

template <typename From, typename To>
struct is_convertible_impl<From, To, 2> : false_type
{
};

template <typename From, typename To>
struct is_convertible_impl<From, To, 3> : true_type
{
};
}

using detail::none;

namespace detail
{
#if defined(CXX14_DETAIL_IS_CONVERTIBLE)
#if CXX14_COMPILER_MSVC_BEFORE_1900
template <typename From, typename To,
          bool = is_function<From>::value && is_pointer<To>::value &&
                 is_function<typename remove_pointer<To>::type>::value>
struct is_convertible_function_ptr_select : false_type
{
};

template <typename From, typename To>
struct is_convertible_function_ptr_select<From, To, true>
	: integral_constant<bool,
	    is_same<From, typename remove_pointer<To>::type>::value>
{
};

template <typename From, typename To,
          bool = is_function<From>::value || is_function<To>::value>
struct is_convertible_builtin_select
	: integral_constant<bool, CXX14_DETAIL_IS_CONVERTIBLE(From, To)>
{
};

template <typename From, typename To>
struct is_convertible_builtin_select<From, To, true>
	: is_convertible_function_ptr_select<From, To>
{
};
#else
template <typename From, typename To, bool _Same>
struct is_convertible_function_ptr_same
	: integral_constant<bool, CXX14_DETAIL_IS_CONVERTIBLE(From, To)>
{
};

template <typename From, typename To>
struct is_convertible_function_ptr_same<From, To, false> : false_type
{
};

template <typename From, typename To,
          bool = is_function<From>::value && is_pointer<To>::value &&
                 is_function<typename remove_pointer<To>::type>::value>
struct is_convertible_function_ptr_select
	: is_convertible_function_ptr_same<
	      From, To,
	      is_same<From, typename remove_pointer<To>::type>::value>
{
};

template <typename From, typename To>
struct is_convertible_function_ptr_select<From, To, false>
	: integral_constant<bool, CXX14_DETAIL_IS_CONVERTIBLE(From, To)>
{
};

template <typename From, typename To,
          bool = is_abominable_function<From>::value ||
                 is_abominable_function<To>::value>
struct is_convertible_builtin_select
	: is_convertible_function_ptr_select<From, To>
{
};

template <typename From, typename To>
struct is_convertible_builtin_select<From, To, true> : false_type
{
};
#endif
#else
template <typename From, typename To>
struct is_convertible_access_risk_shape
{
	typedef typename remove_cv<
	    typename remove_reference<From>::type>::type from_object;
	typedef typename remove_cv<
	    typename remove_reference<To>::type>::type to_object;
	typedef typename remove_cv<
	    typename remove_pointer<from_object>::type>::type from_core;
	typedef typename remove_cv<
	    typename remove_pointer<to_object>::type>::type to_core;

	enum
	{
		ref_class = is_reference<To>::value && is_class<to_object>::value
		            && is_class<from_object>::value
		            && !is_same<from_object, to_object>::value,
		ptr_class = is_pointer<to_object>::value && is_class<to_core>::value
		            && is_pointer<from_object>::value
		            && is_class<from_core>::value
		            && !is_same<from_core, to_core>::value,
		value = ref_class ? 1 : (ptr_class ? 2 : 0)
	};
};

#if defined(CXX14_DETAIL_CLASSIC)
template <typename From, typename To,
          int = is_convertible_access_risk_shape<From, To>::value>
struct is_convertible_access_risk : false_type
{
};

template <typename From, typename To>
struct is_convertible_access_risk<From, To, 1>
	: integral_constant<bool,
	    !is_convertible_needs_rvalue_probe<From, To>::value
	    && __is_base_of(
	           typename remove_cv<
	               typename remove_reference<To>::type>::type,
	           typename remove_cv<
	               typename remove_reference<From>::type>::type)>
{
};

template <typename From, typename To>
struct is_convertible_access_risk<From, To, 2>
	: integral_constant<bool,
	    !is_convertible_needs_rvalue_probe<From, To>::value
	    && __is_base_of(
	           typename remove_cv<
	               typename remove_pointer<
	                   typename remove_cv<
	                       typename remove_reference<To>::type>::type>::type>::type,
	           typename remove_cv<
	               typename remove_pointer<
	                   typename remove_cv<
	                       typename remove_reference<From>::type>::type>::type>::type)>
{
};
#else
template <typename From, typename To>
struct is_convertible_access_risk : false_type
{
};
#endif

template <typename From, typename To,
          bool = is_convertible_access_risk<From, To>::value>
struct is_convertible_builtin_select
	: integral_constant<bool, is_convertible_impl<From, To>::value>
{
};

template <typename From, typename To>
struct is_convertible_builtin_select<From, To, true> : true_type
{
};
#endif
}

template <typename From, typename To>
struct is_convertible : detail::is_convertible_builtin_select<From, To>
{
};

namespace detail
{
#if defined(CXX14_DETAIL_CLASSIC)
template <typename T>
struct is_class_impl : integral_constant<bool, __is_class(T)>
{
};

template <typename T>
struct is_union_impl : integral_constant<bool, __is_union(T)>
{
};
#else
template <typename U>
char is_class_probe(int U::*);

template <typename U>
char (&is_class_probe(...))[2];

template <typename T>
struct is_class_impl : integral_constant<bool, sizeof(is_class_probe<T>(0)) == 1>
{
};

template <typename T>
struct is_union_impl : false_type
{
};
#endif
}

template <typename T>
struct is_class : detail::is_class_impl<typename remove_cv<T>::type>
{
};

template <typename T>
struct is_union : detail::is_union_impl<typename remove_cv<T>::type>
{
};

namespace detail
{
#if defined(CXX14_DETAIL_CLASSIC)
template <typename T>
struct is_enum_impl : integral_constant<bool, __is_enum(T)>
{
};
#else
template <typename T>
struct is_enum_impl
	: integral_constant<bool, !is_void<T>::value && !is_arithmetic<T>::value
					&& !is_pointer<T>::value && !is_reference<T>::value
					&& !is_array<T>::value && !is_function<T>::value
					&& !is_member_pointer<T>::value && !is_class<T>::value>
{
};
#endif
}

template <typename T>
struct is_enum : detail::is_enum_impl<typename remove_cv<T>::type>
{
};

template <typename T>
struct is_scalar
	: integral_constant<bool, is_arithmetic<T>::value || is_enum<T>::value
					|| is_pointer<T>::value || is_member_pointer<T>::value>
{
};

template <typename T>
struct is_compound
	: integral_constant<bool, !is_fundamental<T>::value && !is_void<T>::value>
{
};

namespace detail
{
template <typename T>
struct _classic_pod_probe
{
	typedef typename remove_all_extents<T>::type _Base;

	enum
	{
		value = (is_void<_Base>::value || is_scalar<_Base>::value
		         || ((is_class<_Base>::value || is_union<_Base>::value)
		             && __has_trivial_constructor(_Base)
		             && __is_pod(_Base))) ? 1 : 0
	};
};

template <typename B, typename D>
struct is_base_relation_probe
{
	struct Host
	{
		operator B const volatile *() const;
		operator D const volatile *();
	};

	template <typename T>
	static char test(D const volatile *, T);

	static char (&test(B const volatile *, int))[2];

	enum
	{
		value = ((sizeof(test(Host(), 0)) == 1) ? 1 : 0)
	};
};

template <typename B, typename D,
          bool = is_class<B>::value && is_class<D>::value>
struct is_base_of_impl : false_type
{
};

template <typename B, typename D>
struct is_base_of_impl<B, D, true>
	: integral_constant<bool,
	    is_base_relation_probe<B, D>::value || is_same<B, D>::value>
{
};

template <typename T, bool = (is_class<T>::value || is_union<T>::value)>
struct is_complete_class_probe : false_type
{
};

template <typename T>
struct is_complete_class_probe<T, true>
{
	template <typename U>
	static char test(char (*)[sizeof(U)]);

	template <typename U>
	static char (&test(...))[2];

	static const bool value = (sizeof(test<T>(0)) == 1);
};

template <typename T>
const bool is_complete_class_probe<T, true>::value;

#if defined(CXX14_DETAIL_CLASSIC)
template <typename B, typename D,
          bool = is_class<B>::value && is_class<D>::value
                 && is_complete_class_probe<B>::value
                 && is_complete_class_probe<D>::value>
struct is_base_of_cv_dispatch : is_base_of_impl<B, D>
{
};

template <typename B, typename D>
struct is_base_of_cv_dispatch<B, D, true>
	: integral_constant<bool, __is_base_of(B, D)>
{
};

template <typename B, typename D>
struct is_base_of_cv
	: is_base_of_cv_dispatch<typename remove_cv<B>::type,
	                         typename remove_cv<D>::type>
{
};
#else
template <typename B, typename D>
struct is_base_of_cv : is_base_of_impl<typename remove_cv<B>::type,
                                       typename remove_cv<D>::type>
{
};
#endif
}

template <typename B, typename D>
struct is_base_of
	: integral_constant<bool, detail::is_base_of_cv<B, D>::value>
{
};

namespace detail
{
#if defined(CXX14_DETAIL_CLASSIC)
template <typename T>
struct is_empty_impl
	: integral_constant<bool, is_class<T>::value && __is_empty(T)>
{
};
#else
template <typename T, bool = is_class<T>::value>
struct is_empty_impl : false_type
{
};

template <typename T>
struct is_empty_impl<T, true> : integral_constant<bool, sizeof(T) == 1>
{
};
#endif
}

template <typename T>
struct is_empty : detail::is_empty_impl<typename remove_cv<T>::type>
{
};

namespace detail
{
#if defined(CXX14_DETAIL_CLASSIC)
template <typename T>
struct is_polymorphic_impl : integral_constant<bool, __is_polymorphic(T)>
{
};

template <typename T>
struct is_abstract_impl : integral_constant<bool, __is_abstract(T)>
{
};

template <typename T>
struct has_virtual_destructor_impl : integral_constant<bool, __has_virtual_destructor(T)>
{
};
#else
template <typename T>
struct is_polymorphic_impl : false_type
{
};

template <typename T>
struct is_abstract_impl : false_type
{
};

template <typename T>
struct has_virtual_destructor_impl : false_type
{
};
#endif
}

template <typename T>
struct is_polymorphic : detail::is_polymorphic_impl<typename remove_cv<T>::type>
{
};

template <typename T>
struct is_abstract : detail::is_abstract_impl<typename remove_cv<T>::type>
{
};

template <typename T>
struct has_virtual_destructor
	: detail::has_virtual_destructor_impl<typename remove_cv<T>::type>
{
};

namespace detail
{

template <typename T>
struct is_referenceable
	: integral_constant<bool, !is_void<T>::value && !is_function<T>::value>
{
};

template <typename T, bool = is_reference<T>::value>
struct copy_arg
{
	typedef const T &type;
};

template <typename T>
struct copy_arg<T, true>
{
	typedef typename remove_reference<T>::type &type;
};

template <typename T, bool = is_referenceable<T>::value>
struct copy_arg_safe
{
	typedef void type;
};

template <typename T>
struct copy_arg_safe<T, true>
{
	typedef typename copy_arg<T>::type type;
};

template <typename T, bool = is_reference<T>::value>
struct lref_arg
{
	typedef T &type;
};

template <typename T>
struct lref_arg<T, true>
{
	typedef typename remove_reference<T>::type &type;
};

#if !defined(CXX14_DETAIL_CONSTRUCTIBLE)
template <typename T, bool = is_class<T>::value || is_union<T>::value>
struct default_constructible_approx_impl
	: integral_constant<bool, is_scalar<T>::value>
{
};

template <typename T>
struct default_constructible_approx_impl<T, true>
#if defined(CXX14_DETAIL_CLASSIC)
	: integral_constant<bool, __is_pod(T) || __has_trivial_constructor(T)>
#else
	: false_type
#endif
{
};

template <typename T, bool = is_abstract_class<T>::value>
struct default_constructible_approx : default_constructible_approx_impl<T>
{
};

template <typename T>
struct default_constructible_approx<T, true> : false_type
{
};

template <typename T, typename A1,
          bool = detail::type_traits::constructible1_same_source<T, A1>::value>
struct constructible1_class_approx
	: detail::type_traits::constructible_ref_probe_safe<A1, typename remove_cv<T>::type>
{
};

template <typename T, typename A1>
struct constructible1_class_approx<T, A1, true>
	: detail::type_traits::copy_construct_probe<typename remove_cv<T>::type>
{
};

template <typename T, typename A1,
          bool = is_class<T>::value || is_union<T>::value>
struct constructible1_target_approx : constructible1_class_approx<T, A1>
{
};

template <typename T, typename A1>
struct constructible1_target_approx<T, A1, false>
	: integral_constant<bool, is_convertible<A1, T>::value>
{
};

template <typename T, typename A1,
          bool = is_void<T>::value || is_function<T>::value
                 || is_array<T>::value || is_abstract_class<T>::value>
struct constructible1_approx : false_type
{
};

template <typename T, typename A1>
struct constructible1_approx<T, A1, false>
	: constructible1_target_approx<T, A1>
{
};
#endif

#if defined(CXX14_DETAIL_TRIVIALLY_CONSTRUCTIBLE)  	&& !defined(CXX14_DETAIL_TRIVIALLY_CONSTRUCTIBLE_0ARG_UNSAFE)
template <typename T>
struct trivial_default_ctor_impl : integral_constant<bool, __is_trivially_constructible(T)>
{
};
#elif defined(CXX14_DETAIL_TRIVIALLY_CONSTRUCTIBLE)
template <typename T,
          bool = is_class<T>::value || is_union<T>::value>
struct trivial_default_ctor_unsafe_impl
	: integral_constant<bool, __is_trivially_constructible(T)>
{
};

template <typename T>
struct trivial_default_ctor_unsafe_impl<T, true>
#if defined(CXX14_DETAIL_TRIVIAL)
	: integral_constant<bool, __is_trivial(T)>
#else
	: false_type
#endif
{
};

template <typename T>
struct trivial_default_ctor_impl : trivial_default_ctor_unsafe_impl<T>
{
};
#elif defined(CXX14_DETAIL_CLASSIC)
template <typename T>
struct trivial_default_ctor_impl
	: integral_constant<bool,
	    _classic_pod_probe<T>::value || __has_trivial_constructor(T)>
{
};
#else
template <typename T>
struct trivial_default_ctor_impl : false_type
{
};
#endif

template <typename T, bool = is_referenceable<T>::value>
struct trivial_copy_ctor_impl : false_type
{
};

#if defined(CXX14_DETAIL_TRIVIALLY_CONSTRUCTIBLE)
template <typename T>
struct trivial_copy_ctor_impl<T, true>
	: integral_constant<bool, __is_trivially_constructible(
		  T, typename copy_arg<T>::type)>
{
};
#elif defined(CXX14_DETAIL_CLASSIC)
template <typename T>
struct trivial_copy_ctor_impl<T, true>
	: integral_constant<bool,
	    _classic_pod_probe<T>::value || __has_trivial_copy(T)>
{
};
#endif

template <typename T, bool = is_referenceable<T>::value>
struct trivial_copy_assign_impl : false_type
{
};

#if defined(CXX14_DETAIL_TRIVIALLY_ASSIGNABLE)
template <typename T>
struct trivial_copy_assign_impl<T, true>
	: integral_constant<bool, __is_trivially_assignable(
		  typename lref_arg<T>::type, typename copy_arg<T>::type)>
{
};
#elif defined(CXX14_DETAIL_CLASSIC)
template <typename T>
struct trivial_copy_assign_impl<T, true>
	: integral_constant<bool,
	    _classic_pod_probe<T>::value || __has_trivial_assign(T)>
{
};
#endif

#if defined(CXX14_DETAIL_TRIVIALLY_DESTRUCTIBLE)
template <typename T>
struct trivial_dtor_impl_base
	: integral_constant<bool,
	    (!(is_class<T>::value || is_union<T>::value)
	     || is_destructible<T>::value)
	    && __is_trivially_destructible(T)>
{
};
#elif defined(CXX14_DETAIL_CLASSIC)
template <typename T>
struct trivial_dtor_impl_base
	: integral_constant<bool, !is_void<T>::value
	    && (_classic_pod_probe<T>::value
	        || ((!(is_class<T>::value || is_union<T>::value)
	             || is_destructible<T>::value)
	            && __has_trivial_destructor(T)))>
{
};
#else
template <typename T>
struct trivial_dtor_impl_base : false_type
{
};
#endif

template <typename T, bool = is_array<T>::value>
struct trivial_dtor_dispatch : trivial_dtor_impl_base<T>
{
};

template <typename T, ::std::size_t N>
struct trivial_dtor_dispatch<T[N], true> : trivial_dtor_dispatch<T>
{
};

template <typename T>
struct trivial_dtor_dispatch<T[], true> : true_type
{
};


#if defined(CXX14_DETAIL_NOTHROW_CONSTRUCTIBLE)
template <typename T>
struct nothrow_default_ctor_impl : integral_constant<bool, __is_nothrow_constructible(T)>
{
};
#elif defined(CXX14_DETAIL_CLASSIC)
template <typename T>
struct nothrow_default_ctor_impl
	: integral_constant<bool,
	    _classic_pod_probe<T>::value || __has_nothrow_constructor(T)>
{
};
#else
template <typename T>
struct nothrow_default_ctor_impl : false_type
{
};
#endif

template <typename T, bool = is_referenceable<T>::value>
struct nothrow_copy_ctor_impl : false_type
{
};

#if defined(CXX14_DETAIL_NOTHROW_CONSTRUCTIBLE)
template <typename T>
struct nothrow_copy_ctor_impl<T, true>
	: integral_constant<bool, __is_nothrow_constructible(
		  T, typename copy_arg<T>::type)>
{
};
#elif defined(CXX14_DETAIL_CLASSIC)
template <typename T>
struct nothrow_copy_ctor_impl<T, true>
	: integral_constant<bool,
	    _classic_pod_probe<T>::value || __has_nothrow_copy(T)>
{
};
#endif

template <typename T, bool = is_referenceable<T>::value>
struct nothrow_copy_assign_impl : false_type
{
};

#if defined(CXX14_DETAIL_NOTHROW_ASSIGNABLE)
template <typename T>
struct nothrow_copy_assign_impl<T, true>
	: integral_constant<bool, __is_nothrow_assignable(
		  typename lref_arg<T>::type, typename copy_arg<T>::type)>
{
};
#elif defined(CXX14_DETAIL_CLASSIC)
template <typename T>
struct nothrow_copy_assign_impl<T, true>
	: integral_constant<bool,
	    _classic_pod_probe<T>::value || __has_nothrow_assign(T)>
{
};
#endif


#if defined(CXX14_DETAIL_NOTHROW_DESTRUCTIBLE)
template <typename T>
struct nothrow_dtor_impl_base : integral_constant<bool, __is_nothrow_destructible(T)>
{
};
#elif defined(CXX14_DETAIL_CLASSIC)
template <typename T>
struct nothrow_dtor_impl_base
	: integral_constant<bool, !is_void<T>::value && !is_function<T>::value
	                && (!(is_class<T>::value || is_union<T>::value)
	                    || __has_trivial_destructor(T))>
{
};
#else
template <typename T>
struct nothrow_dtor_impl_base
	: integral_constant<bool, !is_void<T>::value && !is_function<T>::value
	                && !(is_class<T>::value || is_union<T>::value)>
{
};
#endif

#if defined(CXX14_DETAIL_DESTRUCTIBLE)
template <typename T>
struct destructible_impl_base : integral_constant<bool, __is_destructible(T)>
{
};
#elif defined(CXX14_DETAIL_CLASSIC)
template <typename T>
struct destructible_impl_base
	: integral_constant<bool, !is_void<T>::value && !is_function<T>::value
	                && (!(is_class<T>::value || is_union<T>::value)
	                    || __has_trivial_destructor(T))>
{
};
#else
template <typename T>
struct destructible_impl_base
	: integral_constant<bool, !is_void<T>::value && !is_function<T>::value
	                && !(is_class<T>::value || is_union<T>::value)>
{
};
#endif

template <typename T, bool = is_array<T>::value>
struct destructible_array_impl : destructible_impl_base<T>
{
};

template <typename T, ::std::size_t N>
struct destructible_array_impl<T[N], true> : destructible_array_impl<T>
{
};

template <typename T>
struct destructible_array_impl<T[], true> : false_type
{
};

template <typename T>
struct destructible_impl : destructible_array_impl<T>
{
};

template <typename T, bool = is_array<T>::value>
struct nothrow_dtor_array_impl : nothrow_dtor_impl_base<T>
{
};

template <typename T, ::std::size_t N>
struct nothrow_dtor_array_impl<T[N], true> : nothrow_dtor_array_impl<T>
{
};

template <typename T>
struct nothrow_dtor_array_impl<T[], true> : false_type
{
};

template <typename T>
struct nothrow_dtor_impl : nothrow_dtor_array_impl<T>
{
};

#if !defined(CXX14_DETAIL_TRIVIALLY_CONSTRUCTIBLE)
template <typename T, typename A1>
struct trivial_construct1_approx
	: integral_constant<bool, is_same<A1, typename copy_arg_safe<T>::type>::value
	                && trivial_copy_ctor_impl<T>::value>
{
};
#endif

#if !defined(CXX14_DETAIL_NOTHROW_CONSTRUCTIBLE)
template <typename T, typename A1>
struct nothrow_construct1_approx
	: integral_constant<bool, is_same<A1, typename copy_arg_safe<T>::type>::value
	                && nothrow_copy_ctor_impl<T>::value>
{
};
#endif

#if defined(CXX14_DETAIL_ASSIGNABLE)
template <typename T, typename U>
struct assign_impl : integral_constant<bool, __is_assignable(T, U)>
{
};
#else
template <typename T, typename U,
          bool = is_void<U>::value || is_abominable_function<U>::value>
struct assign_probe
	: false_type
{
};

template <typename T, typename U>
struct assign_probe<T, U, true> : false_type
{
};

template <typename R, typename U,
          bool = is_class<R>::value || is_union<R>::value,
          bool = detail::type_traits::constructible1_same_source<R, U>::value>
struct assign_class_approx
	: detail::type_traits::constructible_ref_probe_safe<U, typename remove_cv<R>::type>
{
};

template <typename R, typename U>
struct assign_class_approx<R, U, false, true>
	: true_type
{
};

template <typename R, typename U,
          bool = is_class<R>::value || is_union<R>::value>
struct assign_referent_approx
	: integral_constant<bool, is_convertible<U, R>::value>
{
};

template <typename R, typename U>
struct assign_referent_approx<R, U, true>
	: assign_class_approx<R, U>
{
};

template <typename R, typename U, bool = is_const<R>::value>
struct assign_referent_const : false_type
{
};

template <typename R, typename U>
struct assign_referent_const<R, U, false> : assign_referent_approx<R, U>
{
};

template <typename T, typename U, bool = is_reference<T>::value>
struct assign_impl : false_type
{
};

template <typename T, typename U>
struct assign_impl<T, U, true>
	: assign_referent_const<typename remove_reference<T>::type, U>
{
};
#endif

#if defined(CXX14_DETAIL_TRIVIALLY_ASSIGNABLE)
template <typename T, typename U>
struct trivial_assign_impl : integral_constant<bool, __is_trivially_assignable(T, U)>
{
};
#else
template <typename T, typename U>
struct trivial_assign_impl : false_type
{
};
#endif

#if defined(CXX14_DETAIL_NOTHROW_ASSIGNABLE)
template <typename T, typename U>
struct nothrow_assign_impl : integral_constant<bool, __is_nothrow_assignable(T, U)>
{
};
#else
template <typename T, typename U>
struct nothrow_assign_impl : false_type
{
};
#endif

#if defined(CXX14_DETAIL_TRIVIAL)
template <typename T>
struct trivial_impl : integral_constant<bool, __is_trivial(T)>
{
};
#elif defined(CXX14_DETAIL_CLASSIC)
template <typename T>
struct trivial_impl : integral_constant<bool, _classic_pod_probe<T>::value>
{
};
#else
template <typename T>
struct trivial_impl : false_type
{
};
#endif

#if defined(CXX14_DETAIL_TRIVIALLY_COPYABLE)
template <typename T>
struct trivially_copyable_impl : integral_constant<bool, __is_trivially_copyable(T)>
{
};
#elif defined(CXX14_DETAIL_CLASSIC)
template <typename T>
struct trivially_copyable_impl
	: integral_constant<bool,
	    _classic_pod_probe<T>::value
	    || (__has_trivial_copy(T) && __has_trivial_assign(T)
	        && __has_trivial_destructor(T))>
{
};
#else
template <typename T>
struct trivially_copyable_impl : false_type
{
};
#endif

#if defined(CXX14_DETAIL_STANDARD_LAYOUT)
template <typename T>
struct standard_layout_impl : integral_constant<bool, __is_standard_layout(T)>
{
};
#elif defined(CXX14_DETAIL_CLASSIC)
template <typename T>
struct standard_layout_impl
	: integral_constant<bool, _classic_pod_probe<T>::value>
{
};
#else
template <typename T>
struct standard_layout_impl : false_type
{
};
#endif

#if defined(CXX14_DETAIL_DEFAULT_CONSTRUCT_PROBE)
template <typename T>
struct is_bounded_array_probe
{
	template <typename U>
	static char test(char (*)[sizeof(U)]);

	template <typename U>
	static char (&test(...))[2];

	enum
	{
		value = ((sizeof(test<T>(0)) == 1) ? 1 : 0)
	};
};

template <typename T, bool = is_array<T>::value>
struct default_construct_probe_dispatch;

template <typename T>
struct default_construct_probe
{
	typedef typename remove_cv<T>::type subject;

	template <typename U>
	static char construct_probe(int (*)[sizeof(new U)]);

	template <typename U>
	static char (&construct_probe(...))[2];

	template <typename U>
	static char dtor_probe(int (*)[sizeof((static_cast<U *>(0)->~U(), 0))]);

	template <typename U>
	static char (&dtor_probe(...))[2];

	enum
	{
		construct_ok = ((sizeof(construct_probe<subject>(0)) == 1) ? 1 : 0),
		dtor_ok = ((sizeof(dtor_probe<subject>(0)) == 1) ? 1 : 0),
		value = ((construct_ok && dtor_ok) ? 1 : 0)
	};
};

template <typename T>
struct default_construct_probe_dispatch<T, false> : default_construct_probe<T>
{
};

template <typename T, bool = is_bounded_array_probe<T>::value>
struct default_construct_array_dispatch : false_type
{
};

template <typename T>
struct default_construct_array_dispatch<T, true>
	: default_construct_probe_dispatch<typename remove_extent<T>::type>
{
};

template <typename T>
struct default_construct_probe_dispatch<T, true>
	: default_construct_array_dispatch<T>
{
};
#endif

template <typename T>
struct construct_impl_0_dispatch
#if defined(CXX14_DETAIL_DEFAULT_CONSTRUCT_PROBE)  	&& defined(CXX14_DETAIL_CONSTRUCTIBLE)
	: integral_constant<bool,
	    __is_constructible(T) && default_construct_probe_dispatch<T>::value>
#elif defined(CXX14_DETAIL_DEFAULT_CONSTRUCT_PROBE)
	: integral_constant<bool, default_construct_probe_dispatch<T>::value>
#elif defined(CXX14_DETAIL_CONSTRUCTIBLE)
	: integral_constant<bool, __is_constructible(T)>
#else
	: default_constructible_approx<T>
#endif
{
};

template <typename T>
struct construct_impl_0 : construct_impl_0_dispatch<T>
{
};

template <typename T, typename A1>
struct construct_impl_1
#if defined(CXX14_DETAIL_CONSTRUCTIBLE)
	: integral_constant<bool, __is_constructible(T, A1)>
#else
	: constructible1_approx<T, A1>
#endif
{
};

template <typename T, typename A1, typename A2>
struct construct_impl_2
#if defined(CXX14_DETAIL_CONSTRUCTIBLE)
	: integral_constant<bool, __is_constructible(T, A1, A2)>
#else
	: false_type
#endif
{
};

template <typename T, typename A1, typename A2, typename A3>
struct construct_impl_3
#if defined(CXX14_DETAIL_CONSTRUCTIBLE)
	: integral_constant<bool, __is_constructible(T, A1, A2, A3)>
#else
	: false_type
#endif
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4>
struct construct_impl_4
#if defined(CXX14_DETAIL_CONSTRUCTIBLE)
	: integral_constant<bool, __is_constructible(T, A1, A2, A3, A4)>
#else
	: false_type
#endif
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5>
struct construct_impl_5
#if defined(CXX14_DETAIL_CONSTRUCTIBLE)
	: integral_constant<bool, __is_constructible(T, A1, A2, A3, A4, A5)>
#else
	: false_type
#endif
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6>
struct construct_impl_6
#if defined(CXX14_DETAIL_CONSTRUCTIBLE)
	: integral_constant<bool, __is_constructible(T, A1, A2, A3, A4, A5, A6)>
#else
	: false_type
#endif
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7>
struct construct_impl_7
#if defined(CXX14_DETAIL_CONSTRUCTIBLE)
	: integral_constant<bool, __is_constructible(T, A1, A2, A3, A4, A5, A6, A7)>
#else
	: false_type
#endif
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8>
struct construct_impl_8
#if defined(CXX14_DETAIL_CONSTRUCTIBLE)
	: integral_constant<bool, __is_constructible(T, A1, A2, A3, A4, A5, A6, A7, A8)>
#else
	: false_type
#endif
{
};

template <typename T>
struct trivial_construct_impl_0
#if defined(CXX14_DETAIL_TRIVIALLY_CONSTRUCTIBLE)  	&& !defined(CXX14_DETAIL_TRIVIALLY_CONSTRUCTIBLE_0ARG_UNSAFE)
	: integral_constant<bool, __is_trivially_constructible(T)>
#else
	: trivial_default_ctor_impl<T>
#endif
{
};

template <typename T, typename A1,
          bool = is_void<T>::value || is_function<T>::value
                 || is_array<T>::value>
struct trivial_construct_impl_1_nonclass : false_type
{
};

template <typename A1>
struct trivial_construct_1_standard_source
{
	typedef typename remove_cv<
	    typename remove_reference<A1>::type>::type source_type;

	enum
	{
		value = ((!is_class<source_type>::value
		          && !is_union<source_type>::value)
		             ? 1
		             : 0)
	};
};

template <typename T, typename A1>
struct trivial_construct_ref_binding
{
	typedef typename remove_cv<
	    typename remove_reference<T>::type>::type target_type;
	typedef typename remove_cv<
	    typename remove_reference<A1>::type>::type source_type;

	enum
	{
		value = ((is_class<target_type>::value || is_union<target_type>::value)
		             ? ((is_same<target_type, source_type>::value
		                 || is_base_of<target_type, source_type>::value)
		                    ? 1
		                    : 0)
		             : ((!is_class<source_type>::value
		                 && !is_union<source_type>::value)
		                    ? 1
		                    : 0))
	};
};

template <typename T, typename A1>
struct trivial_construct_impl_1_nonclass<T, A1, false>
	: integral_constant<bool,
	    construct_impl_1<T, A1>::value
	        && (is_reference<T>::value
	                ? trivial_construct_ref_binding<T, A1>::value
	                : trivial_construct_1_standard_source<A1>::value)>
{
};

template <typename T, typename A1,
          bool = is_class<T>::value || is_union<T>::value>
struct trivial_construct_impl_1_dispatch
#if defined(CXX14_DETAIL_TRIVIALLY_CONSTRUCTIBLE)
	: integral_constant<bool, __is_trivially_constructible(T, A1)>
#else
	: trivial_construct1_approx<T, A1>
#endif
{
};

template <typename T, typename A1>
struct trivial_construct_impl_1_dispatch<T, A1, false>
	: trivial_construct_impl_1_nonclass<T, A1>
{
};

template <typename T, typename A1>
struct trivial_construct_impl_1 : trivial_construct_impl_1_dispatch<T, A1>
{
};

template <typename T, typename A1, typename A2>
struct trivial_construct_impl_2
#if defined(CXX14_DETAIL_TRIVIALLY_CONSTRUCTIBLE)
	: integral_constant<bool, __is_trivially_constructible(T, A1, A2)>
#else
	: false_type
#endif
{
};

template <typename T, typename A1, typename A2, typename A3>
struct trivial_construct_impl_3
#if defined(CXX14_DETAIL_TRIVIALLY_CONSTRUCTIBLE)
	: integral_constant<bool, __is_trivially_constructible(T, A1, A2, A3)>
#else
	: false_type
#endif
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4>
struct trivial_construct_impl_4
#if defined(CXX14_DETAIL_TRIVIALLY_CONSTRUCTIBLE)
	: integral_constant<bool, __is_trivially_constructible(T, A1, A2, A3, A4)>
#else
	: false_type
#endif
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5>
struct trivial_construct_impl_5
#if defined(CXX14_DETAIL_TRIVIALLY_CONSTRUCTIBLE)
	: integral_constant<bool, __is_trivially_constructible(T, A1, A2, A3, A4, A5)>
#else
	: false_type
#endif
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6>
struct trivial_construct_impl_6
#if defined(CXX14_DETAIL_TRIVIALLY_CONSTRUCTIBLE)
	: integral_constant<bool, __is_trivially_constructible(T, A1, A2, A3, A4, A5, A6)>
#else
	: false_type
#endif
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7>
struct trivial_construct_impl_7
#if defined(CXX14_DETAIL_TRIVIALLY_CONSTRUCTIBLE)
	: integral_constant<bool, __is_trivially_constructible(T, A1, A2, A3, A4, A5, A6, A7)>
#else
	: false_type
#endif
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8>
struct trivial_construct_impl_8
#if defined(CXX14_DETAIL_TRIVIALLY_CONSTRUCTIBLE)
	: integral_constant<bool, __is_trivially_constructible(T, A1, A2, A3, A4, A5, A6, A7, A8)>
#else
	: false_type
#endif
{
};

template <typename T>
struct nothrow_construct_impl_0
#if defined(CXX14_DETAIL_NOTHROW_CONSTRUCTIBLE)
	: integral_constant<bool, __is_nothrow_constructible(T)>
#else
	: nothrow_default_ctor_impl<T>
#endif
{
};

template <typename T, typename A1>
struct nothrow_construct_impl_1
#if defined(CXX14_DETAIL_NOTHROW_CONSTRUCTIBLE)
	: integral_constant<bool, __is_nothrow_constructible(T, A1)>
#else
	: nothrow_construct1_approx<T, A1>
#endif
{
};

template <typename T, typename A1, typename A2>
struct nothrow_construct_impl_2
#if defined(CXX14_DETAIL_NOTHROW_CONSTRUCTIBLE)
	: integral_constant<bool, __is_nothrow_constructible(T, A1, A2)>
#else
	: false_type
#endif
{
};

template <typename T, typename A1, typename A2, typename A3>
struct nothrow_construct_impl_3
#if defined(CXX14_DETAIL_NOTHROW_CONSTRUCTIBLE)
	: integral_constant<bool, __is_nothrow_constructible(T, A1, A2, A3)>
#else
	: false_type
#endif
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4>
struct nothrow_construct_impl_4
#if defined(CXX14_DETAIL_NOTHROW_CONSTRUCTIBLE)
	: integral_constant<bool, __is_nothrow_constructible(T, A1, A2, A3, A4)>
#else
	: false_type
#endif
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5>
struct nothrow_construct_impl_5
#if defined(CXX14_DETAIL_NOTHROW_CONSTRUCTIBLE)
	: integral_constant<bool, __is_nothrow_constructible(T, A1, A2, A3, A4, A5)>
#else
	: false_type
#endif
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6>
struct nothrow_construct_impl_6
#if defined(CXX14_DETAIL_NOTHROW_CONSTRUCTIBLE)
	: integral_constant<bool, __is_nothrow_constructible(T, A1, A2, A3, A4, A5, A6)>
#else
	: false_type
#endif
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7>
struct nothrow_construct_impl_7
#if defined(CXX14_DETAIL_NOTHROW_CONSTRUCTIBLE)
	: integral_constant<bool, __is_nothrow_constructible(T, A1, A2, A3, A4, A5, A6, A7)>
#else
	: false_type
#endif
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8>
struct nothrow_construct_impl_8
#if defined(CXX14_DETAIL_NOTHROW_CONSTRUCTIBLE)
	: integral_constant<bool, __is_nothrow_constructible(T, A1, A2, A3, A4, A5, A6, A7, A8)>
#else
	: false_type
#endif
{
};

template <typename T, bool = is_referenceable<T>::value>
struct copy_construct_impl : false_type
{
};

template <typename T>
struct copy_construct_impl<T, true>
	: construct_impl_1<T, typename copy_arg<T>::type>
{
};

template <typename T, bool = is_referenceable<T>::value>
struct copy_assign_impl : false_type
{
};

template <typename T>
struct copy_assign_impl<T, true>
	: assign_impl<typename lref_arg<T>::type, typename copy_arg<T>::type>
{
};

}

template <typename T, typename A1 = detail::none, typename A2 = detail::none, typename A3 = detail::none, typename A4 = detail::none, typename A5 = detail::none, typename A6 = detail::none, typename A7 = detail::none, typename A8 = detail::none> struct is_constructible
	: detail::construct_impl_8<T, A1, A2, A3, A4, A5, A6, A7, A8>
{
};

template <typename T>
struct is_constructible<T, detail::none, detail::none, detail::none, detail::none, detail::none, detail::none, detail::none, detail::none>
	: detail::construct_impl_0<T>
{
};

template <typename T, typename A1>
struct is_constructible<T, A1, detail::none, detail::none, detail::none, detail::none, detail::none, detail::none, detail::none>
	: detail::construct_impl_1<T, A1>
{
};

template <typename T, typename A1, typename A2>
struct is_constructible<T, A1, A2, detail::none, detail::none, detail::none, detail::none, detail::none, detail::none>
	: detail::construct_impl_2<T, A1, A2>
{
};

template <typename T, typename A1, typename A2, typename A3>
struct is_constructible<T, A1, A2, A3, detail::none, detail::none, detail::none, detail::none, detail::none>
	: detail::construct_impl_3<T, A1, A2, A3>
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4>
struct is_constructible<T, A1, A2, A3, A4, detail::none, detail::none, detail::none, detail::none>
	: detail::construct_impl_4<T, A1, A2, A3, A4>
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5>
struct is_constructible<T, A1, A2, A3, A4, A5, detail::none, detail::none, detail::none>
	: detail::construct_impl_5<T, A1, A2, A3, A4, A5>
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6>
struct is_constructible<T, A1, A2, A3, A4, A5, A6, detail::none, detail::none>
	: detail::construct_impl_6<T, A1, A2, A3, A4, A5, A6>
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7>
struct is_constructible<T, A1, A2, A3, A4, A5, A6, A7, detail::none>
	: detail::construct_impl_7<T, A1, A2, A3, A4, A5, A6, A7>
{
};

template <typename T>
struct is_default_constructible : is_constructible<T>
{
};

template <typename T>
struct is_copy_constructible : detail::copy_construct_impl<T>
{
};

template <typename T>
struct is_move_constructible : is_copy_constructible<T>
{
};

template <typename T, typename U>
struct is_assignable : detail::assign_impl<T, U>
{
};

template <typename T>
struct is_copy_assignable : detail::copy_assign_impl<T>
{
};

template <typename T>
struct is_move_assignable : is_copy_assignable<T>
{
};

template <typename T>
struct is_destructible : detail::destructible_impl<T>
{
};

template <typename T, typename A1 = detail::none, typename A2 = detail::none, typename A3 = detail::none, typename A4 = detail::none, typename A5 = detail::none, typename A6 = detail::none, typename A7 = detail::none, typename A8 = detail::none> struct is_trivially_constructible
	: integral_constant<bool, is_constructible<T, A1, A2, A3, A4, A5, A6, A7, A8>::value && detail::trivial_construct_impl_8<T, A1, A2, A3, A4, A5, A6, A7, A8>::value>
{
};

template <typename T>
struct is_trivially_constructible<T, detail::none, detail::none, detail::none, detail::none, detail::none, detail::none, detail::none, detail::none>
	: integral_constant<bool, is_constructible<T>::value && detail::trivial_construct_impl_0<T>::value>
{
};

template <typename T, typename A1>
struct is_trivially_constructible<T, A1, detail::none, detail::none, detail::none, detail::none, detail::none, detail::none, detail::none>
	: integral_constant<bool, is_constructible<T, A1>::value && detail::trivial_construct_impl_1<T, A1>::value>
{
};

template <typename T, typename A1, typename A2>
struct is_trivially_constructible<T, A1, A2, detail::none, detail::none, detail::none, detail::none, detail::none, detail::none>
	: integral_constant<bool, is_constructible<T, A1, A2>::value && detail::trivial_construct_impl_2<T, A1, A2>::value>
{
};

template <typename T, typename A1, typename A2, typename A3>
struct is_trivially_constructible<T, A1, A2, A3, detail::none, detail::none, detail::none, detail::none, detail::none>
	: integral_constant<bool, is_constructible<T, A1, A2, A3>::value && detail::trivial_construct_impl_3<T, A1, A2, A3>::value>
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4>
struct is_trivially_constructible<T, A1, A2, A3, A4, detail::none, detail::none, detail::none, detail::none>
	: integral_constant<bool, is_constructible<T, A1, A2, A3, A4>::value && detail::trivial_construct_impl_4<T, A1, A2, A3, A4>::value>
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5>
struct is_trivially_constructible<T, A1, A2, A3, A4, A5, detail::none, detail::none, detail::none>
	: integral_constant<bool, is_constructible<T, A1, A2, A3, A4, A5>::value && detail::trivial_construct_impl_5<T, A1, A2, A3, A4, A5>::value>
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6>
struct is_trivially_constructible<T, A1, A2, A3, A4, A5, A6, detail::none, detail::none>
	: integral_constant<bool, is_constructible<T, A1, A2, A3, A4, A5, A6>::value && detail::trivial_construct_impl_6<T, A1, A2, A3, A4, A5, A6>::value>
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7>
struct is_trivially_constructible<T, A1, A2, A3, A4, A5, A6, A7, detail::none>
	: integral_constant<bool, is_constructible<T, A1, A2, A3, A4, A5, A6, A7>::value && detail::trivial_construct_impl_7<T, A1, A2, A3, A4, A5, A6, A7>::value>
{
};

template <typename T>
struct is_trivially_default_constructible
	: integral_constant<bool,
	    is_default_constructible<T>::value
	        && is_trivially_constructible<T>::value>
{
};

template <typename T>
struct is_trivially_copy_constructible
	: integral_constant<bool,
	    is_copy_constructible<T>::value
	        && detail::trivial_copy_ctor_impl<T>::value>
{
};

template <typename T>
struct is_trivially_move_constructible : is_trivially_copy_constructible<T>
{
};

template <typename T, typename U>
struct is_trivially_assignable
	: integral_constant<bool,
	    is_assignable<T, U>::value
	        && detail::trivial_assign_impl<T, U>::value>
{
};

template <typename T>
struct is_trivially_copy_assignable
	: integral_constant<bool,
	    is_copy_assignable<T>::value
	        && detail::trivial_copy_assign_impl<T>::value>
{
};

template <typename T>
struct is_trivially_move_assignable : is_trivially_copy_assignable<T>
{
};

template <typename T>
struct is_trivially_destructible : detail::trivial_dtor_dispatch<T>
{
};

template <typename T>
struct is_trivial : detail::trivial_impl<T>
{
};

template <typename T>
struct is_trivially_copyable : detail::trivially_copyable_impl<T>
{
};

template <typename T>
struct is_standard_layout : detail::standard_layout_impl<T>
{
};

template <typename T, typename A1 = detail::none, typename A2 = detail::none, typename A3 = detail::none, typename A4 = detail::none, typename A5 = detail::none, typename A6 = detail::none, typename A7 = detail::none, typename A8 = detail::none> struct is_nothrow_constructible
	: integral_constant<bool, is_constructible<T, A1, A2, A3, A4, A5, A6, A7, A8>::value && detail::nothrow_construct_impl_8<T, A1, A2, A3, A4, A5, A6, A7, A8>::value>
{
};

template <typename T>
struct is_nothrow_constructible<T, detail::none, detail::none, detail::none, detail::none, detail::none, detail::none, detail::none, detail::none>
	: integral_constant<bool, is_constructible<T>::value && detail::nothrow_construct_impl_0<T>::value>
{
};

template <typename T, typename A1>
struct is_nothrow_constructible<T, A1, detail::none, detail::none, detail::none, detail::none, detail::none, detail::none, detail::none>
	: integral_constant<bool, is_constructible<T, A1>::value && detail::nothrow_construct_impl_1<T, A1>::value>
{
};

template <typename T, typename A1, typename A2>
struct is_nothrow_constructible<T, A1, A2, detail::none, detail::none, detail::none, detail::none, detail::none, detail::none>
	: integral_constant<bool, is_constructible<T, A1, A2>::value && detail::nothrow_construct_impl_2<T, A1, A2>::value>
{
};

template <typename T, typename A1, typename A2, typename A3>
struct is_nothrow_constructible<T, A1, A2, A3, detail::none, detail::none, detail::none, detail::none, detail::none>
	: integral_constant<bool, is_constructible<T, A1, A2, A3>::value && detail::nothrow_construct_impl_3<T, A1, A2, A3>::value>
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4>
struct is_nothrow_constructible<T, A1, A2, A3, A4, detail::none, detail::none, detail::none, detail::none>
	: integral_constant<bool, is_constructible<T, A1, A2, A3, A4>::value && detail::nothrow_construct_impl_4<T, A1, A2, A3, A4>::value>
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5>
struct is_nothrow_constructible<T, A1, A2, A3, A4, A5, detail::none, detail::none, detail::none>
	: integral_constant<bool, is_constructible<T, A1, A2, A3, A4, A5>::value && detail::nothrow_construct_impl_5<T, A1, A2, A3, A4, A5>::value>
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6>
struct is_nothrow_constructible<T, A1, A2, A3, A4, A5, A6, detail::none, detail::none>
	: integral_constant<bool, is_constructible<T, A1, A2, A3, A4, A5, A6>::value && detail::nothrow_construct_impl_6<T, A1, A2, A3, A4, A5, A6>::value>
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7>
struct is_nothrow_constructible<T, A1, A2, A3, A4, A5, A6, A7, detail::none>
	: integral_constant<bool, is_constructible<T, A1, A2, A3, A4, A5, A6, A7>::value && detail::nothrow_construct_impl_7<T, A1, A2, A3, A4, A5, A6, A7>::value>
{
};

template <typename T>
struct is_nothrow_default_constructible
	: integral_constant<bool,
	    is_default_constructible<T>::value
	        && is_nothrow_constructible<T>::value>
{
};

template <typename T>
struct is_nothrow_copy_constructible
	: integral_constant<bool,
	    is_copy_constructible<T>::value
	        && detail::nothrow_copy_ctor_impl<T>::value>
{
};

template <typename T>
struct is_nothrow_move_constructible : is_nothrow_copy_constructible<T>
{
};

template <typename T, typename U>
struct is_nothrow_assignable
	: integral_constant<bool,
	    is_assignable<T, U>::value
	        && detail::nothrow_assign_impl<T, U>::value>
{
};

template <typename T>
struct is_nothrow_copy_assignable
	: integral_constant<bool,
	    is_copy_assignable<T>::value
	        && detail::nothrow_copy_assign_impl<T>::value>
{
};

template <typename T>
struct is_nothrow_move_assignable : is_nothrow_copy_assignable<T>
{
};

template <typename T>
struct is_nothrow_destructible : detail::nothrow_dtor_impl<T>
{
};

#if defined(CXX14_DETAIL_UNDERLYING_TYPE)
template <typename T>
struct underlying_type
{
	typedef __underlying_type(T) type;
};
#else
template <typename T>
struct underlying_type
{
};
#endif

namespace detail
{
template <typename T, bool >
struct alignment_of_abstract
	: integral_constant< ::std::size_t, CXX14_ALIGNOF(T)>
{
};

template <typename T>
struct alignment_of_abstract<T, true>
	: integral_constant< ::std::size_t, CXX14_ALIGNOF_DIRECT(T)>
{
};

template <typename T, bool = is_class<T>::value>
struct alignment_of_impl : integral_constant< ::std::size_t, CXX14_ALIGNOF(T)>
{
};

template <typename T>
struct alignment_of_impl<T, true>
	: alignment_of_abstract<T, is_abstract<T>::value>
{
};
}

template <typename T>
struct alignment_of : detail::alignment_of_impl<T>
{
};

template <>
struct alignment_of<void>
{
};

template <>
struct alignment_of<const void>
{
};

template <>
struct alignment_of<volatile void>
{
};

template <>
struct alignment_of<const volatile void>
{
};

namespace detail
{
template < ::std::size_t Len, ::std::size_t Align>
struct aligned_storage_impl;

#define CXX14_DETAIL_ALIGNED_STORAGE_SPEC(ALIGN)                              \
CXX14_DIAGNOSTIC_PUSH_MSVC()                                                  \
CXX14_DIAGNOSTIC_IGNORE_MSVC(4324)                                            \
template < ::std::size_t Len>                                                    \
struct aligned_storage_impl<Len, ALIGN>                                       \
{                                                                             \
	          \
	typedef char _cxx14_size_check[(Len > 0) ? 1 : -1];                        \
\
\
\
\
\
\
\
\
                           \
	union type                                                                 \
	{                                                                          \
		unsigned char data[Len > ALIGN ? Len : ALIGN];                         \
		struct CXX14_ALIGNAS(ALIGN) aligner                                 \
		{                                                                      \
			char _cxx14_pad[ALIGN];                                            \
		} helper;                                                              \
	};                                                                         \
};                                                                            \
CXX14_DIAGNOSTIC_POP_MSVC()

CXX14_DETAIL_ALIGNED_STORAGE_SPEC(1)
CXX14_DETAIL_ALIGNED_STORAGE_SPEC(2)
CXX14_DETAIL_ALIGNED_STORAGE_SPEC(4)
CXX14_DETAIL_ALIGNED_STORAGE_SPEC(8)
CXX14_DETAIL_ALIGNED_STORAGE_SPEC(16)
CXX14_DETAIL_ALIGNED_STORAGE_SPEC(32)
CXX14_DETAIL_ALIGNED_STORAGE_SPEC(64)
CXX14_DETAIL_ALIGNED_STORAGE_SPEC(128)
CXX14_DETAIL_ALIGNED_STORAGE_SPEC(256)

#undef CXX14_DETAIL_ALIGNED_STORAGE_SPEC

template < ::std::size_t A, ::std::size_t B>
struct max_size : integral_constant< ::std::size_t, (A > B ? A : B)>
{
};
}

template < ::std::size_t Len, ::std::size_t Align = CXX14_ALIGNOF(long double)>
struct aligned_storage : detail::aligned_storage_impl<Len, Align>
{
};

namespace detail
{
template <typename T>
struct union_size_of : integral_constant< ::std::size_t, sizeof(T)>
{
};

template <>
struct union_size_of<none> : integral_constant< ::std::size_t, 0>
{
};

template <typename T>
struct union_align_of : alignment_of_impl<T>
{
};

template <>
struct union_align_of<none> : integral_constant< ::std::size_t, 0>
{
};

template < ::std::size_t A, ::std::size_t B, ::std::size_t C, ::std::size_t D,
          ::std::size_t E, ::std::size_t F, ::std::size_t G, ::std::size_t H>
struct max8
	: integral_constant<
		  ::std::size_t,
		  max_size<
			  max_size<
				  max_size<
					  max_size<max_size<max_size<max_size<A, B>::value, C>::value,
					           D>::value,
				           E>::value,
				  F>::value,
			  G>::value,
		  H>::value>
{
};
}

template < ::std::size_t Len, typename T1 = detail::none,
          typename T2 = detail::none, typename T3 = detail::none,
          typename T4 = detail::none, typename T5 = detail::none,
          typename T6 = detail::none, typename T7 = detail::none,
          typename T8 = detail::none>
struct aligned_union
{
 private:
	static const ::std::size_t _M_size_value =
		detail::max_size<
			detail::max8<Len, detail::union_size_of<T1>::value,
			             detail::union_size_of<T2>::value,
			             detail::union_size_of<T3>::value,
			             detail::union_size_of<T4>::value,
			             detail::union_size_of<T5>::value,
			             detail::union_size_of<T6>::value,
			             detail::union_size_of<T7>::value>::value,
			detail::union_size_of<T8>::value>::value;
 public:
	static const ::std::size_t alignment_value =
		detail::max8<detail::union_align_of<T1>::value,
		             detail::union_align_of<T2>::value,
		             detail::union_align_of<T3>::value,
		             detail::union_align_of<T4>::value,
		             detail::union_align_of<T5>::value,
		             detail::union_align_of<T6>::value,
		             detail::union_align_of<T7>::value,
		             detail::union_align_of<T8>::value>::value;
	typedef typename aligned_storage<_M_size_value, alignment_value>::type type;
};

template < ::std::size_t Len, typename T1, typename T2, typename T3, typename T4,
           typename T5, typename T6, typename T7, typename T8>
const ::std::size_t aligned_union<Len, T1, T2, T3, T4, T5, T6, T7, T8>::alignment_value;

template < ::std::size_t Len>
struct aligned_union<Len, detail::none, detail::none, detail::none,
                     detail::none, detail::none, detail::none, detail::none,
                     detail::none>;

}

namespace cxx14
{
namespace detail
{
template <bool B>
struct static_assertion;

template <>
struct static_assertion<true>
{
	typedef char type;
};
}
}

#define CXX14_STATIC_ASSERT(cond, tag)                                       \
	typedef ::cxx14::detail::static_assertion<(bool)(cond)>::type           \
		CXX14_DETAIL_PP_CAT(tag, CXX14_DETAIL_PP_CAT(_, __LINE__))          \
			CXX14_ATTRIBUTE_UNUSED

#define CXX14_STATIC_ASSERT_DEPENDENT(cond, tag)                             \
	typedef typename ::cxx14::detail::static_assertion<(bool)(cond)>::type  \
		CXX14_DETAIL_PP_CAT(tag, CXX14_DETAIL_PP_CAT(_, __LINE__))          \
			CXX14_ATTRIBUTE_UNUSED

#undef CXX14_DETAIL_ALIGNED_STORAGE_SPEC

#endif
