/* move 模块最小骨架用例：验证 GLOB 自动注册与构建链路。 */
#include <cxx14/move/move.hpp>

#include <gtest/gtest.h>

struct SmokeType
{
	int v;
};

TEST(MoveSmoke, ModuleHeaderSelfContained)
{
	SmokeType s;
	s.v = 7;
	cxx14::tag<SmokeType> t = cxx14::move(s);
	EXPECT_EQ(7, t.get().v);

	int x = 3;
	EXPECT_EQ(3, cxx14::move(x));
}
