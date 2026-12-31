// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#ifndef CXX14_DETAIL_TRAITS_MINIMAL_HPP
#define CXX14_DETAIL_TRAITS_MINIMAL_HPP 1

namespace cxx14
{
namespace detail
{
namespace minimal
{

template<bool _B>
struct bool_constant
{
	static const bool value = _B;
	typedef bool value_type;
	typedef bool_constant type;

	operator value_type() const
	{
		return value;
	}

	value_type operator()() const
	{
		return value;
	}
};

template<bool _B>
const bool bool_constant<_B>::value;

typedef bool_constant<true> true_type;
typedef bool_constant<false> false_type;

template<bool _B, typename _T = void>
struct enable_if
{
};

template<typename _T>
struct enable_if<true, _T>
{
	typedef _T type;
};

template<bool _B, typename _T, typename _F>
struct conditional
{
	typedef _T type;
};

template<typename _T, typename _F>
struct conditional<false, _T, _F>
{
	typedef _F type;
};

template<typename _T, typename _U>
struct is_same : false_type
{
};

template<typename _T>
struct is_same<_T, _T> : true_type
{
};

template<typename _T>
struct is_const : false_type
{
};

template<typename _T>
struct is_const<const _T> : true_type
{
};

template<typename _T>
struct is_volatile : false_type
{
};

template<typename _T>
struct is_volatile<volatile _T> : true_type
{
};

template<typename _T>
struct remove_const
{
	typedef _T type;
};

template<typename _T>
struct remove_const<const _T>
{
	typedef _T type;
};

template<typename _T>
struct remove_volatile
{
	typedef _T type;
};

template<typename _T>
struct remove_volatile<volatile _T>
{
	typedef _T type;
};

template<typename _T>
struct remove_cv
{
	typedef typename remove_const<typename remove_volatile<_T>::type>::type type;
};

}
}
}

#endif
