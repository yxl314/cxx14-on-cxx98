// -*- C++ -*-
// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
// cxx14/detail/platform/os/win32/clock.hpp —— Win32 时钟原语。
//
// 平台契约（与 os/posix、os/single 的 clock 同接口）：
//   struct clock {
//     enum { has_monotonic = 1 };
//     static LONGLONG now_realtime_ns();  // 绝对 CLOCK_REALTIME（Unix 纪元 ns）
//     static LONGLONG now_monotonic_ns(); // 仅 has_monotonic=1 有效（QPC）
//     static LONGLONG now_wall_ns();      // chrono system_clock 口径
//   };
// realtime/wall：GetSystemTimeAsFileTime 减 1601→1970 的 100ns 数；系统时间被调整时读数跳变（B 边界）。
// monotonic：QPC 自系统启动起单调、频率运行期固定；绝对起点跨进程不可比（只保证同一进程内单调）。
// 另提供后端内部绝对时间换算辅助（now_100ns/deadline_100ns/remaining_ms/sleep_for_ns），
// 因 Win32 只有相对毫秒超时；非平台契约。
// 64 位整型口径：不写 long long/ULL，统一用 Win32 SDK 的 LONGLONG/ULONGLONG（同 ABI 的显式平台类型），
// 避免 -pedantic 的 long-long 扩展告警（不关告警、不改标准）。
// 本目录是 OS 后端轴：允许原始平台宏、系统头与内建；业务头/select/ 不得模仿。

#ifndef CXX14_DETAIL_PLATFORM_OS_WIN32_CLOCK_HPP
#define CXX14_DETAIL_PLATFORM_OS_WIN32_CLOCK_HPP 1

// 本头只允许在 Windows（非 Cygwin）上编译；其它平台请走 os/posix 或 os/single。
#if !defined(_WIN32) || defined(__CYGWIN__)
# error "cxx14/detail/platform/os/win32/clock.hpp: 仅适用于 Windows（Win32 API）；其它平台请走 os/posix 或 os/single 后端"
#endif

// <windows.h> 宏卫生：只在包含期间定义 WIN32_LEAN_AND_MEAN/NOMINMAX，
// 包含后若原本没有则恢复（不覆盖用户已有定义）。与 os/win32/gthread.hpp 同法。
#ifndef WIN32_LEAN_AND_MEAN
# define WIN32_LEAN_AND_MEAN 1
# define CXX14_WIN32_CLOCK_UNDEF_LEAN_AND_MEAN 1
#endif
#ifndef NOMINMAX
# define NOMINMAX 1
# define CXX14_WIN32_CLOCK_UNDEF_NOMINMAX 1
#endif
#include <windows.h>
#include <cstdlib>
#ifdef CXX14_WIN32_CLOCK_UNDEF_NOMINMAX
# undef NOMINMAX
# undef CXX14_WIN32_CLOCK_UNDEF_NOMINMAX
#endif
#ifdef CXX14_WIN32_CLOCK_UNDEF_LEAN_AND_MEAN
# undef WIN32_LEAN_AND_MEAN
# undef CXX14_WIN32_CLOCK_UNDEF_LEAN_AND_MEAN
#endif

namespace cxx14
{
namespace detail
{
namespace platform
{
namespace win32
{

// 1. 平台契约：clock（INTERFACE.md §3）

/// QPC 频率安全上界（Hz）：余数换算 `(__rem * 1e9) / __freq` 要不溢出 int64，
/// 需 `__freq - 1 <= INT64_MAX / 1e9` → 9223372036。现实频率 10MHz~4GHz 远低于上界，
/// 该常量仅防「未来/虚拟化异常频率」，正常路径永不触发（契约 docs/test-contract/chrono.md #36）。
static const LONGLONG qpc_max_safe_frequency_hz
  = static_cast<LONGLONG>(9223) * 1000000L + 372036L;

struct clock
{
  // QPC 在 Win32 上总是可用且单调（Windows 2000+），故声明 has_monotonic=1。
  enum
  {
    has_monotonic = 1
  };

