/* ===========================================================================
 * move 模块契约测试：move(x) 调用点入口表（task-56）
 *
 * 契约来源：<cxx14/move/move.hpp> “move 入口表”（公开文档）：
 *   ① 平凡类型（算术/指针/枚举/成员指针/编译器扩展算术）-> T 副本（move 即
 *      拷贝，源不变）；
 *   ② 非平凡资源左值 -> tag<T>（可被 tag 移动构造/载体消费）；
 *   ③ tag<T> -> tag<T>（幂等）；
 *   ④ rvalue<T> -> tag<T>（转基类标记，转移推迟到消费点）；
 *   ⑤ 数组 T(&)[N]（四 cv 形态）-> 原样返回数组引用（no-op）；
 *   ⑥ const 左值 -> const T&（降级；消费端走拷贝）；
 *   ⑦ volatile 左值 -> volatile T&（no-op；不可被正常消费，负向锁定）；
 *   ⑧ 函数左值 -> 函数引用（no-op）。
 *   裸临时量/字面量没有可用重载（负向锁定）。
 * 判定入口 ①/② 的分界：is_trivial_for_move = 非类/联合、非数组、非函数。
 * =========================================================================== */

#include <cxx14/move/move.hpp>

#include <gtest/gtest.h>

namespace
{

int g_copies = 0;
int g_tag_moves = 0;

struct TagMove
{
	int v;

	explicit TagMove(int x) : v(x) {}
	TagMove(const TagMove &o) : v(o.v) { ++g_copies; }
	TagMove(const cxx14::tag<TagMove> &o) : v(o.get().v)
	{
		++g_tag_moves;
		o.get().v = -1;
	}
	TagMove &operator=(const TagMove &o)
	{
		v = o.v;
		return *this;
	}
	TagMove &operator=(const cxx14::tag<TagMove> &o)
	{
		v = o.get().v;
		o.get().v = -1;
		return *this;
	}
};

struct MemberHolder
{
	int v;
	explicit MemberHolder(int x) : v(x) {}
};

enum Color
{
	color_red = 3,
	color_blue = 9
};

int move_entry_seven() { return 7; }

union UnionValue
{
	int i;
	float f;
};

} // namespace

TEST(MoveEntries, TrivialTypesReturnIndependentCopy)
{
	/* ① 算术：move 即拷贝，源不变。 */
	{
		int x = 7;
		int y = cxx14::move(x);
		EXPECT_EQ(7, x);
		EXPECT_EQ(7, y);
		y = 8;
		EXPECT_EQ(7, x);
	}
	{
		double x = 2.5;
		double y = cxx14::move(x);
		EXPECT_EQ(2.5, x);
		EXPECT_EQ(2.5, y);
	}
	/* ① 枚举。 */
	{
		Color c = color_blue;
		Color d = cxx14::move(c);
		EXPECT_EQ(color_blue, c);
		EXPECT_EQ(color_blue, d);
	}
	/* ① 指针。 */
	{
		int buf[2] = {1, 2};
		int *p = buf;
		int *q = cxx14::move(p);
		EXPECT_EQ(p, q);
		EXPECT_EQ(buf, q);
	}
	/* ① 成员指针。 */
	{
		int MemberHolder::*mp = &MemberHolder::v;
		int MemberHolder::*mq = cxx14::move(mp);
		EXPECT_EQ(mp, mq);
		MemberHolder h(5);
		EXPECT_EQ(5, h.*mq);
	}
	/* ① 函数指针。 */
	{
		int (*fp)() = &move_entry_seven;
		int (*fq)() = cxx14::move(fp);
		EXPECT_EQ(7, fq());
		EXPECT_EQ(fp, fq);
	}
}

TEST(MoveEntries, NonTrivialLvalueReturnsTag)
{
	/* ② 非平凡资源左值 -> tag<T>：只有显式构造 tag 才能拿到。 */
	g_copies = 0;
	g_tag_moves = 0;
	TagMove x(11);
	cxx14::tag<TagMove> t = cxx14::move(x);
	EXPECT_EQ(11, t.get().v);
	EXPECT_EQ(0, g_copies);
	EXPECT_EQ(0, g_tag_moves); /* move 本身不窃取，只打标记 */

	/* 消费点才发生转移。 */
	TagMove y(cxx14::move(x));
	EXPECT_EQ(11, y.v);
	EXPECT_EQ(-1, x.v);
	EXPECT_EQ(1, g_tag_moves);
}

