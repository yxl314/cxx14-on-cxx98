/* ===========================================================================
 * chrono 契约测试：文档化平台钩子（BUG-CHRONO-003 回归面）。
 *
 * 黑盒：只 include 模块聚合头 <cxx14/chrono/chrono.hpp>。
 * 契约（docs/test-contract/chrono.md #40）：在源码内定义
 * `CXX14_DETAIL_POSIX_CLOCK_FORCE_GETTIMEOFDAY` 后，包含 <chrono> 必须**可编译**，
 * 且能力宏归一化：POSIX 上 CXX14_CHRONO_HAS_MONOTONIC_CLOCK==0、
 * CXX14_CHRONO_HAS_STEADY_CLOCK==0（steady_clock 不提供，不拿墙钟冒充单调）。
 * 非 POSIX 平台该钩子无效（backend 不消费），此时按平台实际能力断言。
 * 本 TU 通过"源码内 #define"复现文档化的 -D 用法（CMake 无法单 TU 加 -D）。
 * =========================================================================== */

#define CXX14_DETAIL_POSIX_CLOCK_FORCE_GETTIMEOFDAY 1

#include <cxx14/chrono/chrono.hpp>

#include <gtest/gtest.h>

namespace
{

typedef cxx14::chrono::seconds seconds;

} // namespace

/* ------------------------------------------------------------------------- */
/* 1. 钩子 + <chrono> 组合必须可编译（此前会因 backend_clock 无 now_monotonic_ns 失败） */
/* ------------------------------------------------------------------------- */
TEST(ChronoHooks, ForceGettimeofdayHeaderCompiles)
{
	/* 能实例化 duration/time_point 就证明头文件在钩子模式下整体可用 */
	EXPECT_TRUE((seconds(3).count() == 3));
	EXPECT_TRUE((cxx14::chrono::duration_cast<cxx14::chrono::milliseconds>(
			 seconds(2)).count() == 2000));
	cxx14::chrono::system_clock::time_point now =
	    cxx14::chrono::system_clock::now();
	EXPECT_TRUE((now >= cxx14::chrono::system_clock::time_point::min()));
	EXPECT_TRUE((now <= cxx14::chrono::system_clock::time_point::max()));
}

/* ------------------------------------------------------------------------- */
/* 2. 钩子下能力宏一致性：steady 的提供与后端真实能力一致                    */
/* ------------------------------------------------------------------------- */
TEST(ChronoHooks, CapabilityMacrosConsistent)
{
#if defined(CXX14_PLATFORM_POSIX) && CXX14_PLATFORM_POSIX
	/* POSIX + 强制 gettimeofday：单调时钟能力必须归零 */
	EXPECT_TRUE((CXX14_CHRONO_HAS_MONOTONIC_CLOCK == 0));
	EXPECT_TRUE((CXX14_CHRONO_HAS_STEADY_CLOCK == 0));
#endif
	/* 能力宏与类型提供必须一致：宏为 0 时 steady_clock 不存在（见 neg 用例） */
#if CXX14_CHRONO_HAS_STEADY_CLOCK
	/* 若此处为 1，则 steady_clock 必须真实可用且单调 */
	const bool *p = &cxx14::chrono::steady_clock::is_steady;
	EXPECT_TRUE((*p == true));
#else
	/* 无单调时钟源：steady_clock 类型不存在（C 类不提供） */
	EXPECT_TRUE((CXX14_CHRONO_HAS_STEADY_CLOCK == 0));
#endif
}

/* ------------------------------------------------------------------------- */
/* 3. 钩子模式下 system_clock 仍正常（墙钟能力不受影响）                      */
/* ------------------------------------------------------------------------- */
TEST(ChronoHooks, SystemClockStillWorks)
{
	cxx14::chrono::system_clock::time_point t1 =
	    cxx14::chrono::system_clock::now();
	cxx14::chrono::system_clock::time_point t2 =
	    cxx14::chrono::system_clock::now();
	const cxx14::intmax_t delta =
	    cxx14::chrono::duration_cast<seconds>(t2 - t1).count();
	EXPECT_TRUE((delta >= -1 && delta < 60));
	const std::time_t tt = cxx14::chrono::system_clock::to_time_t(t1);
	cxx14::chrono::system_clock::time_point back =
	    cxx14::chrono::system_clock::from_time_t(tt);
	const cxx14::intmax_t gap =
	    cxx14::chrono::duration_cast<seconds>(back - t1).count();
	EXPECT_TRUE((gap >= -1 && gap <= 1));
}
