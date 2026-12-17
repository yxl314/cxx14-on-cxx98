// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
#ifndef CXX14_DETAIL_PLATFORM_SELECT_PLATFORM_ID_HPP
#define CXX14_DETAIL_PLATFORM_SELECT_PLATFORM_ID_HPP 1

// cxx14/detail/platform/select/platform_id.hpp —— 平台 ID 枚举（TMP 分发地基）
//
// select/ 是「局部 TMP 分发」层：只消费 detect.hpp 产出的归一化宏/ID，**不出现
// 原始平台宏、不包含系统头、不做 #include 选择**。本头只定义 4 个轴的 ID 枚举；
// 能力查询见 traits.hpp，后端类型选择见 backend.hpp，异常 ABI 操作分发见
// exception_ops.hpp。
//
// TMP 约束：只用非类型模板参数（枚举）+ 类模板全特化/偏特化；C++98 下用 enum
// 常量表达；不使用 constexpr / decltype / variadic templates / 复杂 SFINAE。
// 注意：OS 轴由 detect.hpp 以 CXX14_PLATFORM_ID token 给出（三套 OS 后端与三个
// 枚举值一一对应）；编译器/架构/ABI 三轴的枚举保留为 TMP 分发类型，预处理侧只
// 用归一化能力宏（不做 #if ID 判断）。platform_guard 约束 select/ 不出现原始宏。

#include <cxx14/detail/platform/detect.hpp>

namespace cxx14
{
namespace detail
{
namespace platform
{

/* OS/线程后端轴：与 detail/platform/os/ 下三套后端一一对应。 */
enum platform_id
{
  id_posix  = 0,   /* POSIX（pthread）后端，含 MinGW winpthreads */
  id_win32  = 1,   /* MSVC/Win32 后端（<windows.h> 原语） */
  id_single = 2    /* 单线程退化后端（CXX14_GTHREAD_SINGLE / 无 pthread） */
};

enum compiler_id
{
  compiler_gnu   = 0,
  compiler_clang = 1,
  compiler_msvc  = 2,
  compiler_other = 3
};

enum arch_id
{
  arch_x86     = 0,
  arch_x86_64  = 1,
  arch_arm     = 2,
  arch_arm64   = 3,
  arch_generic = 4
};

enum abi_id
{
  abi_itanium = 0,  /* Itanium C++ EH（GCC/Clang，含 MinGW） */
  abi_msvc    = 1,  /* MSVC EH（MSVC / clang-cl） */
  abi_unknown = 2
};

} // namespace platform
} // namespace detail
} // namespace cxx14

#endif // CXX14_DETAIL_PLATFORM_SELECT_PLATFORM_ID_HPP