TEST(MoveEntries, UnionLvalueReturnsTag)
{
	UnionValue u;
	u.i = 5;
	cxx14::tag<UnionValue> t = cxx14::move(u);
	EXPECT_EQ(5, t.get().i);

	/* union 是 class type：tag 载体消费走拷贝回退（无 tag 移动构造）。 */
	/* union 无 tag 移动构造：用载体消费（move_traits 默认协议拷贝回退）。 */
	cxx14::rvalue<UnionValue> out(cxx14::move(u));
	EXPECT_EQ(5, out.get().i);
	EXPECT_EQ(5, u.i);
}

TEST(MoveEntries, TagIsIdempotent)
{
	TagMove x(3);
	cxx14::tag<TagMove> t1 = cxx14::move(x);
	cxx14::tag<TagMove> t2 = cxx14::move(t1);
	EXPECT_EQ(3, t2.get().v);

	/* 幂等转调：再次 move 标记不重复搬对象；消费一次生效。 */
	t2.get().v = 4;
	EXPECT_EQ(4, x.v);
	TagMove y(cxx14::move(t1));
	EXPECT_EQ(4, y.v);
	EXPECT_EQ(-1, x.v);
}

TEST(MoveEntries, RvalueCarrierConvertsToTagDeferringTransfer)
{
	TagMove x(17);
	cxx14::rvalue<TagMove> r = cxx14::move(x);
	EXPECT_EQ(17, r.get().v);
	EXPECT_EQ(-1, x.v); /* rvalue(T&) 构造即窃取 */

	/* ④ move(rvalue<T>) -> tag<T>：只转基类标记，转移仍在消费点。 */
	cxx14::tag<TagMove> t = cxx14::move(r);
	EXPECT_EQ(17, t.get().v);

	TagMove out(cxx14::move(r));
	EXPECT_EQ(17, out.v);
	EXPECT_FALSE(r.empty()); /* 载体被借用消费后仍持空壳 */
}

TEST(MoveEntries, ArraysAreNoOpsInAllCvForms)
{
	int a[3] = {1, 2, 3};
	int(&ra)[3] = cxx14::move(a);
	EXPECT_EQ(&a[0], &ra[0]);
	EXPECT_EQ(&a[0], cxx14::move(a)); /* 返回同一数组引用 */

	const int ca[2] = {4, 5};
	const int(&rca)[2] = cxx14::move(ca);
	EXPECT_EQ(&ca[0], &rca[0]);

	volatile int va[2] = {6, 7};
	volatile int(&rva)[2] = cxx14::move(va);
	EXPECT_TRUE((volatile int *)&va[0] == &rva[0]);

	const volatile int cva[2] = {8, 9};
	const volatile int(&rcva)[2] = cxx14::move(cva);
	EXPECT_TRUE((const volatile int *)&cva[0] == &rcva[0]);

	/* 类数组同样按引用返回（不搬整个数组）。 */
	TagMove objs[2] = {TagMove(1), TagMove(2)};
	TagMove(&robjs)[2] = cxx14::move(objs);
	EXPECT_EQ(1, robjs[0].v);
	EXPECT_EQ(2, robjs[1].v);
}

TEST(MoveEntries, ConstLvalueDegradesToConstReference)
{
	TagMove x(21);
	const TagMove &cx = x;
	const TagMove &ref = cxx14::move(cx);
	EXPECT_EQ(&cx, &ref);
	EXPECT_EQ(21, x.v);

	/* const 降级为拷贝：消费端走拷贝构造（源不变）。 */
	g_copies = 0;
	TagMove y(cxx14::move(cx));
	EXPECT_EQ(21, y.v);
	EXPECT_EQ(21, x.v);
	EXPECT_EQ(1, g_copies);

	/* const 平凡类型同样降级为 const 引用。 */
	const int ci = 5;
	const int &cir = cxx14::move(ci);
	EXPECT_EQ(&ci, &cir);
	EXPECT_EQ(5, cir);
}

TEST(MoveEntries, VolatileLvalueDegradesToVolatileReference)
{
	volatile int vi = 5;
	volatile int &vr = cxx14::move(vi);
	EXPECT_TRUE((volatile int *)&vi == &vr);
	EXPECT_EQ(5, vr);

	/* volatile 类对象：move 返回 volatile T&，不可被正常消费（负向锁定）。 */
	TagMove x(6);
	volatile TagMove &vx = x;
	volatile TagMove &vrx = cxx14::move(vx);
	EXPECT_TRUE((volatile TagMove *)&x == &vrx);
}

TEST(MoveEntries, FunctionLvalueIsNoOp)
{
	/* ⑧ 函数左值：返回函数引用（no-op）。 */
	int(&fr)() = cxx14::move(move_entry_seven);
	EXPECT_EQ(7, fr());

	/* 函数指针是平凡类型（①）：返回独立指针副本。 */
	int (*fp)() = cxx14::move(move_entry_seven);
	EXPECT_EQ(7, fp());
}
