/* ===========================================================================
 * 单头自足契约（cxx14 伞头模块 task-63）—— variadic
 *
 * 黑盒：本 TU **只** include 模块聚合头 <cxx14/variadic/variadic.hpp>（不含伞头、
 * 不含其它模块头），证明 README「17 个模块聚合头每个单头自足、任意顺序」契约。
 * 重复 include 同一头验证 include guard；-std=c++98 编译。
 * =========================================================================== */

#include <cxx14/variadic/variadic.hpp>
#include <cxx14/variadic/variadic.hpp>  /* 重复包含：include guard 必须安全 */

#include <gtest/gtest.h>

#include <cstddef>

namespace
{

struct ss_three
{
	int a;
	char b;
	long c;
	ss_three(int a_, char b_, long c_) : a(a_), b(b_), c(c_) {}
};

} // namespace

TEST(UmbrellaSelfSuffVariadic, StandaloneHeaderUsable)
{
	typedef CXX14_TYPELIST_3(int, char, long) args;
	ss_three *p = cxx14::variadic::construct<ss_three, args>::apply(1, 'x', 2L);
	ASSERT_TRUE(p != 0);
	EXPECT_EQ(1, p->a);
	EXPECT_EQ('x', p->b);
	EXPECT_EQ(2L, p->c);
	delete p;
}

TEST(UmbrellaSelfSuffVariadic, TypelistAndMacroUsable)
{
	typedef CXX14_TYPELIST_2(int, char) tl;
	EXPECT_TRUE((cxx14::contains<tl, char>::value == true));
	EXPECT_FALSE((cxx14::contains<tl, long>::value == true));
	EXPECT_EQ(1, (int)(cxx14::index_of<tl, char>::value));
	EXPECT_EQ(2, (int)cxx14::tuple_size<tl>::value);
	EXPECT_EQ(2, (int)CXX14_PP_NARG(1, 2)); /* 文档化公开便利宏（variadic 契约） */
}

/* 反向证据：单头 TU 只依赖该模块公开面；未 include 伞头也能完整使用本模块。 */
