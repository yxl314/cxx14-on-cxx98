/* ===========================================================================
 * move 模块契约测试：swap 移动感知交换（task-56）
 *
 * 契约来源：<cxx14/move/move.hpp> 构件 7) 与“已知局限”（公开文档）：
 *   - 类/联合类型：有 tag 移动入口 -> 三次 tag 移动（无拷贝、无额外分配）；
 *     否则 -> 三次拷贝交换；两者都没有 -> 实例化处编译失败（负向锁定）；
 *   - 泛型重载只对类/联合类型启用（标量/指针请用 std::swap，避免二义）；
 *   - 数组重载逐层递归到最内层元素（多维数组）；const/volatile 元素数组不参与；
 *   - 自交换保护：swap_one 用 cxx14::addressof 比较（绕过用户重载 operator&），
 *     同一对象不交换、不做自移动；
 *   - union 是 class type（BUG-MOVE-002 回归：union 必须可 swap）。
 * =========================================================================== */

#include <cxx14/move/move.hpp>

#include <gtest/gtest.h>

namespace
{

int g_copies = 0;
int g_copies_assign = 0;
int g_tag_moves = 0;
int g_tag_assigns = 0;

void reset_counters()
{
	g_copies = 0;
	g_copies_assign = 0;
	g_tag_moves = 0;
	g_tag_assigns = 0;
}

int g_total_ops() { return g_copies + g_copies_assign + g_tag_moves + g_tag_assigns; }

/* 有 tag 移动入口：swap 应走三次 tag 移动（0 拷贝）。 */
struct TagSwap
{
	int v;

	TagSwap() : v(0) {}
	explicit TagSwap(int x) : v(x) {}
	TagSwap(const TagSwap &o) : v(o.v) { ++g_copies; }
	TagSwap(const cxx14::tag<TagSwap> &o) : v(o.get().v)
	{
		++g_tag_moves;
		o.get().v = -1;
	}
	TagSwap &operator=(const TagSwap &o)
	{
		++g_copies_assign;
		v = o.v;
		return *this;
	}
	TagSwap &operator=(const cxx14::tag<TagSwap> &o)
	{
		++g_tag_assigns;
		v = o.get().v;
		o.get().v = -1;
		return *this;
	}
};

/* 纯拷贝类型：swap 走三次拷贝交换。 */
struct CopySwap
{
	int v;

	explicit CopySwap(int x) : v(x) {}
	CopySwap(const CopySwap &o) : v(o.v) { ++g_copies; }
	CopySwap &operator=(const CopySwap &o)
	{
		++g_copies_assign;
		v = o.v;
		return *this;
	}
};

struct Member
{
	int v;
	explicit Member(int x) : v(x) {}
};

union UnionValue
{
	int i;
	float f;
};

/* operator& 恒返回空指针：自交换保护必须仍能分辨不同对象。 */
struct EvilAddrNullCopy
{
	int v;

	explicit EvilAddrNullCopy(int x) : v(x) {}
	EvilAddrNullCopy(const EvilAddrNullCopy &o) : v(o.v) {}
	EvilAddrNullCopy &operator=(const EvilAddrNullCopy &o)
	{
		v = o.v;
		return *this;
	}
	EvilAddrNullCopy *operator&() { return 0; }
	const EvilAddrNullCopy *operator&() const { return 0; }
};

} // namespace

TEST(MoveSwap, TagMovableClassUsesThreeTagMoves)
{
	reset_counters();
	TagSwap a(1);
	TagSwap b(2);
	cxx14::swap(a, b);
	EXPECT_EQ(2, a.v);
	EXPECT_EQ(1, b.v);
	EXPECT_EQ(0, g_copies);
	EXPECT_EQ(0, g_copies_assign);
	EXPECT_EQ(1, g_tag_moves);
	EXPECT_EQ(2, g_tag_assigns);
}

TEST(MoveSwap, CopyOnlyClassUsesThreeCopies)
{
	reset_counters();
	CopySwap a(3);
	CopySwap b(4);
	cxx14::swap(a, b);
	EXPECT_EQ(4, a.v);
	EXPECT_EQ(3, b.v);
	EXPECT_EQ(1, g_copies);
	EXPECT_EQ(2, g_copies_assign);
	EXPECT_EQ(0, g_tag_moves);
}

