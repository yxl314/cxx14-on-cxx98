// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#ifndef CXX14_DETAIL_PLATFORM_OS_SINGLE_WAIT_ADDRESS_HPP
#define CXX14_DETAIL_PLATFORM_OS_SINGLE_WAIT_ADDRESS_HPP 1

#include <cxx14/detail/platform/os/single/clock.hpp>

namespace cxx14
{
namespace detail
{
namespace platform
{
namespace single
{

struct wait_address
{
  static bool
  wait (const unsigned *__addr, unsigned __expected, bool __has_timeout,
	long __abs_sec, long __abs_nsec)
  {
    const volatile unsigned *__p
      = reinterpret_cast<const volatile unsigned *> (__addr);

    for (;;)
      {
	if (*__p != __expected)
	  return true;
	if (!__has_timeout)
	  {
	    continue;
	  }
	if (clock::now_realtime_ns ()
	    >= deadline_ns (static_cast<cxx14_single_ll> (__abs_sec),
			    static_cast<cxx14_single_ll> (__abs_nsec)))
	  return false;
      }
  }

  static void
  notify_one (const unsigned *__addr)
  {
    (void) __addr;
  }

  static void
  notify_all (const unsigned *__addr)
  {
    (void) __addr;
  }
};

}
}
}
}

#endif
