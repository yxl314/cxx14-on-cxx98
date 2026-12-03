/* ===========================================================================
 * 单头自足契约（cxx14 伞头模块 task-63）—— tuple
 *
 * 黑盒：本 TU **只** include 模块聚合头 <cxx14/tuple/tuple.hpp>（不含伞头、
 * 不含其它模块头），证明 README「17 个模块聚合头每个单头自足、任意顺序」契约。
 * 重复 include 同一头验证 include guard；-std=c++98 编译。
 * =========================================================================== */

#include <cxx14/tuple/tuple.hpp>
#include <cxx14/tuple/tuple.hpp>  /* 重复包含：include guard 必须安全 */

#include <gtest/gtest.h>

#include <cstddef>

TEST(UmbrellaSelfSuffTuple, StandaloneHeaderUsable)
{
	cxx14::tuple<int, char, long> t(1, 'a', 2L);
	EXPECT_EQ(1, cxx14::get<0>(t));
	EXPECT_EQ('a', cxx14::get<1>(t));
	EXPECT_EQ(2L, cxx14::get<2>(t));
	EXPECT_EQ(3, (int)(cxx14::tuple_size<cxx14::tuple<int, char, long> >::value));
	cxx14::get<0>(t) = 9;
	EXPECT_EQ(9, cxx14::get<0>(t));
}

TEST(UmbrellaSelfSuffTuple, MakeTupleTieUsable)
{
	cxx14::tuple<int, char> t = cxx14::make_tuple(4, 'b');
	EXPECT_EQ(4, cxx14::get<0>(t));
	int x = 0;
	char c = 0;
	cxx14::tie(x, c) = t;
	EXPECT_EQ(4, x);
	EXPECT_EQ('b', c);
}

/* 反向证据：单头 TU 只依赖该模块公开面；未 include 伞头也能完整使用本模块。 */
