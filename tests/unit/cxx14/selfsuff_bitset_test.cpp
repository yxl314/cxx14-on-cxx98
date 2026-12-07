/* ===========================================================================
 * 单头自足契约（cxx14 伞头模块 task-63）—— bitset
 *
 * 黑盒：本 TU **只** include 模块聚合头 <cxx14/bitset/bitset.hpp>（不含伞头、
 * 不含其它模块头），证明 README「17 个模块聚合头每个单头自足、任意顺序」契约。
 * 重复 include 同一头验证 include guard；-std=c++98 编译。
 * =========================================================================== */

#include <cxx14/bitset/bitset.hpp>
#include <cxx14/bitset/bitset.hpp>  /* 重复包含：include guard 必须安全 */

#include <gtest/gtest.h>

#include <cstddef>

TEST(UmbrellaSelfSuffBitset, StandaloneHeaderUsable)
{
	cxx14::bitset<8> bs(3);
	EXPECT_EQ(2, (int)bs.count());
	EXPECT_TRUE(bs.test(0));
	EXPECT_FALSE(bs.test(2));
	bs.set(2);
	EXPECT_EQ(7, (int)bs.to_ulong());
	bs.flip(0);
	EXPECT_EQ(6, (int)bs.to_ulong());
}

/* 反向证据：单头 TU 只依赖该模块公开面；未 include 伞头也能完整使用本模块。 */
