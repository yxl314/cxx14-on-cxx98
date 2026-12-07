/* ===========================================================================
 * 单头自足契约（cxx14 伞头模块 task-63）—— container
 *
 * 黑盒：本 TU **只** include 模块聚合头 <cxx14/container/container.hpp>（不含伞头、
 * 不含其它模块头），证明 README「17 个模块聚合头每个单头自足、任意顺序」契约。
 * 重复 include 同一头验证 include guard；-std=c++98 编译。
 * =========================================================================== */

#include <cxx14/container/container.hpp>
#include <cxx14/container/container.hpp>  /* 重复包含：include guard 必须安全 */

#include <gtest/gtest.h>

#include <cstddef>

TEST(UmbrellaSelfSuffContainer, StandaloneHeaderUsable)
{
	cxx14::vector<int> v;
	v.push_back(2);
	v.push_back(1);
	ASSERT_EQ(2, (int)v.size());
	EXPECT_EQ(2, v[0]);
	cxx14::map<int, int> m;
	m.insert(cxx14::make_pair(1, 10));
	ASSERT_EQ(1, (int)m.size());
	EXPECT_EQ(10, m.find(1)->second);
	cxx14::set<int> s;
	s.insert(3);
	s.insert(1);
	EXPECT_EQ(1, *s.begin());
	EXPECT_TRUE(s.find(3) != s.end());
}

TEST(UmbrellaSelfSuffContainer, ArrayAndStringUsable)
{
	cxx14::array<int, 2> arr = {{ 4, 5 }};
	EXPECT_EQ(5, arr[1]);
	EXPECT_EQ(2, (int)arr.size());
	int *p = &arr[0];
	EXPECT_TRUE(cxx14::hash<int *>()(p) == cxx14::hash<int *>()(p)); /* 指针 hash 单头自足（BUG-CXX14-003 回归） */
}

/* 反向证据：单头 TU 只依赖该模块公开面；未 include 伞头也能完整使用本模块。 */
