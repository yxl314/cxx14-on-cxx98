/* ===========================================================================
 * move 模块契约测试：异常安全（B9）与 rvalue<T> 析构违约兜底（task-56）
 *
 * 契约来源：<cxx14/move/move.hpp> 构件 2) 异常安全段（公开文档）：
 *   - steal 抛异常时先回收 T* 形参交进来的堆壳再重抛；
 *   - destroy 违约抛异常时 ~rvalue 吞下（C++98 15.5.1）且载体先置空
 *     （绝不二次 destroy）；
 *   - release 在该情况下回收搬回堆的副本后重抛，不泄漏；
 *   - 复制/赋值转移在源载体 destroy 违约时吞下（BUG-MOVE-003 回归：不得
 *     因构造失败泄漏已窃取对象）；
 *   - move_to_heap 抛异常时 release 不改变载体状态（可重试）。
 * 计数判据：对象/堆壳 new-delete 配平 + destroy 次数。
 * =========================================================================== */

#include <cxx14/move/move.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <new>

namespace
{

int g_news = 0;
int g_deletes = 0;
int g_destroys = 0;
int g_steal_throw = 0;
int g_destroy_throw = 0;
int g_heap_throw = 0;

void reset_all()
{
	g_news = 0;
	g_deletes = 0;
	g_destroys = 0;
	g_steal_throw = 0;
	g_destroy_throw = 0;
	g_heap_throw = 0;
}

/* ---------------------------------------------------------------------------
 * (A) steal_from 违约抛异常的类型：验证堆壳回收 / 源不变 / 载体状态一致。
 * ------------------------------------------------------------------------- */
struct StealThrow
{
	int v;

	explicit StealThrow(int x) : v(x) {}
	StealThrow(const StealThrow &o) : v(o.v) {}
	StealThrow(const cxx14::tag<StealThrow> &o) : v(o.get().v) { o.get().v = -1; }
	StealThrow &operator=(const StealThrow &o)
	{
		v = o.v;
		return *this;
	}
	StealThrow &operator=(const cxx14::tag<StealThrow> &o)
	{
		v = o.get().v;
		o.get().v = -1;
		return *this;
	}
	~StealThrow() {}

	static void *operator new(::std::size_t __n)
	{
		++g_news;
		return ::operator new(__n);
	}
	static void operator delete(void *__p)
	{
		++g_deletes;
		::operator delete(__p);
	}
};

/* ---------------------------------------------------------------------------
 * (B) destroy 违约抛异常的类型：验证 ~rvalue 吞异常 / release 重抛回收 /
 *     复制转移吞下不泄漏。
 * ------------------------------------------------------------------------- */
struct DestroyThrow
{
	int v;

	explicit DestroyThrow(int x) : v(x) {}
	DestroyThrow(const DestroyThrow &o) : v(o.v) {}
	DestroyThrow(const cxx14::tag<DestroyThrow> &o) : v(o.get().v) { o.get().v = -1; }
	DestroyThrow &operator=(const DestroyThrow &o)
	{
		v = o.v;
		return *this;
	}
	~DestroyThrow() {}
};

/* ---------------------------------------------------------------------------
 * (C) move_to_heap 违约抛异常的类型：验证 release 不动载体、可重试。
 * ------------------------------------------------------------------------- */
struct HeapThrow
{
	int v;

	explicit HeapThrow(int x) : v(x) {}
	HeapThrow(const HeapThrow &o) : v(o.v) {}
	~HeapThrow() {}

	static void *operator new(::std::size_t __n)
	{
		++g_news;
		return ::operator new(__n);
	}
	static void operator delete(void *__p)
	{
		++g_deletes;
		::operator delete(__p);
	}
};

} // namespace

namespace cxx14
{

template <>
struct move_traits<StealThrow>
{
	enum
	{
		nothrow_move = 0
	};

	static void steal_from(StealThrow *__dst, StealThrow &__src)
	{
		if (g_steal_throw)
		{
			throw 9;
		}
		::new (static_cast<void *>(__dst)) StealThrow(__src);
	}
	static void destroy(StealThrow *__p)
	{
		++g_destroys;
		__p->~StealThrow();
	}
	static StealThrow *move_to_heap(StealThrow &__src) { return new StealThrow(__src); }
};

template <>
struct move_traits<DestroyThrow>
{
	enum
	{
		nothrow_move = 0
	};

