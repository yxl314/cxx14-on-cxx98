// -*- C++ -*-
// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
// cxx14/detail/platform/os/single/clock.hpp —— 单线程退化时钟原语。
//
// 与 os/win32、os/posix 同名同形的平台契约：
//   struct clock {
//     enum { has_monotonic = 0 };          // 诚实降级：无单调时钟原语
//     static long long now_realtime_ns();  // time() 秒级
//     static long long now_monotonic_ns(); // has_monotonic=0，仅降级用（= wall）
//     static long long now_wall_ns();      // time() 秒级
//   };
// 实现口径（诚实降级）：不引入平台系统头，只用 C 标准 <time.h> 的 time()（秒级、墙钟，
// 系统时间被调整会跳变）。has_monotonic=0 时 now_monotonic_ns 返回 wall 值，仅为显式
// 降级口径、不承诺单调。不提供 sleep_for_ns（SINGLE 不伪造真实等待能力；上层
// this_thread::sleep_for 已有基于 chrono 的忙等降级）。
// 本目录是 OS 后端轴：允许原始平台宏、系统头与内建；业务头/select/ 不得模仿。

#ifndef CXX14_DETAIL_PLATFORM_OS_SINGLE_CLOCK_HPP
#define CXX14_DETAIL_PLATFORM_OS_SINGLE_CLOCK_HPP 1

#include <time.h>		// ::time（C 标准头；不引入 POSIX/Windows 头）

#include <cxx14/detail/platform/compiler/types.hpp>

namespace cxx14
{
namespace detail
{
namespace platform
{
namespace single
{

// C++98 无 long long 关键字（GCC/Clang 扩展），-pedantic 会告警；统一取
// platform/compiler/types.hpp 的 long_long（诊断抑制在平台层收口）。
typedef ::cxx14::detail::platform::compiler::long_long cxx14_single_ll;

struct clock
{
  // 诚实降级：单线程后端没有单调时钟原语（不拿墙钟冒充）。
  enum
  {
    has_monotonic = 0
  };

  /// 绝对 CLOCK_REALTIME 口径（Unix 纪元起的纳秒），time() 秒级精度。
  static cxx14_single_ll
  now_realtime_ns ();
  /// has_monotonic = 0：本实现返回墙钟值，仅为能力为 0 时的显式降级口径。
  static cxx14_single_ll
  now_monotonic_ns ();
  /// chrono system_clock 口径（与 realtime 相同）。
  static cxx14_single_ll
  now_wall_ns ();
};

// 后端内部辅助：绝对 CLOCK_REALTIME（秒+纳秒）→ 纳秒。
// SINGLE 无高精度时钟，仅用于 wait_address 的绝对超时比较（精度=秒）。
static inline cxx14_single_ll
deadline_ns (cxx14_single_ll __abs_sec, cxx14_single_ll __abs_nsec)
{
  // 1000000000 在 int 范围内，cast 后乘法按 64 位进行（无 LL 字面量告警）。
  return __abs_sec * 1000000000 + __abs_nsec;
}

inline cxx14_single_ll
clock::now_realtime_ns ()
{
  return static_cast<cxx14_single_ll> (::time (0)) * 1000000000;
}

inline cxx14_single_ll
clock::now_monotonic_ns ()
{
  // has_monotonic = 0：不承诺单调，仅显式降级到墙钟。
  return clock::now_realtime_ns ();
}

inline cxx14_single_ll
clock::now_wall_ns ()
{
  return clock::now_realtime_ns ();
}

} // namespace single
} // namespace platform
} // namespace detail
} // namespace cxx14

#endif // CXX14_DETAIL_PLATFORM_OS_SINGLE_CLOCK_HPP
