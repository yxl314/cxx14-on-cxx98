/* ===========================================================================
 * move 模块契约测试：move_if_noexcept / move_traits 定制点（task-56）
 *
 * 契约来源：<cxx14/move/move.hpp> 构件 3)/3b)/5)（公开文档）：
 *   - move_if_noexcept(T&)：C++14 std::move_if_noexcept 的能力近似，判据是
 *     公开定制点 move_traits<T>::nothrow_move；
 *     nothrow_move 为真 -> tag<T>（移动分支）；为假 -> const T&（拷贝回退）；
 *   - 默认 nothrow_move 由 move_traits_base<T> 按“T 是否有 tag 移动构造”自动
 *     判定（契约规定 tag 移动构造/赋值不得抛出）；
 *   - 只想覆盖 nothrow_move 时可派生 move_traits_base<T> 并令 nothrow_move=0
 *     （典型：移动实际可能抛 -> move_if_noexcept 回退拷贝）；
 *   - nothrow_move=1 但 T 无 tag 入口时，返回的 tag 只能被 rvalue<T> 载体 /
 *     自定义消费者消费，T 自身构造不了。
 *   - move_traits<T> 默认派生自 move_traits_base（类型关系可观察）。
 * =========================================================================== */

#include <cxx14/move/move.hpp>

#include <gtest/gtest.h>

namespace
{

int g_copies = 0;
int g_tag_moves = 0;
int g_steal_calls = 0;
int g_destroy_calls = 0;
int g_heap_calls = 0;

void reset_counters()
{
	g_copies = 0;
	g_tag_moves = 0;
	g_steal_calls = 0;
	g_destroy_calls = 0;
	g_heap_calls = 0;
}

/* 有 tag 移动构造（默认 nothrow_move=1）：move_if_noexcept 应走 tag 分支。 */
struct NothrowMovable
{
	int v;

	explicit NothrowMovable(int x) : v(x) {}
	NothrowMovable(const NothrowMovable &o) : v(o.v) { ++g_copies; }
	NothrowMovable(const cxx14::tag<NothrowMovable> &o) : v(o.get().v)
	{
		++g_tag_moves;
		o.get().v = -1;
	}
	NothrowMovable &operator=(const NothrowMovable &o)
	{
		v = o.v;
		return *this;
	}
	NothrowMovable &operator=(const cxx14::tag<NothrowMovable> &o)
	{
		v = o.get().v;
		o.get().v = -1;
		return *this;
	}
};

/* 无 tag 移动构造（默认 nothrow_move=0）：走 const T& 拷贝回退分支。 */
struct CopyFallback
{
	int v;

	explicit CopyFallback(int x) : v(x) {}
	CopyFallback(const CopyFallback &o) : v(o.v) { ++g_copies; }
	CopyFallback &operator=(const CopyFallback &o)
	{
		v = o.v;
		return *this;
	}
};

/* 移动实际可能抛的类型：有 tag 入口但显式把 nothrow_move 降为 0。 */
struct MaybeThrowMove
{
	int v;

	explicit MaybeThrowMove(int x) : v(x) {}
	MaybeThrowMove(const MaybeThrowMove &o) : v(o.v) { ++g_copies; }
	MaybeThrowMove(const cxx14::tag<MaybeThrowMove> &o) : v(o.get().v)
	{
		++g_tag_moves;
		o.get().v = -1;
	}
	MaybeThrowMove &operator=(const MaybeThrowMove &o)
	{
		v = o.v;
		return *this;
	}
};

/* 无 tag 入口但申报 nothrow_move=1（tag 只能被载体/自定义消费者消费）。 */
struct OptimisticOnly
{
	int v;

	explicit OptimisticOnly(int x) : v(x) {}
	OptimisticOnly(const OptimisticOnly &o) : v(o.v) { ++g_copies; }
	OptimisticOnly &operator=(const OptimisticOnly &o)
	{
		v = o.v;
		return *this;
	}
};

/* 完全自定义转移协议（不可拷贝）：测试 move_traits 特化被载体采用。 */
struct CustomProtocol
{
	int v;

