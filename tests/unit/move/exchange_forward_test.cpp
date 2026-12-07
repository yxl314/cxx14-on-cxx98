/* ===========================================================================
 * move 模块契约测试：exchange 两入口 + fwd/forward 单跳保类别转发（task-56）
 *
 * 契约来源：<cxx14/move/move.hpp> 构件 6)/7)（公开文档）：
 *   exchange(T&, const T&)：旧值以移动（nothrow_move 为假时拷贝）取出返回，
 *     再拷贝赋值新值；要求 T 可拷贝；自交换保护（new_value 即 obj 自身时不再
 *     自赋值）。
 *   exchange(T&, const tag<T>&)：旧值就地搬进 rvalue<T> 载体（零拷贝，支持
 *     move-only），新值经移动赋值进 obj；自交换（new_value 即 obj）时只搬旧值。
 *   fwd/forward：tag -> tag（幂等）、rvalue -> tag（延迟转移）、其它左值 ->
 *     const P&（不标记不窃取）；只用于单跳构造转发。
 * =========================================================================== */

#include <cxx14/move/move.hpp>

#include <gtest/gtest.h>

namespace
{

int g_copies = 0;
int g_tag_moves = 0;
int g_copies_assign = 0;
int g_tag_assigns = 0;

void reset_counters()
{
	g_copies = 0;
	g_tag_moves = 0;
	g_copies_assign = 0;
	g_tag_assigns = 0;
}

/* tag 可移动 + 可拷贝类型（两个 exchange 入口都可用）。 */
struct Movable
{
	int v;

	explicit Movable(int x) : v(x) {}
	Movable(const Movable &o) : v(o.v) { ++g_copies; }
	Movable(const cxx14::tag<Movable> &o) : v(o.get().v)
	{
		++g_tag_moves;
		o.get().v = -1;
	}
	Movable &operator=(const Movable &o)
	{
		++g_copies_assign;
		v = o.v;
		return *this;
	}
	Movable &operator=(const cxx14::tag<Movable> &o)
	{
		++g_tag_assigns;
		v = o.get().v;
		o.get().v = -1;
		return *this;
	}
};

/* move-only 类型（拷贝私有，只有 tag 入口）：只能用 exchange tag 入口。 */
struct MoveOnly
{
	int v;

	explicit MoveOnly(int x) : v(x) {}
	MoveOnly(const cxx14::tag<MoveOnly> &o) : v(o.get().v)
	{
		++g_tag_moves;
		o.get().v = -1;
	}
	MoveOnly &operator=(const cxx14::tag<MoveOnly> &o)
	{
		++g_tag_assigns;
		v = o.get().v;
		o.get().v = -1;
		return *this;
	}

private:
	MoveOnly(const MoveOnly &);
	MoveOnly &operator=(const MoveOnly &);
};

/* fwd 单跳工厂：接收 tag 并构造目标（等价于“工厂 -> 参数 -> 单次构造”）。 */
Movable make_movable(const cxx14::tag<Movable> &t)
{
	return Movable(t);
}

} // namespace

TEST(MoveExchange, CopyEntryReturnsOldValueAndAssignsNew)
{
	reset_counters();
	int x = 1;
	int old = cxx14::exchange(x, 2);
	EXPECT_EQ(1, old);
	EXPECT_EQ(2, x);

	reset_counters();
	Movable a(3);
	Movable b(4);
	Movable oldm = cxx14::exchange(a, b);
	EXPECT_EQ(3, oldm.v);
	EXPECT_EQ(4, a.v);
	EXPECT_EQ(4, b.v);
	/* 旧值以移动取出（nothrow_move=1 -> tag 分支）：1 次 tag 移动；
	   新值走拷贝赋值。 */
	EXPECT_EQ(1, g_tag_moves);
	EXPECT_EQ(1, g_copies_assign);
}

TEST(MoveExchange, CopyEntrySelfExchangeSkipsSelfAssign)
{
	reset_counters();
	Movable a(5);
	Movable old = cxx14::exchange(a, a);
	EXPECT_EQ(5, old.v);
	EXPECT_EQ(-1, a.v); /* 旧值已搬走；自交换保护跳过自赋值 */
	EXPECT_EQ(1, g_tag_moves);
	EXPECT_EQ(0, g_copies_assign);
}

