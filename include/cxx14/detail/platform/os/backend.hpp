// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
#ifndef CXX14_DETAIL_PLATFORM_OS_BACKEND_HPP
#define CXX14_DETAIL_PLATFORM_OS_BACKEND_HPP 1

// cxx14/detail/platform/os/backend.hpp —— 当前 OS 后端的统一 glue
//
// 按 CXX14_GTHREAD_* 做 include 选择（模板不能条件包含头文件）：
//   WIN32 → os/win32/{clock,wait_address}.hpp
//   PTHREAD → os/posix/...；其它（SINGLE）→ os/single/...
// 并暴露平台层约定的两个类型：backend_clock（INTERFACE.md §3）、
// backend_wait_address（INTERFACE.md §2）。同时把时钟源维度收敛为单值选择
// CXX14_CLOCK_SOURCE_ID（唯一 owner=本头）并派生 CXX14_CHRONO_HAS_MONOTONIC_CLOCK。
// 类型选择只在 select/backend.hpp::platform_backend<id> 一处，本文件只做薄 glue：
// 不引入新抽象层/运行时开销，只产生 typedef，不改公开类型名/布局。CXX14_PLATFORM_ID
// 与 CXX14_GTHREAD_* 由 detect.hpp 同一规则导出，不会不一致。
// 等待能力判定用 platform_traits<id>：POSIX/Win32 后端有真实系统等待原语；
// SINGLE 是显式选择的忙等退化（不是静默降级），上层不得在有真实等待能力时
// 改走忙等分支。
// 该头是 detail 内部实现，只允许库头包含（check_layout L5）。

#include <cxx14/detail/platform/platform.hpp>

#if defined(CXX14_GTHREAD_WIN32)
# include <cxx14/detail/platform/os/win32/clock.hpp>
# include <cxx14/detail/platform/os/win32/wait_address.hpp>
#elif defined(CXX14_GTHREAD_PTHREAD)
# include <cxx14/detail/platform/os/posix/clock.hpp>
# include <cxx14/detail/platform/os/posix/wait_address.hpp>
#else
# include <cxx14/detail/platform/os/single/clock.hpp>
# include <cxx14/detail/platform/os/single/wait_address.hpp>
#endif

/* 时钟源维度：单值选择 CXX14_CLOCK_SOURCE_ID（唯一 owner = 本头），
 * 由当前 OS 后端 clock 的探测结果映射；CXX14_CHRONO_HAS_MONOTONIC_CLOCK 只由
 * 该 ID 派生一次（不再按 GTHREAD/HAS_SYSCALL/HAS_CLOCK_GETTIME 各推一遍）。
 *   Win32  : QPC → win32_qpc；
 *   POSIX  : posix/clock.hpp 的 CXX14_DETAIL_POSIX_CLOCK_SOURCE_ID（syscall 优先，
 *            其次 libc，最后 gettimeofday；测试钩子 FORCE_GETTIMEOFDAY 生效）；
 *   SINGLE : none（诚实降级，不拿墙钟冒充单调时钟）。
 * 业务头 <chrono> 只消费 CXX14_CHRONO_HAS_MONOTONIC_CLOCK。 */
#define CXX14_CLOCK_SOURCE_GETTIMEOFDAY         0
#define CXX14_CLOCK_SOURCE_SYSCALL_CLOCK_GETTIME 1
#define CXX14_CLOCK_SOURCE_LIBC_CLOCK_GETTIME   2
#define CXX14_CLOCK_SOURCE_WIN32_QPC            3
#define CXX14_CLOCK_SOURCE_NONE                 4

#if defined(CXX14_GTHREAD_WIN32)
# define CXX14_CLOCK_SOURCE_ID CXX14_CLOCK_SOURCE_WIN32_QPC
#elif defined(CXX14_GTHREAD_PTHREAD)
# if CXX14_DETAIL_POSIX_CLOCK_SOURCE_ID == CXX14_DETAIL_POSIX_CLOCK_SYSCALL
#  define CXX14_CLOCK_SOURCE_ID CXX14_CLOCK_SOURCE_SYSCALL_CLOCK_GETTIME
# elif CXX14_DETAIL_POSIX_CLOCK_SOURCE_ID == CXX14_DETAIL_POSIX_CLOCK_LIBC
#  define CXX14_CLOCK_SOURCE_ID CXX14_CLOCK_SOURCE_LIBC_CLOCK_GETTIME
# else
#  define CXX14_CLOCK_SOURCE_ID CXX14_CLOCK_SOURCE_GETTIMEOFDAY
# endif
#else
# define CXX14_CLOCK_SOURCE_ID CXX14_CLOCK_SOURCE_NONE
#endif

/* 有单调时钟源 ⇔ 选中的 clock source 提供单调计数（syscall/libc clock_gettime
 * 或 Win32 QPC）；gettimeofday/none 一律 0。steady_clock 由 chrono 头在该能力
 * 上再派生一次（文档化公开能力宏 CXX14_CHRONO_HAS_STEADY_CLOCK）。 */
#if CXX14_CLOCK_SOURCE_ID == CXX14_CLOCK_SOURCE_SYSCALL_CLOCK_GETTIME \
    || CXX14_CLOCK_SOURCE_ID == CXX14_CLOCK_SOURCE_LIBC_CLOCK_GETTIME \
    || CXX14_CLOCK_SOURCE_ID == CXX14_CLOCK_SOURCE_WIN32_QPC
# define CXX14_CHRONO_HAS_MONOTONIC_CLOCK 1
#else
# define CXX14_CHRONO_HAS_MONOTONIC_CLOCK 0
#endif

namespace cxx14
{
namespace detail
{
namespace platform
{

/* 当前 OS 后端的原语集合（只聚合 typedef）。C++98 没有 namespace alias，故用
 * 带 typedef 的 struct 代替；类型选择只在 select/backend.hpp 的
 * platform_backend<id> 一处，本文件只从选择表取 typedef。 */
struct os_current
{
  typedef ::cxx14::detail::platform::current_platform_backend::clock clock;
  typedef ::cxx14::detail::platform::current_platform_backend::wait_address
      wait_address;
};

/// 当前 OS 后端的时钟原语（统一入口；INTERFACE.md §3）。
typedef os_current::clock backend_clock;

/// 当前 OS 后端的地址等待原语（统一入口；INTERFACE.md §2）。
typedef os_current::wait_address backend_wait_address;

/// 当前平台的静态能力（select/traits.hpp 按 ID 给出；能力事实仍来自 detect）。
typedef platform_traits<CXX14_PLATFORM_ID> backend_platform_traits;

enum
{
	/* 是否有真实的系统级等待原语（POSIX futex/condvar、Win32 WaitOnAddress/
	 * 条件变量）。有真实等待能力时上层**不允许**改走忙等。 */
	backend_has_native_wait
	    = backend_platform_traits::has_pthread | backend_platform_traits::has_win32,

	/* 是否为显式选择的 SINGLE 忙等退化后端（可编译可运行，占 CPU、超时为秒级/
	 * 墙钟口径；文档化边界，不是静默降级）。 */
	backend_has_busy_wait = backend_has_native_wait ? 0 : 1
};

} // namespace platform
} // namespace detail
} // namespace cxx14

#endif // CXX14_DETAIL_PLATFORM_OS_BACKEND_HPP