	explicit CustomProtocol(int x) : v(x) {}

private:
	CustomProtocol(const CustomProtocol &);
	CustomProtocol &operator=(const CustomProtocol &);
};

/* move_if_noexcept 返回类型判定（重载决议）：tag 分支返回 1，拷贝回退返回 2。 */
template <typename T>
int noex_kind(const cxx14::tag<T> &)
{
	return 1;
}

template <typename T>
int noex_kind(const T &)
{
	return 2;
}

} // namespace

namespace cxx14
{

template <>
struct move_traits<MaybeThrowMove> : move_traits_base<MaybeThrowMove>
{
	enum
	{
		nothrow_move = 0
	};
};

template <>
struct move_traits<OptimisticOnly> : move_traits_base<OptimisticOnly>
{
	enum
	{
		nothrow_move = 1
	};
};

template <>
struct move_traits<CustomProtocol>
{
	enum
	{
		nothrow_move = 0
	};

	static void steal_from(CustomProtocol *__dst, CustomProtocol &__src)
	{
		++g_steal_calls;
		::new (static_cast<void *>(__dst)) CustomProtocol(__src.v);
		__src.v = -1;
	}
	static void destroy(CustomProtocol *__p)
	{
		++g_destroy_calls;
		__p->~CustomProtocol();
	}
	static CustomProtocol *move_to_heap(CustomProtocol &__src)
	{
		++g_heap_calls;
		return new CustomProtocol(__src.v);
	}
};

} // namespace cxx14

TEST(MoveIfNoexcept, DefaultNothrowMoveFollowsTagCtor)
{
	EXPECT_TRUE(!!cxx14::move_traits<NothrowMovable>::nothrow_move);
	EXPECT_FALSE(!!cxx14::move_traits<CopyFallback>::nothrow_move);
	EXPECT_FALSE(!!cxx14::move_traits<int>::nothrow_move);
}

TEST(MoveIfNoexcept, MovableBranchReturnsTagAndMovesAtConsume)
{
	reset_counters();
	NothrowMovable x(5);
	EXPECT_EQ(1, noex_kind(cxx14::move_if_noexcept(x)));
	EXPECT_EQ(0, g_copies);
	EXPECT_EQ(0, g_tag_moves);

	NothrowMovable y(cxx14::move_if_noexcept(x));
	EXPECT_EQ(5, y.v);
	EXPECT_EQ(-1, x.v);
	EXPECT_EQ(1, g_tag_moves);
	EXPECT_EQ(0, g_copies);
}

TEST(MoveIfNoexcept, CopyFallbackBranchReturnsConstReference)
{
	reset_counters();
	CopyFallback x(6);
	EXPECT_EQ(2, noex_kind(cxx14::move_if_noexcept(x)));

	CopyFallback y(cxx14::move_if_noexcept(x));
	EXPECT_EQ(6, y.v);
	EXPECT_EQ(6, x.v);
	EXPECT_EQ(1, g_copies);
}

TEST(MoveIfNoexcept, TrivialTypeFallsBackToConstReference)
{
	int x = 9;
	const int &r = cxx14::move_if_noexcept(x);
	EXPECT_EQ(&x, &r);
	EXPECT_EQ(2, noex_kind(cxx14::move_if_noexcept(x)));
}

TEST(MoveIfNoexcept, CustomNothrowMoveZeroForcesCopyFallback)
{
	/* 有 tag 入口但移动可能抛：特化把 nothrow_move 降为 0 -> 拷贝回退。 */
	reset_counters();
	MaybeThrowMove x(7);
	EXPECT_FALSE(!!cxx14::move_traits<MaybeThrowMove>::nothrow_move);
	EXPECT_EQ(2, noex_kind(cxx14::move_if_noexcept(x)));

	MaybeThrowMove y(cxx14::move_if_noexcept(x));
	EXPECT_EQ(7, y.v);
	EXPECT_EQ(7, x.v);  /* 拷贝回退：源不被搬空 */
	EXPECT_EQ(1, g_copies);
	EXPECT_EQ(0, g_tag_moves);
}