  /// 绝对 CLOCK_REALTIME（Unix 纪元起的纳秒）。系统时间被调整时会跳变。
  static LONGLONG
  now_realtime_ns ();
  /// 单调时钟（QPC）：自系统启动起的纳秒；只保证同一进程内单调。
  static LONGLONG
  now_monotonic_ns ();
  /// chrono system_clock 口径（与 realtime 相同；Win32 无独立墙钟原语）。
  static LONGLONG
  now_wall_ns ();
};

// 2. 后端内部辅助：绝对时间换算（gthread / wait_address 共用）
//
// pthread timed* 收「绝对 CLOCK_REALTIME 时刻」，Win32 只有相对毫秒超时，故统一换算为
// 「距 deadline 的剩余毫秒」（向上取整、至少 1ms；Win32 超时 0 表示立即返回）。
// 语义「不早于 deadline 放弃、可能晚于 deadline 返回」；系统时间调整时等待长度会偏离
// 请求值（B 边界，与直接使用 CLOCK_REALTIME 的 pthread 实现同口径）。

/// Unix 纪元（1970-01-01）起的 100ns 计数。
static inline ULONGLONG
now_100ns (void)
{
  FILETIME __ft;
  GetSystemTimeAsFileTime (&__ft);
  const ULONGLONG __win_epoch
    = (static_cast<ULONGLONG> (__ft.dwHighDateTime) << 32)
      | static_cast<ULONGLONG> (__ft.dwLowDateTime);
  /* 1601-01-01 → 1970-01-01 的 100ns 数。 */
  return __win_epoch - static_cast<ULONGLONG> (116444736UL) * 1000000000UL;
}

/// 绝对 CLOCK_REALTIME（秒+纳秒）→ Unix 纪元 100ns 计数。
/// 注意：负数秒（1970 前）按无符号回绕处理，与原 gthread 实现逐字一致；
/// 调用方传的一定是"当前时刻 + 相对超时"，不会落入该边界。
static inline ULONGLONG
deadline_100ns (LONGLONG __abs_sec, LONGLONG __abs_nsec)
{
  return static_cast<ULONGLONG> (__abs_sec) * 10000000UL
	 + static_cast<ULONGLONG> (__abs_nsec) / 100UL;
}

/// 剩余毫秒（向上取整；至少 1ms；超过 0xFFFFFFFE 的量返回 0xFFFFFFFE，由
/// 调用方分段睡眠）。返回 0 = deadline 已过/正好到点。
static inline DWORD
remaining_ms (ULONGLONG __now_100ns,
	      ULONGLONG __deadline_100ns)
{
  if (__now_100ns >= __deadline_100ns)
    return 0;
  ULONGLONG __ms
    = (__deadline_100ns - __now_100ns + 9999UL) / 10000UL;
  if (__ms == 0)
    __ms = 1;
  return __ms > 0xFFFFFFFEUL ? 0xFFFFFFFEUL : static_cast<DWORD> (__ms);
}

/// 睡眠（纳秒 → 毫秒向上取整；超过 DWORD 上限分段；Sleep(INFINITE) 是
/// "永久等待"的特殊值，不能直接传）。
static inline void
sleep_for_ns (LONGLONG __nanoseconds)
{
  if (__nanoseconds <= 0)
    return;
  LONGLONG __ms = (__nanoseconds + 999999L) / 1000000L;
  if (__ms <= 0)
    __ms = 1;
  while (__ms > 0x7FFFFFFFL)
    {
      Sleep (0x7FFFFFFFUL);
      __ms -= 0x7FFFFFFFL;
    }
  Sleep (static_cast<DWORD> (__ms));
}

// 3. clock 成员实现
inline LONGLONG
clock::now_realtime_ns ()
{
  // 100ns → ns（×100），约 1.8e18（2026 年），在 int64 范围内。
  return static_cast<LONGLONG> (now_100ns () * 100UL);
}

inline LONGLONG
clock::now_monotonic_ns ()
{
  LARGE_INTEGER __freq;
  LARGE_INTEGER __count;
  QueryPerformanceFrequency (&__freq);
  QueryPerformanceCounter (&__count);
  if (__freq.QuadPart <= 0)
    /* QPC 在 Windows 2000+ 恒可用；若频率异常则 fail-fast（与 POSIX 单调源
     * 失败一致），不静默返回 0 破坏 is_steady 承诺。 */
    std::abort();
  if (__freq.QuadPart > qpc_max_safe_frequency_hz)
  {
    /* 防御分支：>9.22GHz 的异常 QPC 频率下，余数乘法会 int64 溢出（UB）。
     * 退回 long double（MSVC long double==double，53 位尾数；此处相对误差
     * ~2^-53，换算误差 < 1µs）取整——只保证单调、不再保证纳秒级精度。
     * 现实频率不会走到这里，故正常路径零开销。 */
    const long double __ns = static_cast<long double>(__count.QuadPart)
			     * 1000000000.0L
			     / static_cast<long double>(__freq.QuadPart);
    return static_cast<LONGLONG>(__ns);
  }
  // 先拆成整数秒+余数，避免 count*1e9 在 int64 内溢出（__sec*1e9 也安全：
  // __sec = count/freq，按 64 位 uptime 上限 ≈2.9e11 秒 < INT64_MAX/1e9）。
  const LONGLONG __sec = __count.QuadPart / __freq.QuadPart;
  const LONGLONG __rem = __count.QuadPart % __freq.QuadPart;
  return __sec * 1000000000L
	 + (__rem * 1000000000L) / __freq.QuadPart;
}

inline LONGLONG
clock::now_wall_ns ()
{
  return clock::now_realtime_ns ();
}

} // namespace win32
} // namespace platform
} // namespace detail
} // namespace cxx14

#endif // CXX14_DETAIL_PLATFORM_OS_WIN32_CLOCK_HPP
