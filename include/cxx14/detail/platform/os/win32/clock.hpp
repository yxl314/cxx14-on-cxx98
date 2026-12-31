// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#ifndef CXX14_DETAIL_PLATFORM_OS_WIN32_CLOCK_HPP
#define CXX14_DETAIL_PLATFORM_OS_WIN32_CLOCK_HPP 1

#if !defined(_WIN32) || defined(__CYGWIN__)
# error "cxx14/detail/platform/os/win32/clock.hpp: 仅适用于 Windows（Win32 API）；其它平台请走 os/posix 或 os/single 后端"
#endif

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

static const LONGLONG qpc_max_safe_frequency_hz
  = static_cast<LONGLONG>(9223) * 1000000L + 372036L;

struct clock
{
  enum
  {
    has_monotonic = 1
  };

  static LONGLONG
  now_realtime_ns ();
  static LONGLONG
  now_monotonic_ns ();
  static LONGLONG
  now_wall_ns ();
};

static inline ULONGLONG
now_100ns (void)
{
  FILETIME __ft;
  GetSystemTimeAsFileTime (&__ft);
  const ULONGLONG __win_epoch
    = (static_cast<ULONGLONG> (__ft.dwHighDateTime) << 32)
      | static_cast<ULONGLONG> (__ft.dwLowDateTime);
  return __win_epoch - static_cast<ULONGLONG> (116444736UL) * 1000000000UL;
}

static inline ULONGLONG
deadline_100ns (LONGLONG __abs_sec, LONGLONG __abs_nsec)
{
  return static_cast<ULONGLONG> (__abs_sec) * 10000000UL
	 + static_cast<ULONGLONG> (__abs_nsec) / 100UL;
}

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

inline LONGLONG
clock::now_realtime_ns ()
{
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
    std::abort();
  if (__freq.QuadPart > qpc_max_safe_frequency_hz)
  {
    const long double __ns = static_cast<long double>(__count.QuadPart)
			     * 1000000000.0L
			     / static_cast<long double>(__freq.QuadPart);
    return static_cast<LONGLONG>(__ns);
  }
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

}
}
}
}

#endif
