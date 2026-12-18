// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
// cxx14/functional/detail/arity_macros.hpp —— 0~8 元定长参数宏（内部实现）
#ifndef CXX14_FUNCTIONAL_DETAIL_ARITY_MACROS_HPP
#define CXX14_FUNCTIONAL_DETAIL_ARITY_MACROS_HPP 1

#define CXX14_FUNCTIONAL_TEMPLATE_PARAMS_0
#define CXX14_FUNCTIONAL_TEMPLATE_PARAMS_1 typename _A1
#define CXX14_FUNCTIONAL_TEMPLATE_PARAMS_2 typename _A1, typename _A2
#define CXX14_FUNCTIONAL_TEMPLATE_PARAMS_3 typename _A1, typename _A2, typename _A3
#define CXX14_FUNCTIONAL_TEMPLATE_PARAMS_4 typename _A1, typename _A2, typename _A3, typename _A4
#define CXX14_FUNCTIONAL_TEMPLATE_PARAMS_5 typename _A1, typename _A2, typename _A3, typename _A4, typename _A5
#define CXX14_FUNCTIONAL_TEMPLATE_PARAMS_6 typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6
#define CXX14_FUNCTIONAL_TEMPLATE_PARAMS_7 typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7
#define CXX14_FUNCTIONAL_TEMPLATE_PARAMS_8 typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8

#define CXX14_FUNCTIONAL_BYVALUE_PARAMS_0
#define CXX14_FUNCTIONAL_BYVALUE_PARAMS_1 _A1 __a1
#define CXX14_FUNCTIONAL_BYVALUE_PARAMS_2 _A1 __a1, _A2 __a2
#define CXX14_FUNCTIONAL_BYVALUE_PARAMS_3 _A1 __a1, _A2 __a2, _A3 __a3
#define CXX14_FUNCTIONAL_BYVALUE_PARAMS_4 _A1 __a1, _A2 __a2, _A3 __a3, _A4 __a4
#define CXX14_FUNCTIONAL_BYVALUE_PARAMS_5 _A1 __a1, _A2 __a2, _A3 __a3, _A4 __a4, _A5 __a5
#define CXX14_FUNCTIONAL_BYVALUE_PARAMS_6 _A1 __a1, _A2 __a2, _A3 __a3, _A4 __a4, _A5 __a5, _A6 __a6
#define CXX14_FUNCTIONAL_BYVALUE_PARAMS_7 _A1 __a1, _A2 __a2, _A3 __a3, _A4 __a4, _A5 __a5, _A6 __a6, _A7 __a7
#define CXX14_FUNCTIONAL_BYVALUE_PARAMS_8 _A1 __a1, _A2 __a2, _A3 __a3, _A4 __a4, _A5 __a5, _A6 __a6, _A7 __a7, _A8 __a8

#define CXX14_FUNCTIONAL_ARG_NAMES_0
#define CXX14_FUNCTIONAL_ARG_NAMES_1 __a1
#define CXX14_FUNCTIONAL_ARG_NAMES_2 __a1, __a2
#define CXX14_FUNCTIONAL_ARG_NAMES_3 __a1, __a2, __a3
#define CXX14_FUNCTIONAL_ARG_NAMES_4 __a1, __a2, __a3, __a4
#define CXX14_FUNCTIONAL_ARG_NAMES_5 __a1, __a2, __a3, __a4, __a5
#define CXX14_FUNCTIONAL_ARG_NAMES_6 __a1, __a2, __a3, __a4, __a5, __a6
#define CXX14_FUNCTIONAL_ARG_NAMES_7 __a1, __a2, __a3, __a4, __a5, __a6, __a7
#define CXX14_FUNCTIONAL_ARG_NAMES_8 __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8

#define CXX14_FUNCTIONAL_TYPE_PARAMS_0
#define CXX14_FUNCTIONAL_TYPE_PARAMS_1 _A1
#define CXX14_FUNCTIONAL_TYPE_PARAMS_2 _A1, _A2
#define CXX14_FUNCTIONAL_TYPE_PARAMS_3 _A1, _A2, _A3
#define CXX14_FUNCTIONAL_TYPE_PARAMS_4 _A1, _A2, _A3, _A4
#define CXX14_FUNCTIONAL_TYPE_PARAMS_5 _A1, _A2, _A3, _A4, _A5
#define CXX14_FUNCTIONAL_TYPE_PARAMS_6 _A1, _A2, _A3, _A4, _A5, _A6
#define CXX14_FUNCTIONAL_TYPE_PARAMS_7 _A1, _A2, _A3, _A4, _A5, _A6, _A7
#define CXX14_FUNCTIONAL_TYPE_PARAMS_8 _A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8

#define CXX14_FUNCTIONAL_REF_PARAMS_0
#define CXX14_FUNCTIONAL_REF_PARAMS_1 _A1& __a1
#define CXX14_FUNCTIONAL_REF_PARAMS_2 _A1& __a1, _A2& __a2
#define CXX14_FUNCTIONAL_REF_PARAMS_3 _A1& __a1, _A2& __a2, _A3& __a3
#define CXX14_FUNCTIONAL_REF_PARAMS_4 _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4
#define CXX14_FUNCTIONAL_REF_PARAMS_5 _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5
#define CXX14_FUNCTIONAL_REF_PARAMS_6 _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6
#define CXX14_FUNCTIONAL_REF_PARAMS_7 _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7
#define CXX14_FUNCTIONAL_REF_PARAMS_8 _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8

#define CXX14_FUNCTIONAL_CONSTREF_PARAMS_0
#define CXX14_FUNCTIONAL_CONSTREF_PARAMS_1 const _A1& __a1
#define CXX14_FUNCTIONAL_CONSTREF_PARAMS_2 const _A1& __a1, const _A2& __a2
#define CXX14_FUNCTIONAL_CONSTREF_PARAMS_3 const _A1& __a1, const _A2& __a2, const _A3& __a3
#define CXX14_FUNCTIONAL_CONSTREF_PARAMS_4 const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4
#define CXX14_FUNCTIONAL_CONSTREF_PARAMS_5 const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5
#define CXX14_FUNCTIONAL_CONSTREF_PARAMS_6 const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6
#define CXX14_FUNCTIONAL_CONSTREF_PARAMS_7 const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7
#define CXX14_FUNCTIONAL_CONSTREF_PARAMS_8 const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7, const _A8& __a8

#endif // CXX14_FUNCTIONAL_DETAIL_ARITY_MACROS_HPP
