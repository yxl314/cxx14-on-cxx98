// -*- C++ -*-
// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
// cxx14/detail/platform/os/single/wait_address.hpp —— 单线程退化等地址原语
//
// 接口与 os/win32、os/posix 同名同形：expected 是完整 32 位字（含 waiter bit）；
// wait 返回 false 当且仅当超时，值已变 / EAGAIN / EINTR / 伪唤醒返回 true。
//
// 实现口径（busy-wait 退化，语义诚实）：单线程后端没有其它线程能改值或 notify，
// wait 只能观察到「调用前值已变」与「deadline 到」两种结局；has_timeout=false 时
// 自旋到值变化（可编译可运行，等待期间占 CPU；文档化边界，不伪造阻塞语义）。
// notify_one/notify_all 为空操作，接口保留以保证上层模板无条件编译；notify 不
// deref 地址对象（允许对象销毁后 notify）。
//
// 本目录是 OS 后端轴：允许原始平台宏、系统头与内建；业务头/select/ 不得模仿。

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

    // busy-wait：单线程下没有唤醒源，只有「值已变」和「deadline 到」两种结局。
    for (;;)
      {
	if (*__p != __expected)
	  return true;
	if (!__has_timeout)
	  {
	    // 无限等待：无其它线程会改值/notify，只能自旋（文档化边界）。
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
    // 空操作：SINGLE 无跨线程唤醒；不 deref 地址对象。
    (void) __addr;
  }

  static void
  notify_all (const unsigned *__addr)
  {
    (void) __addr;
  }
};

} // namespace single
} // namespace platform
} // namespace detail
} // namespace cxx14

#endif // CXX14_DETAIL_PLATFORM_OS_SINGLE_WAIT_ADDRESS_HPP
