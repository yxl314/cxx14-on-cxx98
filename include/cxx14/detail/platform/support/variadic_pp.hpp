// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#ifndef CXX14_VARIADIC_PP_HPP
#define CXX14_VARIADIC_PP_HPP 1

#include <cxx14/detail/platform/compiler/compiler.hpp>

#if CXX14_COMPILER_GNU_BEFORE_4006
# pragma GCC system_header
#else
CXX14_SYSTEM_HEADER
#endif

#define CXX14_DETAIL_PP_EXPAND(_x) _x
#define CXX14_PP_NARG(...)                                                     \
	CXX14_DETAIL_PP_EXPAND(                                                \
		CXX14_PP_NARG_(__VA_ARGS__, 16, 15, 14, 13, 12, 11, 10, 9, 8, 7, \
				6, 5, 4, 3, 2, 1, 0))
#define CXX14_PP_NARG_(a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, \
					   a14, a15, a16, n, ...)                              \
	n

#define CXX14_DETAIL_PP_CAT(a, b) CXX14_DETAIL_PP_CAT_(a, b)
#define CXX14_DETAIL_PP_CAT_(a, b) a##b
#define CXX14_DETAIL_PP_DISPATCH(prefix, n) CXX14_DETAIL_PP_CAT(prefix, n)

#define CXX14_DETAIL_PP_TYPENAME_0
#define CXX14_DETAIL_PP_TYPENAME_1 typename _A1
#define CXX14_DETAIL_PP_TYPENAME_2 typename _A1, typename _A2
#define CXX14_DETAIL_PP_TYPENAME_3 typename _A1, typename _A2, typename _A3
#define CXX14_DETAIL_PP_TYPENAME_4 typename _A1, typename _A2, typename _A3, typename _A4
#define CXX14_DETAIL_PP_TYPENAME_5                                                    \
	typename _A1, typename _A2, typename _A3, typename _A4, typename _A5
#define CXX14_DETAIL_PP_TYPENAME_6                                                    \
	typename _A1, typename _A2, typename _A3, typename _A4, typename _A5,      \
		typename _A6
#define CXX14_DETAIL_PP_TYPENAME_7                                                    \
	typename _A1, typename _A2, typename _A3, typename _A4, typename _A5,      \
		typename _A6, typename _A7
#define CXX14_DETAIL_PP_TYPENAME_8                                                    \
	typename _A1, typename _A2, typename _A3, typename _A4, typename _A5,      \
		typename _A6, typename _A7, typename _A8

#define CXX14_DETAIL_PP_CONST_PARAMS_0
#define CXX14_DETAIL_PP_CONST_PARAMS_1 const _A1& __a1
#define CXX14_DETAIL_PP_CONST_PARAMS_2 const _A1& __a1, const _A2& __a2
#define CXX14_DETAIL_PP_CONST_PARAMS_3                                                \
	const _A1& __a1, const _A2& __a2, const _A3& __a3
#define CXX14_DETAIL_PP_CONST_PARAMS_4                                                \
	const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4
#define CXX14_DETAIL_PP_CONST_PARAMS_5                                                \
	const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4,        \
		const _A5& __a5
#define CXX14_DETAIL_PP_CONST_PARAMS_6                                                \
	const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4,        \
		const _A5& __a5, const _A6& __a6
#define CXX14_DETAIL_PP_CONST_PARAMS_7                                                \
	const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4,        \
		const _A5& __a5, const _A6& __a6, const _A7& __a7
#define CXX14_DETAIL_PP_CONST_PARAMS_8                                                \
	const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4,        \
		const _A5& __a5, const _A6& __a6, const _A7& __a7, const _A8& __a8

#define CXX14_DETAIL_PP_ARG_NAMES_0
#define CXX14_DETAIL_PP_ARG_NAMES_1 __a1
#define CXX14_DETAIL_PP_ARG_NAMES_2 __a1, __a2
#define CXX14_DETAIL_PP_ARG_NAMES_3 __a1, __a2, __a3
#define CXX14_DETAIL_PP_ARG_NAMES_4 __a1, __a2, __a3, __a4
#define CXX14_DETAIL_PP_ARG_NAMES_5 __a1, __a2, __a3, __a4, __a5
#define CXX14_DETAIL_PP_ARG_NAMES_6 __a1, __a2, __a3, __a4, __a5, __a6
#define CXX14_DETAIL_PP_ARG_NAMES_7 __a1, __a2, __a3, __a4, __a5, __a6, __a7
#define CXX14_DETAIL_PP_ARG_NAMES_8 __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8

#define CXX14_DETAIL_PP_COMMA_IF_0
#define CXX14_DETAIL_PP_COMMA_IF_1 ,
#define CXX14_DETAIL_PP_COMMA_IF_2 ,
#define CXX14_DETAIL_PP_COMMA_IF_3 ,
#define CXX14_DETAIL_PP_COMMA_IF_4 ,
#define CXX14_DETAIL_PP_COMMA_IF_5 ,
#define CXX14_DETAIL_PP_COMMA_IF_6 ,
#define CXX14_DETAIL_PP_COMMA_IF_7 ,
#define CXX14_DETAIL_PP_COMMA_IF_8 ,

#define CXX14_TYPELIST_9(...) CXX14_TYPELIST_ARITY_ERROR__ONLY_1_TO_8
#define CXX14_TYPELIST_10(...) CXX14_TYPELIST_ARITY_ERROR__ONLY_1_TO_8
#define CXX14_TYPELIST_11(...) CXX14_TYPELIST_ARITY_ERROR__ONLY_1_TO_8
#define CXX14_TYPELIST_12(...) CXX14_TYPELIST_ARITY_ERROR__ONLY_1_TO_8
#define CXX14_TYPELIST_13(...) CXX14_TYPELIST_ARITY_ERROR__ONLY_1_TO_8
#define CXX14_TYPELIST_14(...) CXX14_TYPELIST_ARITY_ERROR__ONLY_1_TO_8
#define CXX14_TYPELIST_15(...) CXX14_TYPELIST_ARITY_ERROR__ONLY_1_TO_8
#define CXX14_TYPELIST_16(...) CXX14_TYPELIST_ARITY_ERROR__ONLY_1_TO_8

#define CXX14_TYPELIST(...)                                                    \
	CXX14_DETAIL_PP_EXPAND(                                                \
		CXX14_DETAIL_PP_DISPATCH(CXX14_TYPELIST_,                       \
					 CXX14_PP_NARG(__VA_ARGS__))(__VA_ARGS__))

#endif
