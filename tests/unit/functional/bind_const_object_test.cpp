/* ===========================================================================
 * bind 成员数据 / 成员函数 + const 对象返回类型回归（F2 / B6）
 *
 * 缺陷：`bind(&C::m, _1)(const C&)` 硬错误——bind 的返回类型写死为 TR1 弱结果
 * 类型 `R&`，而 INVOKE 对 const 对象 + 成员数据指针产生 `const R&`，`return`
 * 绑定 `R&` 失败。修复：bind 的返回类型按 INVOKE 结果静态推导（成员数据按
 * 对象 const 性得 `R&`/`const R&`；成员函数/普通函数对象沿用弱结果类型）。
 *
 * 黑盒：只 include 伞头 <cxx14/cxx14.hpp>。
 * =========================================================================== */

#include <cxx14/cxx14.hpp>

#include <gtest/gtest.h>

namespace
{

struct Widget
{
	int m;

	Widget() : m(0) {}
	explicit Widget(int v) : m(v) {}

	int get() const { return m; }
	int inc() { return ++m; }
	int add(int a, int b) const { return m + a + b; }
	void set(int v) { m = v; }
	int volatile_qualified() volatile { return 42; }
};

struct Base
{
	int base;
	Base() : base(0) {}
};

struct Derived : Base
{
	int extra;
	Derived() : extra(0) {}
};

/* 以 const 引用形参接收（编译期验证返回类型可绑定 const R&）。 */
struct CheckConstRef
{
	int expected;
	explicit CheckConstRef(int e) : expected(e) {}
	void operator()(const int &v) const { EXPECT_EQ(expected, v); }
};

struct Chain
{
	Widget w;
	Widget &get() { return w; }
	const Widget &cget() const { return w; }
};

} // namespace

/* 成员数据 + 非 const 对象：返回 R&（可写，地址恒等）。 */
TEST(BindConstObject, MemberDataNonConstObjectWritable)
{
	Widget w(1);
	cxx14::bind(&Widget::m, cxx14::placeholders::_1)(w) = 5;
	EXPECT_EQ(5, w.m);
	EXPECT_TRUE(&cxx14::bind(&Widget::m, cxx14::placeholders::_1)(w) == &w.m);
}

/* 成员数据 + const 对象：返回 const R&（F2 复现用例）。 */
TEST(BindConstObject, MemberDataConstObjectReadable)
{
	Widget w(7);
	const Widget &cw = w;
	int v = cxx14::bind(&Widget::m, cxx14::placeholders::_1)(cw);
	EXPECT_EQ(7, v);
	CheckConstRef check(7);
	check(cxx14::bind(&Widget::m, cxx14::placeholders::_1)(cw));
	EXPECT_TRUE(&cxx14::bind(&Widget::m, cxx14::placeholders::_1)(cw) == &w.m);
}

/* 成员数据 + 派生类对象（基类成员指针）。 */
TEST(BindConstObject, MemberDataDerivedObject)
{
	Derived d;
	d.base = 9;
	EXPECT_EQ(9, cxx14::bind(&Base::base, cxx14::placeholders::_1)(d));
	cxx14::bind(&Base::base, cxx14::placeholders::_1)(d) = 11;
	EXPECT_EQ(11, d.base);
}

/* 成员数据 + 指针 / 智能指针 / reference_wrapper 对象（INVOKE 解引用档）。 */
TEST(BindConstObject, MemberDataPointerAndWrappers)
{
	Widget w(3);
	Widget *p = &w;
	EXPECT_EQ(3, cxx14::bind(&Widget::m, cxx14::placeholders::_1)(p));
	cxx14::bind(&Widget::m, cxx14::placeholders::_1)(p) = 4;
	EXPECT_EQ(4, w.m);

	cxx14::shared_ptr<Widget> sp(new Widget(6));
	EXPECT_EQ(6, cxx14::bind(&Widget::m, cxx14::placeholders::_1)(sp));
	cxx14::bind(&Widget::m, cxx14::placeholders::_1)(sp) = 2;
	EXPECT_EQ(2, sp->m);

	cxx14::unique_ptr<Widget> up(new Widget(8));
	EXPECT_EQ(8, cxx14::bind(&Widget::m, cxx14::placeholders::_1)(up));

	const Widget &cw = w;
	cxx14::reference_wrapper<const Widget> rw = cxx14::ref(cw);
	EXPECT_EQ(4, cxx14::bind(&Widget::m, cxx14::placeholders::_1)(rw));
}