	static void steal_from(DestroyThrow *__dst, DestroyThrow &__src)
	{
		::new (static_cast<void *>(__dst)) DestroyThrow(__src);
		__src.v = -1;
	}
	static void destroy(DestroyThrow *__p)
	{
		++g_destroys;
		__p->~DestroyThrow();
		if (g_destroy_throw)
		{
			/* 模拟“资源已释放的析构过程中违约抛异常”。 */
			throw 7;
		}
	}
	static DestroyThrow *move_to_heap(DestroyThrow &__src) { return new DestroyThrow(__src); }
};

template <>
struct move_traits<HeapThrow>
{
	enum
	{
		nothrow_move = 0
	};

	static void steal_from(HeapThrow *__dst, HeapThrow &__src)
	{
		::new (static_cast<void *>(__dst)) HeapThrow(__src);
	}
	static void destroy(HeapThrow *__p)
	{
		++g_destroys;
		__p->~HeapThrow();
	}
	static HeapThrow *move_to_heap(HeapThrow &__src)
	{
		if (g_heap_throw)
		{
			throw 5;
		}
		return new HeapThrow(__src);
	}
};

} // namespace cxx14

TEST(MoveExceptionSafety, StealThrowFromPointerConstructorRecyclesHeapShell)
{
	reset_all();
	g_steal_throw = 1;
	StealThrow *shell = new StealThrow(1);
	EXPECT_EQ(1, g_news);

	bool threw = false;
	try
	{
		cxx14::rvalue<StealThrow> r(shell);
		(void)r;
	}
	catch (int e)
	{
		threw = true;
		EXPECT_EQ(9, e);
	}
	EXPECT_TRUE(threw);
	EXPECT_EQ(1, g_news);
	EXPECT_EQ(1, g_deletes); /* 堆壳必须被回收 */
	EXPECT_EQ(0, g_destroys);
}

TEST(MoveExceptionSafety, StealThrowFromLvalueAndTagConstructors)
{
	reset_all();
	g_steal_throw = 1;

	StealThrow src(2);
	bool threw = false;

	try
	{
		cxx14::rvalue<StealThrow> r(src);
		(void)r;
	}
	catch (int)
	{
		threw = true;
	}
	EXPECT_TRUE(threw);
	EXPECT_EQ(2, src.v); /* 窃取失败：源不变 */
	EXPECT_EQ(0, g_destroys);

	threw = false;
	try
	{
		cxx14::rvalue<StealThrow> r(cxx14::move(src));
		(void)r;
	}
	catch (int)
	{
		threw = true;
	}
	EXPECT_TRUE(threw);
	EXPECT_EQ(2, src.v);
	EXPECT_EQ(0, g_destroys);
}

TEST(MoveExceptionSafety, StealThrowDuringTransferKeepsSourceLive)
{
	reset_all();
	StealThrow src(3);
	cxx14::rvalue<StealThrow> holder(src);
	EXPECT_FALSE(holder.empty());

	g_steal_throw = 1;
	bool threw = false;
	try
	{
		cxx14::rvalue<StealThrow> target(holder);
		(void)target;
	}
	catch (int)
	{
		threw = true;
	}
	EXPECT_TRUE(threw);
	EXPECT_FALSE(holder.empty()); /* 源载体未被搬空（窃取失败） */
	g_steal_throw = 0;
}

TEST(MoveExceptionSafety, StealThrowDuringAssignmentLeavesTargetEmpty)
{
	reset_all();
	{
		StealThrow src(4);
		cxx14::rvalue<StealThrow> source(src);
		cxx14::rvalue<StealThrow> other(static_cast<StealThrow *>(0));
		EXPECT_TRUE(other.empty());

		g_steal_throw = 1;
		bool threw = false;
		try
		{
			other = source;
		}
		catch (int)
		{
			threw = true;
		}
		EXPECT_TRUE(threw);
		EXPECT_TRUE(other.empty());   /* 目标先 _M_reset，异常后仍为空 */
		EXPECT_FALSE(source.empty()); /* 源仍持有 */
		EXPECT_EQ(0, g_destroys);
		g_steal_throw = 0;
	}
	/* 作用域结束：source 析构回收其持有对象 -> 恰 1 次 destroy。 */
	EXPECT_EQ(1, g_destroys);
}

TEST(MoveExceptionSafety, StealThrowDuringExchangeTagEntryKeepsObject)
{
	reset_all();
	StealThrow obj(5);
	StealThrow src(6);
	g_steal_throw = 1;
	bool threw = false;
	try
	{
		cxx14::rvalue<StealThrow> old = cxx14::exchange(obj, cxx14::move(src));
		(void)old;
	}
	catch (int)
	{
		threw = true;
	}
	EXPECT_TRUE(threw);
	EXPECT_EQ(5, obj.v); /* 旧值搬运失败：obj 不变 */
	EXPECT_EQ(6, src.v);
	g_steal_throw = 0;
}

