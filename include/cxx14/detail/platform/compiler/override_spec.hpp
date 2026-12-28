// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#ifndef CXX14_DETAIL_PLATFORM_COMPILER_OVERRIDE_SPEC_HPP
#define CXX14_DETAIL_PLATFORM_COMPILER_OVERRIDE_SPEC_HPP 1

#include <cxx14/detail/platform/compiler/type_traits_language.hpp>
#include <cxx14/detail/platform/compiler/version.hpp>

#if CXX14_TT_CXX14
#  define CXX14_DETAIL_OVERRIDE override
#  define CXX14_DETAIL_FINAL final
#else
#  define CXX14_DETAIL_OVERRIDE
#  define CXX14_DETAIL_FINAL
#endif

#if CXX14_COMPILER_GNU_BEFORE_4007
#  define CXX14_DETAIL_IS_FINAL(_Tp) 0
#else
#  define CXX14_DETAIL_IS_FINAL(_Tp) __is_final(_Tp)
#endif

#endif
