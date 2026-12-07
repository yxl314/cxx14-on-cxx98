/* ===========================================================================
 * chrono 契约测试：单调时钟源故障注入（BUG-CHRONO-005 回归面）。
 *
 * 黑盒：只 include 模块聚合头 <cxx14/chrono/chrono.hpp>。
 *
 * 背景：POSIX 后端的 now_monotonic_ns() 在 CLOCK_MONOTONIC 取时失败时原先静默
 * return 0 —— steady_clock 会从当前时刻倒退到 epoch，违反 is_steady==true 的
 * 承诺（狩猎 F-2）。修复后 fail-fast（abort），把「单调时钟不可用」暴露成显式
 * 进程终止；墙钟回退只走编译期钩子
 * CXX14_DETAIL_POSIX_CLOCK_FORCE_GETTIMEOFDAY（不拿墙钟冒充单调时钟）。
 *
 * 故障注入钩子：CXX14_DETAIL_POSIX_CLOCK_TEST_MONOTONIC_FAIL（平台后端内部，
 * 仅测试；生产构建不要定义）让 posix_clock_monotonic() 恒失败，同时保持
 * has_monotonic==1，从而 steady_clock 存在、now() 走到 abort 分支。
 *
 * 契约：docs/test-contract/chrono.md #36（steady_clock 的 B/C 口径 + fail-fast）。
 * 非 POSIX 平台该钩子不被消费（backend 不读），本 TU 此时只做能力一致性断言。
 * =========================================================================== */

#define CXX14_DETAIL_POSIX_CLOCK_TEST_MONOTONIC_FAIL 1

#include <cxx14/chrono/chrono.hpp>

#include <gtest/gtest.h>

#if defined(CXX14_PLATFORM_POSIX) && CXX14_PLATFORM_POSIX && !defined(_WIN32)

/* ------------------------------------------------------------------------- */
/* 1. 钩子下 steady_clock 仍然提供（has_monotonic 未归零，只注入取时失败）     */
/* ------------------------------------------------------------------------- */
TEST(ChronoClockFail, HookKeepsSteadyClockAvailable)
{
	EXPECT_TRUE((CXX14_CHRONO_HAS_MONOTONIC_CLOCK == 1));
	EXPECT_TRUE((CXX14_CHRONO_HAS_STEADY_CLOCK == 1));
	const bool *p = &cxx14::chrono::steady_clock::is_steady;
	EXPECT_TRUE((*p == true));
}

/* ------------------------------------------------------------------------- */
/* 2. 单调取时失败必须 fail-fast（abort），而不是静默返回 0 / 倒退           */
/* ------------------------------------------------------------------------- */
TEST(ChronoClockFail, MonotonicFailureAborts)
{
	/* EXPECT_DEATH 在子进程执行语句；abort() 触发 SIGABRT 视为「死亡」成功。
	 * 第二个参数为 stderr 正则（空 = 不要求输出）。 */
	EXPECT_DEATH((void)cxx14::chrono::steady_clock::now(), "");
}

/* ------------------------------------------------------------------------- */
/* 3. 故障注入不波及 system_clock / 高精度别名（墙钟口径独立）               */
/* ------------------------------------------------------------------------- */
TEST(ChronoClockFail, SystemClockUnaffected)
{
	cxx14::chrono::system_clock::time_point t1 =
	    cxx14::chrono::system_clock::now();
	cxx14::chrono::system_clock::time_point t2 =
	    cxx14::chrono::system_clock::now();
	const cxx14::intmax_t delta = cxx14::chrono::duration_cast<
	    cxx14::chrono::nanoseconds>(t2 - t1).count();
	const cxx14::intmax_t limit =
	    cxx14::intmax_t(60) * cxx14::intmax_t(1000000000);
	EXPECT_TRUE((delta >= 0 && delta < limit));
}

#else /* 非 POSIX：钩子不适用，只验证头文件在「定义未消费钩子」下可编译。 */

TEST(ChronoClockFail, HookNotApplicableOnThisPlatform)
{
	/* 非 POSIX 后端不消费该钩子；此处能编译/实例化即证明钩子定义不破坏头文件。 */
	EXPECT_TRUE((cxx14::chrono::system_clock::now()
		     <= cxx14::chrono::system_clock::time_point::max()));
}

#endif
