/* ===========================================================================
 * 单头自足契约（cxx14 伞头模块 task-63）—— move
 *
 * 黑盒：本 TU **只** include 模块聚合头 <cxx14/move/move.hpp>（不含伞头、
 * 不含其它模块头），证明 README「17 个模块聚合头每个单头自足、任意顺序」契约。
 * 重复 include 同一头验证 include guard；-std=c++98 编译。
 * =========================================================================== */

#include <cxx14/move/move.hpp>
#include <cxx14/move/move.hpp>  /* 重复包含：include guard 必须安全 */

#include <gtest/gtest.h>

#include <cstddef>

namespace
{

struct ss_movable
{
	int value;
	explicit ss_movable(int v) : value(v) {}
	ss_movable(const ss_movable &o) : value(o.value) {}
	ss_movable(const cxx14::tag<ss_movable> &o) : value(o.get().value)
	{
		o.get().value = -1;
	}
	ss_movable &operator=(const ss_movable &o)
	{
		value = o.value;
		return *this;
	}
};

} // namespace

TEST(UmbrellaSelfSuffMove, StandaloneHeaderUsable)
{
	int i = 5;
	EXPECT_EQ(5, cxx14::move(i));
	ss_movable a(7);
	ss_movable b(cxx14::move(a));
	EXPECT_EQ(7, b.value);
	EXPECT_EQ(-1, a.value); /* 源被搬空：move 模块既有契约 */
}

TEST(UmbrellaSelfSuffMove, SwapAndExchangeUsable)
{
	/* 泛型 cxx14::swap 只覆盖类类型（契约：标量/指针用宿主 std::swap，避免二义） */
	ss_movable a(1);
	ss_movable b(2);
	cxx14::swap(a, b);
	EXPECT_EQ(2, a.value);
	EXPECT_EQ(1, b.value);
	int a_tmp = 2;
	int old = cxx14::exchange(a_tmp, 9);
	EXPECT_EQ(2, old);
	EXPECT_EQ(9, a_tmp);
}

/* 反向证据：单头 TU 只依赖该模块公开面；未 include 伞头也能完整使用本模块。 */
