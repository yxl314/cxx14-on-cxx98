#ifndef CXX14_DETAIL_PLATFORM_OS_BACKEND_HPP
#define CXX14_DETAIL_PLATFORM_OS_BACKEND_HPP 1

// cxx14/detail/platform/os/backend.hpp —— 当前 OS 后端的统一 glue
//
// 按 CXX14_GTHREAD_* 做 include 选择（模板不能条件包含头文件）：
//   WIN32 → os/win32/{clock,wait_address}.hpp
//   PTHREAD → os/posix/...；其它（SINGLE）→ os/single/...
// 并暴露平台层约定的两个类型：backend_clock（INTERFACE.md §3）、
// backend_wait_address（INTERFACE.md §2）。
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

/* chrono steady_clock 可用性归一化名：由当前 OS 后端的 clock 能力决定。
 *   Win32  : QPC → 有单调时钟；
 *   POSIX  : clock_gettime(CLOCK_MONOTONIC)（syscall/libc 任一）→ 有；
 *   SINGLE : 诚实降级 → 没有（不拿墙钟冒充）。
 * 业务头 <chrono> 只消费 CXX14_CHRONO_HAS_MONOTONIC_CLOCK。 */
#if defined(CXX14_GTHREAD_WIN32)
# define CXX14_CHRONO_HAS_MONOTONIC_CLOCK 1
#elif defined(CXX14_GTHREAD_PTHREAD)
/* 文档化测试钩子 -DCXX14_DETAIL_POSIX_CLOCK_FORCE_GETTIMEOFDAY：强制
 * posix/clock.hpp 走 gettimeofday 路径（无单调源）。此时 steady_clock 可用性
 * 必须与后端真实能力一致地归零。 */
# if defined(CXX14_DETAIL_POSIX_CLOCK_FORCE_GETTIMEOFDAY)
#  define CXX14_CHRONO_HAS_MONOTONIC_CLOCK 0
# elif CXX14_PLATFORM_HAS_SYSCALL || CXX14_PLATFORM_HAS_CLOCK_GETTIME
#  define CXX14_CHRONO_HAS_MONOTONIC_CLOCK 1
# else
#  define CXX14_CHRONO_HAS_MONOTONIC_CLOCK 0
# endif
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
