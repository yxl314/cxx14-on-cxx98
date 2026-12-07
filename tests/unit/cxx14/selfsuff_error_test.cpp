/* ===========================================================================
 * 单头自足契约（cxx14 伞头模块 task-63）—— error
 *
 * 黑盒：本 TU **只** include 模块聚合头 <cxx14/error/error.hpp>（不含伞头、
 * 不含其它模块头），证明 README「17 个模块聚合头每个单头自足、任意顺序」契约。
 * 重复 include 同一头验证 include guard；-std=c++98 编译。
 * =========================================================================== */

#include <cxx14/error/error.hpp>
#include <cxx14/error/error.hpp>  /* 重复包含：include guard 必须安全 */

#include <gtest/gtest.h>

#include <cstddef>

TEST(UmbrellaSelfSuffError, StandaloneHeaderUsable)
{
	cxx14::error_code ec;
	EXPECT_FALSE(ec);
	cxx14::error_condition cond;
	EXPECT_FALSE(cond);
	cxx14::exception_ptr ep;
	EXPECT_FALSE(ep);
	cxx14::system_error se(cxx14::error_code(1, cxx14::generic_category()), "probe");
	EXPECT_EQ(1, se.code().value());
	EXPECT_EQ(1, (int)(se.code().category() == cxx14::generic_category()));
}

/* 反向证据：单头 TU 只依赖该模块公开面；未 include 伞头也能完整使用本模块。 */
