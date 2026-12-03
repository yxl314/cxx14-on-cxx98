#ifndef _CXX14_DETAIL_PLATFORM_OS_BACKEND_HPP
#define _CXX14_DETAIL_PLATFORM_OS_BACKEND_HPP 1

// ===========================================================================
// cxx14/detail/platform/os/backend.hpp —— 当前 OS 后端的统一 glue（P5）
//
// 平台层差异优化方案 P5：把「当前构建选中哪个 OS 后端」的 include 选择收口到
// 一处，并暴露平台层约定的两个后端类型：
//
//   cxx14::detail::platform::backend_clock
//       当前 OS 后端的 clock 类型（INTERFACE.md §3 契约）；
//   cxx14::detail::platform::backend_wait_address
//       当前 OS 后端的 wait_address 类型（INTERFACE.md §2 契约）。
//
// 选择规则（与 detail/concurrency/gthread.hpp 的薄转发层同一归一化宏，避免
// 出现第二套后端选择逻辑）：
//   CXX14_GTHREAD_WIN32   → os/win32/{clock,wait_address}.hpp
//   CXX14_GTHREAD_PTHREAD → os/posix/{clock,wait_address}.hpp
//   其它（SINGLE）        → os/single/{clock,wait_address}.hpp
//
// 约束（方案 §规则）：
//   * 本头只做 include 选择与 typedef，不引入新的抽象层/运行时开销；
//   * include 选择仍走预处理（模板不能条件包含头文件）；
//   * 不定义 C++14 语义：clock 只给纳秒计数，wait_address 只给等待/唤醒原语，
//     future/condition_variable 等语义仍在各自模块上层组合；
//   * 不修改公开类型名/布局（本头只产生 typedef）。
//
// 与 platform_backend<id> 的关系（P1/D9 收口后）：select/backend.hpp 是**唯一
// 选择表**（三个 ID 特化分别 typedef clock / wait_address / concurrency）；本
// 文件只按 CXX14_GTHREAD_* 做 include 选择（模板不能条件包含头文件），然后从
// platform_backend<CXX14_PLATFORM_ID> 取 typedef。CXX14_PLATFORM_ID 与这些
// 宏由 detect.hpp 同一规则导出，不会不一致。上层模块（chrono / atomic_futex /
// concurrency 胶水）统一使用 platform::backend_clock / backend_wait_address。
//
// 等待能力判定用 platform_traits<id>：POSIX/Win32 后端有真实系统等待原语；
// SINGLE 后端是显式选择的忙等退化（不是静默降级，P2b 的契约如此）。上层不得
// 在有真实等待能力时改走忙等分支。
//
// 该头是 detail 内部实现，只允许库头包含（check_layout L5）。
// ===========================================================================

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

/* ---------------------------------------------------------------------------
 * chrono steady_clock 可用性归一化名（P6b）：由当前 OS 后端的 clock 能力决定。
 *   Win32  : QPC → 有单调时钟；
 *   POSIX  : clock_gettime(CLOCK_MONOTONIC)（syscall/libc 任一）→ 有；
 *   SINGLE : 诚实降级 → 没有（不拿墙钟冒充）。
 * 业务头 <chrono> 只消费 CXX14_CHRONO_HAS_MONOTONIC_CLOCK（不再是
 * CXX14_PLATFORM_WINDOWS/POSIX/HAS_SYSCALL/HAS_CLOCK_GETTIME 分支）。
 * ------------------------------------------------------------------------- */
#if defined(CXX14_GTHREAD_WIN32)
# define CXX14_CHRONO_HAS_MONOTONIC_CLOCK 1
#elif defined(CXX14_GTHREAD_PTHREAD)
/* POSIX：posix/clock.hpp 用 CLOCK_MONOTONIC（syscall 或 libc，二者任一即可）。
 * 该头的内部 mode 宏在文件末尾会 #undef，故这里直接按 detect 的归一化能力宏
 * 判断，口径与 P6b 前 chrono 的可用性判定逐字一致。 */
/* 文档化测试钩子 -DCXX14_DETAIL_POSIX_CLOCK_FORCE_GETTIMEOFDAY：强制
 * posix/clock.hpp 走 gettimeofday 路径（无单调源）。此时 steady_clock 的
 * 可用性必须与后端真实能力一致地归零——归一化在平台层完成，业务头
 * <chrono> 只消费 CXX14_CHRONO_HAS_MONOTONIC_CLOCK，不再出现
 * CXX14_PLATFORM_* 能力分支（platform_guard R5）。 */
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

/* 当前 OS 后端的原语集合（只聚合 typedef；用于上层需要成套引用时）。
 * 注意：C++98 没有 namespace alias，故用带 typedef 的 struct 代替。
 *
 * P1/D9 收口：类型选择**只在 select/backend.hpp::platform_backend<id> 一处**
 * （CXX14_PLATFORM_ID 与上面的 CXX14_GTHREAD_* include 选择由同一组检测宏
 * 导出，必然一致）；本文件只做「按当前后端 include + 从选择表取 typedef」的
 * 薄 glue，不再复写一份 per-ID typedef 选择逻辑。 */
struct os_current
{
  typedef ::cxx14::detail::platform::current_platform_backend::clock clock;
  typedef ::cxx14::detail::platform::current_platform_backend::wait_address
      wait_address;
};

/// 当前 OS 后端的时钟原语（P3/P5 统一入口；INTERFACE.md §3）。
typedef os_current::clock backend_clock;

/// 当前 OS 后端的地址等待原语（P5 统一入口；INTERFACE.md §2）。
typedef os_current::wait_address backend_wait_address;

/// 当前平台的静态能力（select/traits.hpp 按 ID 给出；能力事实仍来自 detect）。
typedef platform_traits<CXX14_PLATFORM_ID> backend_platform_traits;

enum
{
	/* 是否有真实的系统级等待原语（POSIX futex/condvar、Win32 WaitOnAddress/
	 * 条件变量）。有真实等待能力时上层**不允许**改走忙等。 */
	backend_has_native_wait
	    = backend_platform_traits::has_pthread | backend_platform_traits::has_win32,

	/* 是否为显式选择的 SINGLE 忙等退化后端（P2b 契约：可编译可运行，占 CPU、
	 * 超时为秒级/墙钟口径；文档化边界，不是静默降级）。 */
	backend_has_busy_wait = backend_has_native_wait ? 0 : 1
};

} // namespace platform
} // namespace detail
} // namespace cxx14

#endif // _CXX14_DETAIL_PLATFORM_OS_BACKEND_HPP
