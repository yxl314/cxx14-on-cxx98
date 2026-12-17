// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
#ifndef CXX14_DETAIL_PLATFORM_COMPILER_STDINT_HPP
#define CXX14_DETAIL_PLATFORM_COMPILER_STDINT_HPP 1

// cxx14/detail/platform/compiler/stdint.hpp —— 定宽整型别名（内部 detail；公开面见
// <cxx14/cstdint.hpp>）
//
// 别名**统一取宿主 C 库 <stdint.h> 的 typedef**（B13-AUDIT-01）：
//   * exact/least/ptr/max 族：编译器内建 __INT*_TYPE__ 与宿主 typedef 同型；
//   * **fast 族由实现定义**（"最快 ≥N 位"）：clang Linux 的内建
//     __INT_FAST16/32_TYPE__ = short/int，而 glibc LP64 的 int_fast16/32_t =
//     long/long、ILP32 的 int_fast16_t = int —— 内建 fast 族与 C 库 fast 族
//     **不保证同型**。公开面 cxx14::int_fast16_t 必须与 std::int_fast16_t 同型
//     才能 1:1 替换（混用宿主 INT_FAST16_MIN 才不会常量转换/变值），故类型与
//     limits/常量宏统一取同一来源：宿主 <stdint.h>。
//   * C++98 没有 <stdint.h> 的 C++ 包装，但 C99 <stdint.h> 在目标平台
//     （glibc/libc++/MSVC/mingw）均可用；本目录是 compiler 轴后端，允许 include
//     C99 定宽类型头（probe_std_deps S1/S6 的 C99 owner 目录）。
//   * 旧 glibc（CentOS 6 / glibc 2.12）在 C++98 下用
//     __STDC_LIMIT_MACROS / __STDC_CONSTANT_MACROS 门控 limits 与常量构造宏
//     （B13-AUDIT-02）：include 前临时定义、include 后恢复用户原状态。
//
// 历史：B13 之前用 __INT*_TYPE__ 内建宏 + __extension__ 规避 -Wlong-long 拼写；
// 该路径已被宿主 typedef 取代（无 long long 拼写，且 fast 族类型正确）。
// 别名只在 cxx14::detail 内部可见；本文件不是公开模块头。

#include <cstddef>

/* 旧 glibc C++98 的宏门控：只在「用户未定义」时临时定义，include 后恢复原状态
 * （C++11 起标准头无条件提供这些宏；对它们先定义再恢复无副作用）。哨兵宏在
 * include 后 #undef，不产生残留宏。 */
#if !defined(__STDC_LIMIT_MACROS)
# define CXX14_DETAIL_STDINT_LIMIT_MACROS_DEFINED 1
# define __STDC_LIMIT_MACROS 1
#endif
#if !defined(__STDC_CONSTANT_MACROS)
# define CXX14_DETAIL_STDINT_CONSTANT_MACROS_DEFINED 1
# define __STDC_CONSTANT_MACROS 1
#endif

#include <stdint.h>

#if defined(CXX14_DETAIL_STDINT_LIMIT_MACROS_DEFINED)
# undef __STDC_LIMIT_MACROS
# undef CXX14_DETAIL_STDINT_LIMIT_MACROS_DEFINED
#endif
#if defined(CXX14_DETAIL_STDINT_CONSTANT_MACROS_DEFINED)
# undef __STDC_CONSTANT_MACROS
# undef CXX14_DETAIL_STDINT_CONSTANT_MACROS_DEFINED
#endif

namespace cxx14
{
namespace detail
{

typedef ::int8_t int8_t;
typedef ::int16_t int16_t;
typedef ::int32_t int32_t;
typedef ::int64_t int64_t;
typedef ::uint8_t uint8_t;
typedef ::uint16_t uint16_t;
typedef ::uint32_t uint32_t;
typedef ::uint64_t uint64_t;

typedef ::int_least8_t int_least8_t;
typedef ::int_least16_t int_least16_t;
typedef ::int_least32_t int_least32_t;
typedef ::int_least64_t int_least64_t;
typedef ::uint_least8_t uint_least8_t;
typedef ::uint_least16_t uint_least16_t;
typedef ::uint_least32_t uint_least32_t;
typedef ::uint_least64_t uint_least64_t;
typedef ::int_fast8_t int_fast8_t;
typedef ::int_fast16_t int_fast16_t;
typedef ::int_fast32_t int_fast32_t;
typedef ::int_fast64_t int_fast64_t;
typedef ::uint_fast8_t uint_fast8_t;
typedef ::uint_fast16_t uint_fast16_t;
typedef ::uint_fast32_t uint_fast32_t;
typedef ::uint_fast64_t uint_fast64_t;

typedef ::intptr_t intptr_t;
typedef ::uintptr_t uintptr_t;

typedef ::intmax_t intmax_t;
// 最大定宽无符号整型（GCC C++14 <bitset> 的 unsigned long long 语义载体）。
typedef ::uintmax_t uintmax_t;

} // namespace detail
} // namespace cxx14

#endif // CXX14_DETAIL_PLATFORM_COMPILER_STDINT_HPP
