/* ===========================================================================
 * 单头自足契约（cxx14 伞头模块 task-63）—— chrono
 *
 * 黑盒：本 TU **只** include 模块聚合头 <cxx14/chrono/chrono.hpp>（不含伞头、
 * 不含其它模块头），证明 README「17 个模块聚合头每个单头自足、任意顺序」契约。
 * 重复 include 同一头验证 include guard；-std=c++98 编译。
 * =========================================================================== */

#include <cxx14/chrono/chrono.hpp>
#include <cxx14/chrono/chrono.hpp>  /* 重复包含：include guard 必须安全 */

#include <gtest/gtest.h>

#include <cstddef>

TEST(UmbrellaSelfSuffChrono, StandaloneHeaderUsable)
{
	cxx14::chrono::milliseconds ms(1500);
	cxx14::chrono::seconds s =
	    cxx14::chrono::duration_cast<cxx14::chrono::seconds>(ms);
	EXPECT_EQ(1, s.count());
	EXPECT_EQ(1000, (int)cxx14::chrono::milliseconds::period::den);
}

TEST(UmbrellaSelfSuffChrono, RatioUsable)
{
	EXPECT_EQ(1, (int)(cxx14::ratio<1, 1000>::num));
	EXPECT_EQ(1000, (int)(cxx14::ratio<1, 1000>::den));
	EXPECT_EQ(1, (int)(cxx14::ratio<2, 4>::num));
	EXPECT_EQ(2, (int)(cxx14::ratio<2, 4>::den));
}

/* 反向证据：单头 TU 只依赖该模块公开面；未 include 伞头也能完整使用本模块。 */
