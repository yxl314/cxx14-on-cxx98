/* ===========================================================================
 * algorithm 模块测试骨架自检（Phase 0 骨架 → 模块交付的第一步）。
 *
 * 目的：验证 GLOB 自动注册、模块聚合头可独立 include、gtest 可运行、
 * 覆盖率构建可产出 .gcda。业务契约测试见本目录的其它 *_test.cpp。
 * =========================================================================== */

#include <cxx14/algorithm/algorithm.hpp>
#include <cxx14/algorithm/algorithm.hpp>

#include <gtest/gtest.h>

#include <cstddef>

namespace
{

TEST(AlgorithmSmoke, ModuleHeadersAreSelfContained)
{
	int a[4] = {3, 1, 2, 1};
	cxx14::sort(a, a + 4);
	EXPECT_EQ(a[0], 1);
	EXPECT_EQ(a[3], 3);

	int b[4] = {0, 0, 0, 0};
	cxx14::copy(a, a + 4, b);
	EXPECT_EQ(b[2], 2);

	EXPECT_EQ(cxx14::accumulate(a, a + 4, 0), 7);
	cxx14::iota(b, b + 4, 5);
	EXPECT_EQ(b[0], 5);
	EXPECT_EQ(b[3], 8);
}

} // namespace