TEST(MoveIfNoexcept, OptimisticFlagWithoutTagEntryIsConsumableByCarrier)
{
	/* nothrow_move=1 但 T 无 tag 入口：move_if_noexcept 返回 tag<T>，
	   T 自身构造不了，但 rvalue<T> 载体可以用（默认协议拷贝窃取）。 */
	reset_counters();
	OptimisticOnly x(8);
	EXPECT_TRUE(!!cxx14::move_traits<OptimisticOnly>::nothrow_move);
	EXPECT_EQ(1, noex_kind(cxx14::move_if_noexcept(x)));

	cxx14::rvalue<OptimisticOnly> w(cxx14::move_if_noexcept(x));
	EXPECT_EQ(8, w.get().v);
	EXPECT_EQ(1, g_copies); /* 载体 steal 走拷贝回退 */
}

TEST(MoveIfNoexcept, MoveTraitsDefaultsDeriveFromBase)
{
	/* move_traits<T> 默认派生自 move_traits_base<T>：基类指针转换可观察。 */
	cxx14::move_traits_base<NothrowMovable> *base =
		static_cast<cxx14::move_traits_base<NothrowMovable> *>(0);
	(void)base;
	EXPECT_TRUE(!!cxx14::move_traits<NothrowMovable>::nothrow_move);
	EXPECT_FALSE(!!cxx14::move_traits<MaybeThrowMove>::nothrow_move);
}

TEST(MoveTraits, DefaultStealAndDestroyAndMoveToHeap)
{
	/* move_traits_base 默认协议的三个操作：有 tag 入口走移动，无则拷贝。 */
	reset_counters();
	{
		NothrowMovable src(2);
		NothrowMovable dst(0);
		cxx14::move_traits<NothrowMovable>::steal_from(&dst, src);
		EXPECT_EQ(2, dst.v);
		EXPECT_EQ(-1, src.v);
		EXPECT_EQ(1, g_tag_moves);
		cxx14::move_traits<NothrowMovable>::destroy(&dst);
		/* destroy 调 ~NothrowMovable（无计数；对象已就位即可） */
	}

	{
		CopyFallback src(3);
		CopyFallback dst(0);
		cxx14::move_traits<CopyFallback>::steal_from(&dst, src);
		EXPECT_EQ(3, dst.v);
		EXPECT_EQ(3, src.v);
		EXPECT_EQ(1, g_copies);
		cxx14::move_traits<CopyFallback>::destroy(&dst);
	}

	{
		NothrowMovable src(4);
		NothrowMovable *p = cxx14::move_traits<NothrowMovable>::move_to_heap(src);
		EXPECT_EQ(4, p->v);
		EXPECT_EQ(-1, src.v);
		delete p;
	}

	{
		CopyFallback src(5);
		CopyFallback *p = cxx14::move_traits<CopyFallback>::move_to_heap(src);
		EXPECT_EQ(5, p->v);
		EXPECT_EQ(5, src.v);
		delete p;
	}
}

TEST(MoveTraits, CustomProtocolUsedByCarrier)
{
	reset_counters();
	{
		CustomProtocol src(11);
		cxx14::rvalue<CustomProtocol> w(src); /* steal_from 特化 */
		EXPECT_EQ(11, w.get().v);
		EXPECT_EQ(-1, src.v);
		EXPECT_EQ(1, g_steal_calls);

		CustomProtocol *p = w.release(); /* move_to_heap 特化 */
		EXPECT_EQ(11, p->v);
		EXPECT_EQ(1, g_heap_calls);
		EXPECT_EQ(1, g_destroy_calls);
		delete p;
	}
	EXPECT_FALSE(!!cxx14::move_traits<CustomProtocol>::nothrow_move);
}
