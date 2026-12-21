// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
// constexpr 平台映射（1.1.6）。
//
// 库主体以纯 C++98 语法实现；C++14 用户编译时，公开 API 中标准要求
// constexpr 的函数/成员函数应能参与常量表达式。业务头不写标准版本分支，
// 统一使用本宏：
//   * C++14+ 标准模式（含 MSVC /std:c++14 及以上）：落成真正的 `constexpr`；
//   * C++98 / C++11 模式：展开为空（C++98 无 constexpr；C++11 的 constexpr
//     函数体限制严格，1.1.6 不承诺 C++11 档的常量表达式语义，登记 B 类边界）。
//
// 注意：本宏只修饰「在 C++14 常量求值中可用」的函数；不要把带动态分配、
// 异常抛出或非字面类型操作的函数标成 constexpr。C++14 档的严格验证会同时
// 用 static_assert/constexpr 变量证明其确实可用。
#ifndef CXX14_DETAIL_PLATFORM_COMPILER_CONSTEXPR_SPEC_HPP
#define CXX14_DETAIL_PLATFORM_COMPILER_CONSTEXPR_SPEC_HPP 1

#include <cxx14/detail/platform/compiler/type_traits_language.hpp>

#if CXX14_TT_CXX14
#  define CXX14_DETAIL_CONSTEXPR constexpr
#else
#  define CXX14_DETAIL_CONSTEXPR
#endif

#endif // CXX14_DETAIL_PLATFORM_COMPILER_CONSTEXPR_SPEC_HPP