TEST(MoveExchange, TagEntryMovesOldIntoCarrier)
{
	reset_counters();
	{
		MoveOnly a(6);
		MoveOnly src(7);
		cxx14::rvalue<MoveOnly> old = cxx14::exchange(a, cxx14::move(src));
		EXPECT_FALSE(old.empty());
		EXPECT_EQ(6, old.get().v); /* 旧值在载体里 */
		EXPECT_EQ(7, a.v);         /* 新值经移动赋值进 obj */
		EXPECT_EQ(-1, src.v);      /* 新值源被搬空 */
		/* 载体返回值的“复制即转移”可能再触发一次 tag 移动（编译器未做拷贝省略时，
		 * 如 MSVC /Od）；该额外转移是实现特性而非契约 → 只断言旧值确实以 tag
		 * 移动取出（>=1），语义断言见上。 */
		EXPECT_GE(g_tag_moves, 1);
		EXPECT_EQ(1, g_tag_assigns);
	}
}

TEST(MoveExchange, TagEntrySelfExchangeOnlyExtractsOld)
{
	reset_counters();
	{
		MoveOnly a(8);
		cxx14::rvalue<MoveOnly> old = cxx14::exchange(a, cxx14::move(a));
		EXPECT_EQ(8, old.get().v); /* 旧值被搬进载体 */
		EXPECT_EQ(-1, a.v);        /* 载体构造已搬空 obj */
		/* 同 TagEntryMovesOldIntoCarrier：返回值转移可额外记 1 次 tag 移动。 */
		EXPECT_GE(g_tag_moves, 1);
		EXPECT_EQ(0, g_tag_assigns); /* 自交换保护：不再赋值 */
	}
}

TEST(MoveExchange, CopyEntryWithMoveOnlyValueUsesCarrier)
{
	/* tag 入口对新值也接受左值 tag（cxx14::move 的 tag）：载体形式交付旧值。 */
	reset_counters();
	{
		Movable a(9);
		Movable src(10);
		cxx14::rvalue<Movable> old = cxx14::exchange(a, cxx14::move(src));
		EXPECT_EQ(9, old.get().v);
		EXPECT_EQ(10, a.v);
		EXPECT_EQ(-1, src.v);
	}
}

TEST(MoveForward, TagAndRvalueFormsReturnTag)
{
	reset_counters();
	Movable x(11);

	/* fwd(tag) -> tag：幂等，不窃取。 */
	cxx14::tag<Movable> t = cxx14::move(x);
	cxx14::tag<Movable> ft = cxx14::fwd(t);
	EXPECT_EQ(11, ft.get().v);
	EXPECT_EQ(0, g_tag_moves);

	/* forward(tag) 与 fwd 等价（同一对象地址）。 */
	cxx14::tag<Movable> wt = cxx14::forward(t);
	EXPECT_EQ(&t.get(), &wt.get());
	EXPECT_EQ(0, g_tag_moves);

	/* fwd(rvalue) -> tag：指向载体内部存储，转移延到消费点。 */
	cxx14::rvalue<Movable> r = cxx14::move(x);
	reset_counters(); /* 归零 rvalue 构造期的窃取计数 */
	cxx14::tag<Movable> rt = cxx14::fwd(r);
	EXPECT_EQ(11, rt.get().v);

	/* forward(rvalue) 等价。 */
	cxx14::tag<Movable> wrt = cxx14::forward(r);
	EXPECT_EQ(&rt.get(), &wrt.get());

	Movable out(cxx14::forward(r));
	EXPECT_EQ(11, out.v);
}

TEST(MoveForward, PlainLvalueForwardsAsConstReference)
{
	Movable x(12);
	const Movable &ref = cxx14::fwd(x);
	EXPECT_EQ(&x, &ref);

	const Movable &ref2 = cxx14::forward(x);
	EXPECT_EQ(&x, &ref2);
	EXPECT_EQ(12, x.v); /* 不标记、不窃取 */

	/* 普通左值转发后消费：走拷贝。 */
	reset_counters();
	Movable y(cxx14::fwd(x));
	EXPECT_EQ(12, y.v);
	EXPECT_EQ(1, g_copies);
}

