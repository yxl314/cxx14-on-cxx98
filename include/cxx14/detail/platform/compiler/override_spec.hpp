// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
// virtual / override / final 属性平台映射（1.1.7）。
//
// 库主体以纯 C++98 语法实现；普通 C++98 模式没有 override/final 关键字。
// 业务头不写标准版本分支，统一使用下面的宏：
//   * C++14+ 标准模式（含 MSVC /std:c++14 及以上）：CXX14_DETAIL_OVERRIDE
//     落成 `override`、CXX14_DETAIL_FINAL 落成 `final`；
//   * C++98 / C++11 模式：两者展开为空（C++11 虽支持关键字，但本库只承诺
//     C++14 档的 override/final 语义，登记 B 类边界）。
//
// CXX14_DETAIL_IS_FINAL(_Tp) 是内部/兼容入口，不构成公开 API 承诺
// （is_final 维持 C 类明确不提供）。它统一 GCC<4.7 的回退，避免
// tuple / exception / hashtable 各自复制 pre47_compat 的宏污染面：
//   * GCC < 4.7：一律视为非 final（C++98 本无 final 语义）；
//   * 其余已适配编译器：使用 __is_final 内建 trait。
//
// 注意：不要把 CXX14_DETAIL_OVERRIDE 用在非成员函数或没有覆盖基类虚函数的
// 声明上；C++14 档由编译器按 override 规则检查，C++98 档展开为空。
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

#endif // CXX14_DETAIL_PLATFORM_COMPILER_OVERRIDE_SPEC_HPP
