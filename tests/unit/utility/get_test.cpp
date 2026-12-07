/* ===========================================================================
 * utility 契约测试：pair 的 tuple 接口 get<0>/get<1>（[pair.astuple]）。
 *
 * C++14 std::get(pair&) / get(const pair&) / get(pair&&) 的 C++98 等价：
 *   get<I>(pair&)             -> 元素引用（引用元素折叠为自身）
 *   get<I>(const pair&)       -> const 元素引用
 *   get<I>(tag<pair<...>>)     -> tag<元素> 载体（承接 get(pair&&) 形态）
 * 历史逃逸点：tag 版 get 对“平凡元素”（int 等）曾因 move() 返回值副本而硬错
 * （BUG-UTILITY-004），本 TU 对平凡/非平凡元素都断言。
 * =========================================================================== */

#include <cxx14/utility/utility.hpp>

#include <gtest/gtest.h>

namespace
{

/* 非平凡元素（有用户构造函数/析构语义），对照平凡 int 的 tag get 路径。 */
struct Res
{
	int value;
	Res() : value(0) {}
	explicit Res(int v) : value(v) {}
};

} // namespace

/* ------------------------------------------------------------------------- */
/* 1. 可变 get：返回元素引用（取址一致 = 无拷贝）                            */
/* ------------------------------------------------------------------------- */
TEST(UtilityGet, MutableReferences)
{
	cxx14::pair<int, long> p(1, 2L);
	EXPECT_TRUE(&cxx14::get<0>(p) == &p.first);
	EXPECT_TRUE(&cxx14::get<1>(p) == &p.second);
	EXPECT_EQ(1, cxx14::get<0>(p));
	EXPECT_EQ(2L, cxx14::get<1>(p));

	cxx14::get<0>(p) = 10;
	cxx14::get<1>(p) = 20L;
	EXPECT_EQ(10, p.first);
	EXPECT_EQ(20L, p.second);

	/* pair<const K,V>：get 返回 const K&（地址一致 = 无拷贝） */
	cxx14::pair<const int, int> cp(3, 4);
	EXPECT_TRUE(&cxx14::get<0>(cp) == &cp.first);
	EXPECT_EQ(3, cxx14::get<0>(cp));
}

/* ------------------------------------------------------------------------- */
/* 2. const get：const 引用，地址一致                                        */
/* ------------------------------------------------------------------------- */
TEST(UtilityGet, ConstReferences)
{
	cxx14::pair<int, long> p(7, 8L);
	cxx14::pair<int, long> const &cp = p;
	EXPECT_TRUE(&cxx14::get<0>(cp) == &p.first);
	EXPECT_TRUE(&cxx14::get<1>(cp) == &p.second);
	EXPECT_EQ(7, cxx14::get<0>(cp));
	EXPECT_EQ(8L, cxx14::get<1>(cp));
}

/* ------------------------------------------------------------------------- */
/* 3. tag 版 get：平凡元素（BUG-UTILITY-004 回归）                           */
/* ------------------------------------------------------------------------- */
TEST(UtilityGet, TagGetTrivialElement)
{
	cxx14::pair<int, int> p(11, 22);
	cxx14::tag<cxx14::pair<int, int> > tp(p);
	EXPECT_EQ(11, cxx14::get<0>(tp).get());
	EXPECT_EQ(22, cxx14::get<1>(tp).get());

	/* tag get 取回的是元素左值引用：可写穿 */
	cxx14::get<1>(tp).get() = 23;
	EXPECT_EQ(23, p.second);

	/* 同一对象再经 tag 取：仍指向原 pair 元素 */
	cxx14::tag<cxx14::pair<int, int> > tp2(p);
	EXPECT_TRUE(&cxx14::get<1>(tp2).get() == &p.second);
}

/* ------------------------------------------------------------------------- */
/* 4. tag 版 get：非平凡元素（对照路径）                                     */
/* ------------------------------------------------------------------------- */
TEST(UtilityGet, TagGetNonTrivialElement)
{
	cxx14::pair<Res, int> p(Res(3), 4);
	cxx14::tag<cxx14::pair<Res, int> > tp(p);
	EXPECT_EQ(3, cxx14::get<0>(tp).get().value);
	cxx14::get<0>(tp).get().value = 33;
	EXPECT_EQ(33, p.first.value);
	EXPECT_EQ(4, cxx14::get<1>(tp).get());
}

/* ------------------------------------------------------------------------- */
/* 5. 引用折叠：pair<T&,U&> 的 get 返回 T&/U&（BUG-UTILITY-001/004 交叉）      */
/* ------------------------------------------------------------------------- */
TEST(UtilityGet, ReferenceFolding)
{
	int x = 1;
	long y = 2L;
	cxx14::pair<int &, long &> p(x, y);
	EXPECT_TRUE(&cxx14::get<0>(p) == &x);
	EXPECT_TRUE(&cxx14::get<1>(p) == &y);
	cxx14::get<0>(p) = 10;
	cxx14::get<1>(p) = 20L;
	EXPECT_EQ(10, x);
	EXPECT_EQ(20L, y);

	cxx14::pair<int &, long &> const &cp = p;
	EXPECT_TRUE(&cxx14::get<0>(cp) == &x);
	EXPECT_EQ(10, cxx14::get<0>(cp));
	EXPECT_EQ(20L, cxx14::get<1>(cp));

	/* ref 元素 + 第二个元素为值：get 类型分别为 int& 与 int& */
	cxx14::pair<int &, int> rp(x, 5);
	int &r = cxx14::get<0>(rp);
	EXPECT_TRUE(&r == &x);
	EXPECT_EQ(5, cxx14::get<1>(rp));
}
