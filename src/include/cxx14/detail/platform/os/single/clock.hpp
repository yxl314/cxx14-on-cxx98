// -*- C++ -*-
// cxx14/detail/platform/os/single/clock.hpp —— 单线程退化时钟原语（P2b）
//
// 平台层 P2b：SINGLE OS 后端的 clock 原语。接口按 /tmp/platform-team/
// INTERFACE.md §3 的共享约定（与 os/win32、os/posix 同名同形）：
//
//   struct clock
//   {
//     enum { has_monotonic = 0 };          // 诚实降级：无单调时钟原语
//     static long long now_realtime_ns();  // time() 秒级
//     static long long now_monotonic_ns(); // has_monotonic=0，仅降级用（= wall）
//     static long long now_wall_ns();      // time() 秒级
//   };
//
// 实现口径（诚实降级，方案 §选择与降级）：
//   * SINGLE 后端不引入任何平台系统头，只用 C 标准 <time.h> 的 time()；
//     精度为秒、且是墙钟（系统时间被调整会跳变）。
//   * has_monotonic = 0：本后端**没有**单调时钟，不拿墙钟冒充。调用方必须先
//     查 has_monotonic 再决定是否使用 now_monotonic_ns（本实现返回与
//     now_wall_ns 相同的值，仅作为能力为 0 时的显式降级口径，语义上不承诺
//     单调）。
//   * 不提供 sleep_for_ns：系统睡眠原语属"真实等待能力"，SINGLE 后端不伪造；
//     上层 this_thread::sleep_for 已有基于 chrono 的忙等降级（见 thread.hpp）。
//
// 本目录是 OS 后端轴：允许原始平台宏、系统头与内建；业务头/select/ 不得模仿。

#ifndef _CXX14_DETAIL_PLATFORM_OS_SINGLE_CLOCK_HPP
#define _CXX14_DETAIL_PLATFORM_OS_SINGLE_CLOCK_HPP 1

#include <time.h>		// ::time（C 标准头；不引入 POSIX/Windows 头）

namespace cxx14
{
namespace detail
{
namespace platform
{
namespace single
{

// C++98 没有 long long 关键字（GCC/Clang 扩展），-pedantic 下会告警。用带
// __extension__ 的 typedef 保持接口类型仍是 long long，又不产生告警；
// MSVC 无 __extension__ 且不报该扩展告警，直接 typedef。
#if defined(_MSC_VER)
typedef long long cxx14_single_ll;
#else
__extension__ typedef long long cxx14_single_ll;
#endif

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

// ---------------------------------------------------------------------------
// 后端内部辅助：绝对 CLOCK_REALTIME（秒+纳秒）→ 纳秒。
// SINGLE 无高精度时钟，仅用于 wait_address 的绝对超时比较（精度=秒）。
// ---------------------------------------------------------------------------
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

#endif // _CXX14_DETAIL_PLATFORM_OS_SINGLE_CLOCK_HPP
