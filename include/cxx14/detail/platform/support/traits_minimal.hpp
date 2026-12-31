// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#ifndef CXX14_DETAIL_TRAITS_MINIMAL_HPP
#define CXX14_DETAIL_TRAITS_MINIMAL_HPP 1

#include <cstddef>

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
struct is_array : false_type
{
};

template<typename _T>
struct is_array<_T[]> : true_type
{
};

template<typename _T, ::std::size_t _N>
struct is_array<_T[_N]> : true_type
{
};

template<typename _T>
struct remove_extent
{
	typedef _T type;
};

template<typename _T>
struct remove_extent<_T[]>
{
	typedef _T type;
};

template<typename _T, ::std::size_t _N>
struct remove_extent<_T[_N]>
{
	typedef _T type;
};

template<typename _T, bool = is_array<_T>::value>
struct is_const_impl : false_type
{
};

template<typename _T>
struct is_const_impl<const _T, false> : true_type
{
};

template<typename _T>
struct is_const_impl<_T[], true>
	: is_const_impl<typename remove_extent<_T[]>::type>
{
};

template<typename _T, ::std::size_t _N>
struct is_const_impl<_T[_N], true>
	: is_const_impl<typename remove_extent<_T[_N]>::type>
{
};

template<typename _T>
struct is_const : is_const_impl<_T>
{
};

template<typename _T, bool = is_array<_T>::value>
struct is_volatile_impl : false_type
{
};

template<typename _T>
struct is_volatile_impl<volatile _T, false> : true_type
{
};

template<typename _T>
struct is_volatile_impl<_T[], true>
	: is_volatile_impl<typename remove_extent<_T[]>::type>
{
};

template<typename _T, ::std::size_t _N>
struct is_volatile_impl<_T[_N], true>
	: is_volatile_impl<typename remove_extent<_T[_N]>::type>
{
};

template<typename _T>
struct is_volatile : is_volatile_impl<_T>
{
};

template<typename _T, bool = is_array<_T>::value>
struct remove_const_impl
{
	typedef _T type;
};

template<typename _T>
struct remove_const_impl<const _T, false>
{
	typedef _T type;
};

template<typename _T>
struct remove_const_impl<_T[], true>
{
	typedef typename remove_const_impl<
	    typename remove_extent<_T[]>::type>::type type[];
};

template<typename _T, ::std::size_t _N>
struct remove_const_impl<_T[_N], true>
{
	typedef typename remove_const_impl<
	    typename remove_extent<_T[_N]>::type>::type type[_N];
};

template<typename _T>
struct remove_const : remove_const_impl<_T>
{
};

template<typename _T, bool = is_array<_T>::value>
struct remove_volatile_impl
{
	typedef _T type;
};

template<typename _T>
struct remove_volatile_impl<volatile _T, false>
{
	typedef _T type;
};

template<typename _T>
struct remove_volatile_impl<_T[], true>
{
	typedef typename remove_volatile_impl<
	    typename remove_extent<_T[]>::type>::type type[];
};

template<typename _T, ::std::size_t _N>
struct remove_volatile_impl<_T[_N], true>
{
	typedef typename remove_volatile_impl<
	    typename remove_extent<_T[_N]>::type>::type type[_N];
};

template<typename _T>
struct remove_volatile : remove_volatile_impl<_T>
{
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