TEST(MoveExceptionSafety, DestructorSwallowsDestroyViolationAndNeverDoubleDestroys)
{
	reset_all();
	{
		cxx14::rvalue<DestroyThrow> r(new DestroyThrow(1)); /* 堆壳走 default new */
		EXPECT_FALSE(r.empty());
		g_destroy_throw = 1;
		/* 作用域结束：~rvalue -> _M_reset -> destroy 抛 -> 被吞掉（不 terminate）。 */
	}
	g_destroy_throw = 0;
	EXPECT_EQ(1, g_destroys); /* 只 destroy 一次，无二次析构 */
}

TEST(MoveExceptionSafety, ReleaseRethrowsDestroyViolationAfterRecyclingHeapCopy)
{
	reset_all();
	DestroyThrow obj(2);
	cxx14::rvalue<DestroyThrow> r(obj);
	EXPECT_FALSE(r.empty());

	g_destroy_throw = 1;
	bool threw = false;
	try
	{
		DestroyThrow *p = r.release(); /* move_to_heap 成功 -> destroy 抛 -> 回收 p 后重抛 */
		(void)p;
	}
	catch (int e)
	{
		threw = true;
		EXPECT_EQ(7, e);
	}
	EXPECT_TRUE(threw);
	EXPECT_TRUE(r.empty());    /* 载体已置空，不再二次 destroy */
	EXPECT_EQ(1, g_destroys);
	g_destroy_throw = 0;
}

TEST(MoveExceptionSafety, TransferSwallowsSourceDestroyViolationWithoutLeak)
{
	reset_all();
	{
		DestroyThrow src(3);
		cxx14::rvalue<DestroyThrow> source(src); /* 源载体持有对象 */
		EXPECT_FALSE(source.empty());

		g_destroy_throw = 1;
		/* BUG-MOVE-003 回归：目标窃取成功、源 _M_reset 的 destroy 违约抛异常
		   -> 复制构造吞下；目标正常完成构造，源已置空。 */
		cxx14::rvalue<DestroyThrow> target(source);
		g_destroy_throw = 0;
		EXPECT_FALSE(target.empty());
		EXPECT_TRUE(source.empty());
		EXPECT_EQ(3, target.get().v);
		EXPECT_EQ(1, g_destroys);
	}
	EXPECT_EQ(2, g_destroys); /* target 析构一次；source 空载体不再 destroy */
}

TEST(MoveExceptionSafety, TransferAssignmentSwallowsSourceDestroyViolation)
{
	reset_all();
	DestroyThrow src(4);
	cxx14::rvalue<DestroyThrow> source(src);
	cxx14::rvalue<DestroyThrow> target(static_cast<DestroyThrow *>(0));

	g_destroy_throw = 1;
	target = source;
	g_destroy_throw = 0;
	EXPECT_FALSE(target.empty());
	EXPECT_TRUE(source.empty());
	EXPECT_EQ(4, target.get().v);
	EXPECT_EQ(1, g_destroys);
}

TEST(MoveExceptionSafety, HeapThrowLeavesCarrierIntactAndRetryable)
{
	reset_all();
	HeapThrow src(5);
	cxx14::rvalue<HeapThrow> r(src);
	EXPECT_FALSE(r.empty());

	g_heap_throw = 1;
	bool threw = false;
	try
	{
		HeapThrow *p = r.release();
		(void)p;
	}
	catch (int e)
	{
		threw = true;
		EXPECT_EQ(5, e);
	}
	EXPECT_TRUE(threw);
	EXPECT_FALSE(r.empty()); /* 载体原封：move_to_heap 抛在 _M_reset 之前 */
	EXPECT_EQ(0, g_destroys);

	g_heap_throw = 0;
	HeapThrow *p = r.release();
	EXPECT_TRUE(r.empty());
	EXPECT_TRUE(p != 0);
	EXPECT_EQ(5, p->v);
	EXPECT_EQ(1, g_destroys);
	delete p;
	EXPECT_EQ(g_news, g_deletes); /* 堆壳/副本配平，无泄漏 */
}

TEST(MoveExceptionSafety, NormalDestructorRecyclesUnconsumedObject)
{
	/* 对照：未消费的载体析构必须回收对象（非异常路径 _M_reset 覆盖）。 */
	reset_all();
	{
		cxx14::rvalue<DestroyThrow> r(new DestroyThrow(6));
		EXPECT_FALSE(r.empty());
	}
	EXPECT_EQ(1, g_destroys);
}