TEST(MoveSwap, SelfSwapIsNoOp)
{
	reset_counters();
	TagSwap a(5);
	TagSwap &ref = a;
	cxx14::swap(a, ref);
	EXPECT_EQ(5, a.v);
	EXPECT_EQ(0, g_total_ops()); /* 自交换不做任何移动/拷贝 */

	CopySwap c(6);
	CopySwap &cref = c;
	cxx14::swap(c, cref);
	EXPECT_EQ(6, c.v);
	EXPECT_EQ(0, g_total_ops());
}

TEST(MoveSwap, UnionCanBeSwapped)
{
	/* BUG-MOVE-002 回归：union 属于 class type，std::swap 可用；
	   cxx14::swap 不得因 __is_class(union) 判定漏掉。 */
	UnionValue a;
	UnionValue b;
	a.i = 1;
	b.i = 2;
	cxx14::swap(a, b);
	EXPECT_EQ(2, a.i);
	EXPECT_EQ(1, b.i);

	/* union 数组：走数组重载 -> 逐元素 swap。 */
	UnionValue aa[2];
	UnionValue bb[2];
	aa[0].i = 10;
	aa[1].i = 11;
	bb[0].i = 20;
	bb[1].i = 21;
	cxx14::swap(aa, bb);
	EXPECT_EQ(20, aa[0].i);
	EXPECT_EQ(21, aa[1].i);
	EXPECT_EQ(10, bb[0].i);
	EXPECT_EQ(11, bb[1].i);
}

TEST(MoveSwap, PredefinedArrayOverloadSwapsElementwise)
{
	/* 标量一维数组。 */
	int a[3] = {1, 2, 3};
	int b[3] = {4, 5, 6};
	cxx14::swap(a, b);
	EXPECT_EQ(4, a[0]);
	EXPECT_EQ(6, a[2]);
	EXPECT_EQ(1, b[0]);

	/* 类一维数组：元素逐个 swap（tag 移动路径）。 */
	reset_counters();
	TagSwap ta[2] = {TagSwap(7), TagSwap(8)};
	TagSwap tb[2] = {TagSwap(9), TagSwap(10)};
	reset_counters(); /* 只测 swap 本身的操作数 */
	cxx14::swap(ta, tb);
	EXPECT_EQ(9, ta[0].v);
	EXPECT_EQ(10, ta[1].v);
	EXPECT_EQ(7, tb[0].v);
	EXPECT_EQ(2, g_tag_moves); /* 2 个元素各 1 次 tag move + 2 次 tag assign */

	/* 二维类数组：递归到最内层元素。 */
	TagSwap m1[2][2];
	TagSwap m2[2][2];
	for (int i = 0; i < 2; ++i)
	{
		for (int j = 0; j < 2; ++j)
		{
			m1[i][j].v = i * 10 + j;
			m2[i][j].v = 100 + i * 10 + j;
		}
	}
	cxx14::swap(m1, m2);
	EXPECT_EQ(100, m1[0][0].v);
	EXPECT_EQ(111, m1[1][1].v);
	EXPECT_EQ(0, m2[0][0].v);
	EXPECT_EQ(11, m2[1][1].v);

	/* 二维标量数组。 */
	int sa[2][2] = {{1, 2}, {3, 4}};
	int sb[2][2] = {{5, 6}, {7, 8}};
	cxx14::swap(sa, sb);
	EXPECT_EQ(5, sa[0][0]);
	EXPECT_EQ(8, sa[1][1]);
	EXPECT_EQ(1, sb[0][0]);
}

TEST(MoveSwap, SelfArraySwapIsNoOp)
{
	reset_counters();
	TagSwap a[2] = {TagSwap(1), TagSwap(2)};
	cxx14::swap(a, a);
	EXPECT_EQ(1, a[0].v);
	EXPECT_EQ(2, a[1].v);
	EXPECT_EQ(0, g_total_ops());

	int v[3] = {1, 2, 3};
	cxx14::swap(v, v);
	EXPECT_EQ(1, v[0]);
	EXPECT_EQ(3, v[2]);
}

