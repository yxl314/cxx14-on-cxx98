/* ===========================================================================
 * 单头自足契约（cxx14 伞头模块 task-63）—— utility
 *
 * 黑盒：本 TU **只** include 模块聚合头 <cxx14/utility/utility.hpp>（不含伞头、
 * 不含其它模块头），证明 README「17 个模块聚合头每个单头自足、任意顺序」契约。
 * 重复 include 同一头验证 include guard；-std=c++98 编译。
 * =========================================================================== */

#include <cxx14/utility/utility.hpp>
#include <cxx14/utility/utility.hpp>  /* 重复包含：include guard 必须安全 */

#include <gtest/gtest.h>

#include <cstddef>

TEST(UmbrellaSelfSuffUtility, StandaloneHeaderUsable)
{
	cxx14::pair<int, long> p = cxx14::make_pair(3, 4L);
	EXPECT_EQ(3, p.first);
	EXPECT_EQ(4L, p.second);
	EXPECT_EQ(3, cxx14::get<0>(p));
	EXPECT_EQ(2, (int)(cxx14::tuple_size<cxx14::pair<int, long> >::value));
}

TEST(UmbrellaSelfSuffUtility, IndexSequenceUsable)
{
	typedef cxx14::make_index_sequence<4>::type seq;
	EXPECT_EQ(4, (int)(cxx14::tuple_size<seq>::value));
	EXPECT_EQ(2, (int)(cxx14::seq_at<seq, 2>::value));
	typedef cxx14::make_integer_sequence<int, 3>::type iseq;
	EXPECT_EQ(3, (int)(cxx14::tuple_size<iseq>::value));
	EXPECT_EQ(2, (int)(cxx14::seq_at<iseq, 2>::value));
}

/* 反向证据：单头 TU 只依赖该模块公开面；未 include 伞头也能完整使用本模块。 */
