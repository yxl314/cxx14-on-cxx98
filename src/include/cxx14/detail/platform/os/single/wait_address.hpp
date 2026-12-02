// -*- C++ -*-
// cxx14/detail/platform/os/single/wait_address.hpp —— 单线程退化等地址原语（P2b）
//
// 平台层 P2b：SINGLE OS 后端的 wait_address 原语。接口按 /tmp/platform-team/
// INTERFACE.md §2 的共享约定（与 os/win32、os/posix 同名同形）：
//
//   struct wait_address
//   {
//     // expected = 完整 32 位字（含 waiter bit）；返回 false 当且仅当超时。
//     // 其它情况（值已变 / EAGAIN / EINTR / 伪唤醒）返回 true。
//     static bool wait(const unsigned* addr, unsigned expected,
//                      bool has_timeout, long abs_sec, long abs_nsec);
//     static void notify_one(const unsigned* addr);
//     static void notify_all(const unsigned* addr);
//   };
//
// 实现口径（busy-wait 退化，语义诚实）：
//   * 单线程后端没有其它线程能改变地址上的值、也没有其它线程会 notify；
//     因此 wait 实际只能观察到两种结局：调用前值已变（返回 true），或
//     deadline 到（返回 false）。
//   * 仍按共享接口实现：**值≠expected 立即返回 true**；否则自旋 busy-wait
//     到绝对 CLOCK_REALTIME deadline 返回 false。has_timeout=false（无限等待）
//     时自旋到值变化——与既有 atomic_futex busy-wait 退化分支同口径
//     （可编译可运行，等待期间占 CPU；文档化边界，不伪造阻塞语义）。
//   * notify_one/notify_all 为空操作：同线程 notify 无法唤醒自己；跨线程
//     不存在。接口保留以保证上层模板无条件编译。
//   * 不 deref 地址对象（允许对象销毁后 notify）：notify 直接空操作。
//
// 本目录是 OS 后端轴：允许原始平台宏、系统头与内建；业务头/select/ 不得模仿。

#ifndef _CXX14_DETAIL_PLATFORM_OS_SINGLE_WAIT_ADDRESS_HPP
#define _CXX14_DETAIL_PLATFORM_OS_SINGLE_WAIT_ADDRESS_HPP 1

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

#endif // _CXX14_DETAIL_PLATFORM_OS_SINGLE_WAIT_ADDRESS_HPP