TEST(MoveSwap, AddressOfBypassKeepsSelfSwapGuardCorrect)
{
	/* BUG-MOVE-001 回归：operator& 恒返回 0 的两个不同对象不得被误判为自交换
	   （修复前 swap 静默不交换）。 */
	EvilAddrNullCopy a(31);
	EvilAddrNullCopy b(32);
	cxx14::swap(a, b);
	EXPECT_EQ(32, a.v);
	EXPECT_EQ(31, b.v);

	/* 同一对象自交换仍为 no-op（addressof 判等）。 */
	EvilAddrNullCopy &ref = a;
	cxx14::swap(a, ref);
	EXPECT_EQ(32, a.v);
}

// ===========================================================================
// FIND-MOVE-001 回归：swap 三档分派
//   (a) explicit tag 移动构造 + 仅拷贝赋值（无 tag 赋值）→ 混合路径
//       `T tmp(move(a)); a = b; b = T(move(tmp));`（std::swap 对等价真实
//       移动构造类型可用；旧实现直接 `a = move(b)` 无匹配硬错）；
//   (b) tag 构造 + tag 赋值（move-only）→ 三次 tag 移动；
//   (c) 数组元素递归到 (a)/(b)。
// ===========================================================================
namespace
{

struct SwapTagCtorCopyAssign
{
	int v;
	explicit SwapTagCtorCopyAssign(int __x) : v(__x) {}
	SwapTagCtorCopyAssign(const SwapTagCtorCopyAssign &__o) : v(__o.v) {}
	SwapTagCtorCopyAssign &operator=(const SwapTagCtorCopyAssign &__o)
	{
		v = __o.v;
		return *this;
	}
	explicit SwapTagCtorCopyAssign(const cxx14::tag<SwapTagCtorCopyAssign> &__o)
		: v(__o.get().v)
	{
		__o.get().v = -1;
	}
};

struct SwapTagCtorTagAssign
{
	int v;
	explicit SwapTagCtorTagAssign(int __x) : v(__x) {}
	SwapTagCtorTagAssign(const cxx14::tag<SwapTagCtorTagAssign> &__o)
		: v(__o.get().v)
	{
		__o.get().v = -1;
	}
	SwapTagCtorTagAssign &operator=(const cxx14::tag<SwapTagCtorTagAssign> &__o)
	{
		v = __o.get().v;
		__o.get().v = -1;
		return *this;
	}
private:
	SwapTagCtorTagAssign(const SwapTagCtorTagAssign &);
	SwapTagCtorTagAssign &operator=(const SwapTagCtorTagAssign &);
};

} // namespace

TEST(MoveSwap, TagCtorCopyAssignUsesCopyAssignFallback)
{
	SwapTagCtorCopyAssign a(1);
	SwapTagCtorCopyAssign b(2);
	cxx14::swap(a, b);
	EXPECT_EQ(2, a.v);
	EXPECT_EQ(1, b.v);

	/* 自交换 no-op（addressof 判等） */
	cxx14::swap(a, a);
	EXPECT_EQ(2, a.v);
}

TEST(MoveSwap, TagCtorTagAssignMoveOnlySwaps)
{
	SwapTagCtorTagAssign a(3);
	SwapTagCtorTagAssign b(4);
	cxx14::swap(a, b);
	EXPECT_EQ(4, a.v);
	EXPECT_EQ(3, b.v);
}

TEST(MoveSwap, ArrayOfTagCtorCopyAssignSwaps)
{
	SwapTagCtorCopyAssign a[2] = {SwapTagCtorCopyAssign(1), SwapTagCtorCopyAssign(2)};
	SwapTagCtorCopyAssign b[2] = {SwapTagCtorCopyAssign(3), SwapTagCtorCopyAssign(4)};
	cxx14::swap(a, b);
	EXPECT_EQ(3, a[0].v);
	EXPECT_EQ(4, a[1].v);
	EXPECT_EQ(1, b[0].v);
	EXPECT_EQ(2, b[1].v);
}


