// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
#ifndef CXX14_DETAIL_PLATFORM_SELECT_TRAITS_HPP
#define CXX14_DETAIL_PLATFORM_SELECT_TRAITS_HPP 1

// cxx14/detail/platform/select/traits.hpp —— platform_traits<id> 能力查询
//
// 把「这个平台有没有某项能力」从业务头的 `#if CXX14_PLATFORM_HAS_*` 收进
// 类模板特化；字段只增不改，避免业务头出现两套判断。
//
// 用法：用 platform_traits<P>::has_pthread 做类模板特化/分派，避免在业务头写
// `#if CXX14_PLATFORM_HAS_PTHREAD`。
//
// 约束：select/ 只消费 detect.hpp 的归一化能力值，不出现原始宏、不含系统头；
// TMP 只做选择/适配，不承载 C++14 语义，不改变公开类型布局。
//
// 说明：字段值是「按 ID 的粗粒度能力」。同一 platform_id 下仍有平台差异（例如
// id_posix 在 Linux 与 macOS 上 has_futex 不同、MinGW 上 has_clock_gettime 走
// winpthreads），故此处直接引用 CXX14_PLATFORM_HAS_* 归一化宏取值；能力事实
// 仍只由 detect.hpp 探测。

#include <cxx14/detail/platform/select/platform_id.hpp>

namespace cxx14
{
namespace detail
{
namespace platform
{

/* 主模板不定义：未特化的 ID 是编译期错误，避免静默落空。 */
template<platform_id P>
struct platform_traits;

/* POSIX 后端（含 MinGW winpthreads）。 */
template<>
struct platform_traits<id_posix>
{
  enum
  {
    has_pthread = 1,
    has_futex = CXX14_PLATFORM_HAS_FUTEX,
    has_clock_gettime = CXX14_PLATFORM_HAS_CLOCK_GETTIME,
    has_syscall = CXX14_PLATFORM_HAS_SYSCALL,
    has_win32 = 0,
    has_single = 0
  };
};

/* Win32 后端（MSVC）。时钟/等待由 Win32 原语自实现，故 has_clock_gettime 为 0
 * （用 platform_backend 的 clock 类型而非 clock_gettime）。 */
template<>
struct platform_traits<id_win32>
{
  enum
  {
    has_pthread = 0,
    has_futex = 0,
    has_clock_gettime = 0,
    has_syscall = 0,
    has_win32 = 1,
    has_single = 0
  };
};

/* 单线程退化后端：所有阻塞/并发能力为 0，上层按「无等待能力」降级。 */
template<>
struct platform_traits<id_single>
{
  enum
  {
    has_pthread = 0,
    has_futex = 0,
    has_clock_gettime = CXX14_PLATFORM_HAS_CLOCK_GETTIME,
    has_syscall = 0,
    has_win32 = 0,
    has_single = 1
  };
};

} // namespace platform
} // namespace detail
} // namespace cxx14

#endif // CXX14_DETAIL_PLATFORM_SELECT_TRAITS_HPP
