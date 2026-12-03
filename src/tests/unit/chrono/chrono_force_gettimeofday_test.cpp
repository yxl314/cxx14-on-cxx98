// src/tests/unit/chrono/chrono_force_gettimeofday_test.cpp
// chrono 模块回归用例（修复 reports/fix_chrono.md 的 BUG-CHRONO-003）：
//
// posix/clock.hpp 的文档化测试钩子 -DCXX14_DETAIL_POSIX_CLOCK_FORCE_GETTIMEOFDAY
// 把 POSIX 时钟强制到「只有 gettimeofday」模式（clock::has_monotonic == 0，
// now_monotonic_ns() 不存在——模拟无 clock_gettime 的平台）。此时 <chrono> 必须：
//   * 可编译（修复前 steady_clock::now() 调用不存在的
//     backend_clock::now_monotonic_ns()，包含 <chrono> 即编译失败）；
//   * 能力宏 CXX14_CHRONO_HAS_STEADY_CLOCK 与后端真实能力一致（POSIX 上为 0，
//     steady_clock 类型不存在 = "无单调时钟平台"的 C 类诚实降级）；
//   * system_clock 仍走 gettimeofday，now()/to_time_t/from_time_t 正常工作。
// 钩子 + 显式 -DCXX14_CHRONO_HAS_STEADY_CLOCK=1 必须走 #error 诚实拒绝
// （负向；见头文件"时钟后端"注释，不在本 TU 覆盖）。
//
// 编译（手动，最小闭环）：
//   g++ -std=c++98 -O2 -pthread -Wall -Wextra -pedantic
//       -DCXX14_DETAIL_POSIX_CLOCK_FORCE_GETTIMEOFDAY -I src/include
//       -I src/third_party/googletest/include
//       src/tests/unit/chrono/chrono_force_gettimeofday_test.cpp
//       <gtest-all.o> <gtest_main.o> -o t && ./t
#define CXX14_DETAIL_POSIX_CLOCK_FORCE_GETTIMEOFDAY 1

#include <gtest/gtest.h>
#include <cxx14/chrono/chrono.hpp>

#include <ctime>

/* N2 预验证补充（win11 MSVC）：CXX14_PLATFORM_POSIX 是**始终定义**的 0/1 能力宏
   （detect.hpp），旧写法 `defined(...)` 恒真 → 非 POSIX 平台（Windows，该钩子
   本就不参与时钟选择、steady_clock 照常提供）也会命中 #error 而编译失败。
   改为按值判定。 */
#if CXX14_PLATFORM_POSIX && CXX14_CHRONO_HAS_STEADY_CLOCK
# error "FORCE_GETTIMEOFDAY 模式下 steady_clock 不应存在（能力宏未归一化）"
#endif

namespace
{

// POSIX 上钩子强制 has_monotonic=0；其它平台该钩子无效（后端不消费），
// 能力宏按平台自身判定。编译期一致性由上面的 #error 保证。
bool
has_steady ()
{
#if CXX14_CHRONO_HAS_STEADY_CLOCK
  return true;
#else
  return false;
#endif
}

} // namespace

TEST(ChronoForceGettimeofday, capability_consistent)
{
#if CXX14_PLATFORM_POSIX
  // POSIX：强制 gettimeofday 模式 → 无单调时钟源 → 不提供 steady_clock
  EXPECT_FALSE(has_steady ());
#else
  // 非 POSIX：钩子不参与软件时钟选择，steady_clock 照常提供
  (void) has_steady ();
#endif

  // system_clock 仍可用（POSIX gettimeofday / 其它平台墙钟）
  typedef cxx14::chrono::system_clock sc;
  EXPECT_TRUE(sc::now ().time_since_epoch ().count () > 0);
  EXPECT_FALSE(sc::is_steady);

  // duration_cast 语义不受影响
  EXPECT_EQ(cxx14::chrono::duration_cast<cxx14::chrono::milliseconds> (
	      cxx14::chrono::seconds (2)).count (),
	    cxx14::int64_t (2000));

  // to_time_t / from_time_t 往返
  EXPECT_EQ(static_cast<long> (sc::to_time_t (sc::from_time_t (1234567890))),
	    1234567890L);
}
