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
	/* hash 契约：同值跨实例稳定；具体数值不承诺，std::hash 数值差分见
	   cxx14/oracle 的 umbrella oracle 表（hash_long_7/int_42/hash_long_0）。 */
	cxx14::hash<long> h1;
	cxx14::hash<long> h2;
	EXPECT_EQ(h1(7L), h2(7L));
	EXPECT_EQ(h1(0L), static_cast< ::std::size_t>(0));
}

TEST(UmbrellaSelfSuffFunctional, ReferenceWrapperAndHashUsable)
{
	int x = 1;
	cxx14::reference_wrapper<int> r = cxx14::ref(x);
	r.get() = 5;
	EXPECT_EQ(5, x);
	int y = 0;
	cxx14::hash<int *> hp1;
	cxx14::hash<int *> hp2;
	EXPECT_EQ(hp1(&y), hp2(&y)); /* 指针 hash：同址跨实例稳定 */
	EXPECT_EQ(hp1(static_cast<int *>(0)), static_cast< ::std::size_t>(0));
	cxx14::hash<int> hi1;
	cxx14::hash<int> hi2;
	EXPECT_EQ(hi1(42), hi2(42)); /* 整型 hash：跨实例稳定 */
}

/* 反向证据：单头 TU 只依赖该模块公开面；未 include 伞头也能完整使用本模块。 */
