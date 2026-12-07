/* ===========================================================================
 * 单头自足契约（cxx14 伞头模块 task-63）—— algorithm
 *
 * 黑盒：本 TU **只** include 模块聚合头 <cxx14/algorithm/algorithm.hpp>（不含伞头、
 * 不含其它模块头），证明 README「17 个模块聚合头每个单头自足、任意顺序」契约。
 * 重复 include 同一头验证 include guard；-std=c++98 编译。
 * =========================================================================== */

#include <cxx14/algorithm/algorithm.hpp>
#include <cxx14/algorithm/algorithm.hpp>  /* 重复包含：include guard 必须安全 */

#include <gtest/gtest.h>

#include <cstddef>

TEST(UmbrellaSelfSuffAlgorithm, StandaloneHeaderUsable)
{
	int a[5] = { 3, 1, 2, 5, 4 };
	cxx14::sort(a, a + 5);
	for (int i = 0; i < 5; ++i) EXPECT_EQ(i + 1, a[i]);
	EXPECT_EQ(2, cxx14::min(3, 2));
	EXPECT_EQ(3, cxx14::max(3, 2));
	EXPECT_EQ(1, (int)cxx14::count(a, a + 5, 3));
	EXPECT_TRUE(cxx14::equal(a, a + 2, a));
	EXPECT_TRUE(cxx14::binary_search(a, a + 5, 4));
}

/* 反向证据：单头 TU 只依赖该模块公开面；未 include 伞头也能完整使用本模块。 */
