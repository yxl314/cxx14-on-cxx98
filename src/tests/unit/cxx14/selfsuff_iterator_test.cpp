/* ===========================================================================
 * 单头自足契约（cxx14 伞头模块 task-63）—— iterator
 *
 * 黑盒：本 TU **只** include 模块聚合头 <cxx14/iterator/iterator.hpp>（不含伞头、
 * 不含其它模块头），证明 README「17 个模块聚合头每个单头自足、任意顺序」契约。
 * 重复 include 同一头验证 include guard；-std=c++98 编译。
 * =========================================================================== */

#include <cxx14/iterator/iterator.hpp>
#include <cxx14/iterator/iterator.hpp>  /* 重复包含：include guard 必须安全 */

#include <gtest/gtest.h>

#include <cstddef>

TEST(UmbrellaSelfSuffIterator, StandaloneHeaderUsable)
{
	int a[3] = { 1, 2, 3 };
	cxx14::reverse_iterator<int *> r(a + 3);
	EXPECT_EQ(3, *r);
	++r;
	EXPECT_EQ(2, *r);
	EXPECT_EQ(3, (int)cxx14::distance(a, a + 3));
	EXPECT_EQ(3, *cxx14::next(a, 2));
	EXPECT_EQ(1, *cxx14::prev(cxx14::next(a, 1)));
}

/* 反向证据：单头 TU 只依赖该模块公开面；未 include 伞头也能完整使用本模块。 */