/* 成员函数（const / 非 const / volatile 限定）返回类型不受对象 const 影响。 */
TEST(BindConstObject, MemberFunctionQualifiers)
{
	Widget w(10);
	const Widget &cw = w;
	EXPECT_EQ(10, cxx14::bind(&Widget::get, cxx14::placeholders::_1)(cw));
	EXPECT_EQ(10, cxx14::bind(&Widget::get, cxx14::placeholders::_1)(w));
	EXPECT_EQ(11, cxx14::bind(&Widget::inc, cxx14::placeholders::_1)(w));
	EXPECT_EQ(11, w.m);

	/* volatile 限定成员函数：由非 volatile 对象调用。 */
	EXPECT_EQ(42, cxx14::bind(&Widget::volatile_qualified, cxx14::placeholders::_1)(w));

	/* 带实参的成员函数 + 占位符混排。 */
	EXPECT_EQ(11 + 1 + 2, cxx14::bind(&Widget::add, cxx14::placeholders::_1, 1, 2)(w));
}

/* 占位符位置变化（_1/_2/_3 与绑定实参混排）。 */
TEST(BindConstObject, PlaceholderPositions)
{
	Widget w(5);
	const Widget &cw = w;
	int a = 1;
	int b = 2;
	EXPECT_EQ(5, cxx14::bind(&Widget::m, cxx14::placeholders::_2)(a, cw));
	EXPECT_EQ(5, cxx14::bind(&Widget::m, cxx14::placeholders::_1)(cw));
	EXPECT_EQ(5 + 1 + 2, cxx14::bind(&Widget::add, cxx14::placeholders::_1, 1, 2)(w));
	EXPECT_EQ(5, cxx14::bind(&Widget::m, cxx14::placeholders::_3)(a, b, cw));
	(void)cw;
}

/* 0 元调用：绑定对象（无占位符）；const 对象返回 const R&，非 const 可写。 */
TEST(BindConstObject, BoundObjectNoCallArgs)
{
	Widget w(12);
	const Widget &cw = w;
	/* 按值绑定：修改的是 binder 内的副本（std 语义）。 */
	EXPECT_EQ(12, cxx14::bind(&Widget::m, cw)());
	EXPECT_EQ(12, cxx14::bind(&Widget::get, cw)());
	/* 按引用绑定：const 对象只读、非 const 对象可写。 */
	EXPECT_EQ(12, cxx14::bind(&Widget::m, cxx14::ref(cw))());
	cxx14::bind(&Widget::m, cxx14::ref(w))() = 13;
	EXPECT_EQ(13, w.m);

	/* 绑定对象 + 显式实参：成员函数按值返回。 */
	EXPECT_EQ(13 + 1 + 2, cxx14::bind(&Widget::add, cxx14::ref(w), 1, 2)());
}

/* 嵌套 bind 作为对象：内层返回引用（非 const / const）。 */
TEST(BindConstObject, NestedBindObject)
{
	Chain chain;
	chain.w.m = 21;
	EXPECT_EQ(21, cxx14::bind(&Widget::m, cxx14::bind(&Chain::get, cxx14::placeholders::_1))(chain));
	cxx14::bind(&Widget::m, cxx14::bind(&Chain::get, cxx14::placeholders::_1))(chain) = 22;
	EXPECT_EQ(22, chain.w.m);

	const Chain &cchain = chain;
	EXPECT_EQ(22, cxx14::bind(&Widget::m, cxx14::bind(&Chain::cget, cxx14::placeholders::_1))(cchain));
}