TEST(MoveForward, SingleHopFactoryFromMove)
{
	Movable x(13);
	Movable y = make_movable(cxx14::fwd(cxx14::move(x)));
	EXPECT_EQ(13, y.v);
	EXPECT_EQ(-1, x.v);

	Movable x2(14);
	Movable y2 = make_movable(cxx14::forward(cxx14::move(x2)));
	EXPECT_EQ(14, y2.v);
	EXPECT_EQ(-1, x2.v);
}

TEST(MoveForward, TemporaryCarrierConsumedInSameExpression)
{
	Movable x(15);
	/* 载体临时量经 move/fwd 转 tag，并在同一完整表达式内消费。 */
	Movable y(cxx14::move(cxx14::rvalue<Movable>(x)));
	EXPECT_EQ(15, y.v);
	EXPECT_EQ(-1, x.v);

	Movable x2(16);
	Movable y2(cxx14::fwd(cxx14::rvalue<Movable>(x2)));
	EXPECT_EQ(16, y2.v);
	EXPECT_EQ(-1, x2.v);
}

// ===========================================================================
// FIND-MOVE-002 回归：exchange tag 入口的新值赋值分派
//   (a) 有 tag 赋值（move-only）→ `obj = move(new_value)`，源 moved-from；
//   (b) 无 tag 赋值、可拷贝赋值 → 拷贝赋值回退（目标值语义一致；B 边界：
//       源保持原值而非 moved-from）；
//   (c) 自交换（new_value 即 obj）→ 只搬旧值、不做自赋值。
// ===========================================================================
namespace
{

struct ExTagCtorCopyAssign
{
	int v;
	explicit ExTagCtorCopyAssign(int __x) : v(__x) {}
	ExTagCtorCopyAssign(const ExTagCtorCopyAssign &__o) : v(__o.v) {}
	ExTagCtorCopyAssign &operator=(const ExTagCtorCopyAssign &__o)
	{
		v = __o.v;
		return *this;
	}
	explicit ExTagCtorCopyAssign(const cxx14::tag<ExTagCtorCopyAssign> &__o)
		: v(__o.get().v)
	{
		__o.get().v = -1;
	}
};

struct ExTagCtorTagAssign
{
	int v;
	explicit ExTagCtorTagAssign(int __x) : v(__x) {}
	ExTagCtorTagAssign(const cxx14::tag<ExTagCtorTagAssign> &__o)
		: v(__o.get().v)
	{
		__o.get().v = -1;
	}
	ExTagCtorTagAssign &operator=(const cxx14::tag<ExTagCtorTagAssign> &__o)
	{
		v = __o.get().v;
		__o.get().v = -1;
		return *this;
	}
private:
	ExTagCtorTagAssign(const ExTagCtorTagAssign &);
	ExTagCtorTagAssign &operator=(const ExTagCtorTagAssign &);
};

} // namespace

TEST(MoveExchange, TagEntryTagAssignMovesSource)
{
	ExTagCtorTagAssign a(10);
	ExTagCtorTagAssign b(20);
	cxx14::rvalue<ExTagCtorTagAssign> old = cxx14::exchange(a, cxx14::move(b));
	EXPECT_EQ(10, old.get().v);
	EXPECT_EQ(20, a.v);
	EXPECT_EQ(-1, b.v); /* 源 moved-from */
}

TEST(MoveExchange, TagEntryCopyAssignFallbackKeepsSource)
{
	ExTagCtorCopyAssign a(11);
	ExTagCtorCopyAssign b(21);
	cxx14::rvalue<ExTagCtorCopyAssign> old = cxx14::exchange(a, cxx14::move(b));
	EXPECT_EQ(11, old.get().v);
	EXPECT_EQ(21, a.v);
	/* B 边界：无 tag 赋值时回退拷贝赋值，源对象保持原值（std::exchange 为
	   moved-from；目标值语义一致，源状态差异已登记契约 §8）。 */
	EXPECT_EQ(21, b.v);
}

TEST(MoveExchange, TagEntrySelfExchangeOnlyMovesOldValue)
{
	ExTagCtorTagAssign x(12);
	cxx14::rvalue<ExTagCtorTagAssign> old = cxx14::exchange(x, cxx14::move(x));
	EXPECT_EQ(12, old.get().v);
	EXPECT_EQ(-1, x.v); /* 只搬旧值，不再赋值 */
}
