/* ===========================================================================
 * 单头自足契约（cxx14 伞头模块 task-63）—— functional
 *
 * 黑盒：本 TU **只** include 模块聚合头 <cxx14/functional/functional.hpp>（不含伞头、
 * 不含其它模块头），证明 README「17 个模块聚合头每个单头自足、任意顺序」契约。
 * 重复 include 同一头验证 include guard；-std=c++98 编译。
 * =========================================================================== */

#include <cxx14/functional/functional.hpp>
#include <cxx14/functional/functional.hpp>  /* 重复包含：include guard 必须安全 */

#include <gtest/gtest.h>

#include <cstddef>

TEST(UmbrellaSelfSuffFunctional, StandaloneHeaderUsable)
{
	EXPECT_TRUE(cxx14::less<int>()(1, 2));
	EXPECT_FALSE(cxx14::less<int>()(2, 1));
	EXPECT_EQ(5, cxx14::plus<int>()(2, 3));
	EXPECT_EQ(1, cxx14::minus<int>()(3, 2));
	EXPECT_EQ(cxx14::hash<long>()(7L), cxx14::hash<long>()(7L));
}

TEST(UmbrellaSelfSuffFunctional, ReferenceWrapperAndHashUsable)
{
	int x = 1;
	cxx14::reference_wrapper<int> r = cxx14::ref(x);
	r.get() = 5;
	EXPECT_EQ(5, x);
	int y = 0;
	EXPECT_TRUE(cxx14::hash<int *>()(&y) == cxx14::hash<int *>()(&y));
	EXPECT_TRUE(cxx14::hash<int>()(42) == cxx14::hash<int>()(42));
}

/* 反向证据：单头 TU 只依赖该模块公开面；未 include 伞头也能完整使用本模块。 */
