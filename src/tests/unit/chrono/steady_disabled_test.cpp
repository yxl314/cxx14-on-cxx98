/* ===========================================================================
 * chrono 契约测试：强制关闭 steady_clock（C 类诚实降级）。
 *
 * 黑盒：只 include 模块聚合头 <cxx14/chrono/chrono.hpp>。
 * 契约（docs/test-contract/chrono.md #36、#39）：源码内
 * `#define CXX14_CHRONO_HAS_STEADY_CLOCK 0` 可复现"无单调时钟源平台"，
 * 此时 steady_clock 类型必须不存在；system_clock/duration/time_point 必须完好，
 * 且 CXX14_CHRONO_HAS_STEADY_CLOCK==0（不提供、也不假实现）。
 * =========================================================================== */

#define CXX14_CHRONO_HAS_STEADY_CLOCK 0

#include <cxx14/chrono/chrono.hpp>

#include <gtest/gtest.h>

/* 类型不存在的编译期证明：宏为 0 时 steady_clock 不应被声明。
 * 这里不能直接写 cxx14::chrono::steady_clock（会编译失败使整个 TU 红），
 * 存在性由负向用例 neg_steady_clock_absent.cpp 证明；本 TU 正向验证其余面完好。 */
#if CXX14_CHRONO_HAS_STEADY_CLOCK
# error "test setup broken: CXX14_CHRONO_HAS_STEADY_CLOCK must be 0 here"
#endif

TEST(ChronoSteadyDisabled, SteadyClockNotProvided)
{
	EXPECT_TRUE((CXX14_CHRONO_HAS_STEADY_CLOCK == 0));
	/* 降级不影响其它时钟/类型 */
	EXPECT_TRUE((cxx14::chrono::system_clock::is_steady == false));
	cxx14::chrono::system_clock::time_point now =
	    cxx14::chrono::system_clock::now();
	EXPECT_TRUE((now >= cxx14::chrono::system_clock::time_point::min()));
	EXPECT_TRUE((now <= cxx14::chrono::system_clock::time_point::max()));
	EXPECT_TRUE((cxx14::chrono::seconds(2).count() == 2));
	EXPECT_TRUE((cxx14::chrono::duration_cast<cxx14::chrono::milliseconds>(
			 cxx14::chrono::seconds(1)).count() == 1000));
}

TEST(ChronoSteadyDisabled, HighResolutionClockFallback)
{
	/* steady 关闭时 high_resolution_clock 只能指向 system_clock（实现定义允许），
	 * 但必须仍可用 */
	typedef cxx14::chrono::high_resolution_clock hires;
	hires::time_point t = hires::now();
	EXPECT_TRUE((t >= hires::time_point::min()));
	EXPECT_TRUE((t <= hires::time_point::max()));
	EXPECT_TRUE((hires::is_steady
		     == cxx14::chrono::system_clock::is_steady));
}
