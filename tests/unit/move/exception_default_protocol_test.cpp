/* ===========================================================================
 * move 模块契约测试：默认转移协议（move_traits_base）的异常路径（task-56）
 *
 * 契约来源：<cxx14/move/move.hpp> 构件 3)（move_traits_base 默认协议）+
 * 构件 2) 异常安全段（公开文档）：
 *   - steal_from 的放置构造抛异常时，异常从调用点原样传播（目标未构造、
 *     不泄漏已构造资源）；
 *   - move_to_heap 分配失败（operator new 抛）时 release 不动载体、可重试；
 *   - rvalue<T>(T*) 的堆壳回收路径与 make_rvalue_copy 的分配失败路径。
 * 这些分支是“标准库分配失败/元素构造抛异常”的结构性异常边，用类级
 * operator new 与抛异常的拷贝/tag 构造注入，保证可复现、可计数。
 * =========================================================================== */

#include <cxx14/move/move.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <new>

namespace
{

int g_new_throw = 0;
int g_copy_throw = 0;
int g_tag_throw = 0;
int g_live = 0;
int g_freed = 0;

void reset_all()
{
	g_new_throw = 0;
	g_copy_throw = 0;
	g_tag_throw = 0;
	g_live = 0;
	g_freed = 0;
}

/* 拷贝构造可抛：用于 steal_dispatch<false> 的放置构造异常边。 */
struct ThrowOnCopy
{
	int v;

	explicit ThrowOnCopy(int x) : v(x) { ++g_live; }
	ThrowOnCopy(const ThrowOnCopy &o) : v(o.v)
	{
		if (g_copy_throw)
		{
			throw 1;
		}
		++g_live;
	}
	ThrowOnCopy &operator=(const ThrowOnCopy &o)
	{
		v = o.v;
		return *this;
	}
	~ThrowOnCopy() { ++g_freed; }
};

/* tag 构造可抛：用于 steal_dispatch<true> 的放置构造异常边。 */
struct ThrowOnTagCtor
{
	int v;

	explicit ThrowOnTagCtor(int x) : v(x) { ++g_live; }
	ThrowOnTagCtor(const ThrowOnTagCtor &o) : v(o.v) { ++g_live; }
	ThrowOnTagCtor(const cxx14::tag<ThrowOnTagCtor> &o) : v(o.get().v)
	{
		if (g_tag_throw)
		{
			throw 2;
		}
		o.get().v = -1;
		++g_live;
	}
	ThrowOnTagCtor &operator=(const ThrowOnTagCtor &o)
	{
		v = o.v;
		return *this;
	}
	ThrowOnTagCtor &operator=(const cxx14::tag<ThrowOnTagCtor> &o)
	{
		v = o.get().v;
		o.get().v = -1;
		return *this;
	}
	~ThrowOnTagCtor() { ++g_freed; }
};

/* 类级 operator new 可抛：用于 heap_dispatch 分配失败异常边。 */
struct ThrowOnNew
{
	int v;

	explicit ThrowOnNew(int x) : v(x) { ++g_live; }
	ThrowOnNew(const ThrowOnNew &o) : v(o.v) { ++g_live; }
	ThrowOnNew &operator=(const ThrowOnNew &o)
	{
		v = o.v;
		return *this;
	}
	~ThrowOnNew() { ++g_freed; }

	static void *operator new(::std::size_t __n)
	{
		if (g_new_throw)
		{
			throw 3;
		}
		return ::operator new(__n);
	}
	static void operator delete(void *__p) { ::operator delete(__p); }
};

/* tag 可移动 + 分配可抛（heap_dispatch<true>）。 */
struct ThrowOnNewTag
{
	int v;

	explicit ThrowOnNewTag(int x) : v(x) { ++g_live; }
	ThrowOnNewTag(const ThrowOnNewTag &o) : v(o.v) { ++g_live; }
	ThrowOnNewTag(const cxx14::tag<ThrowOnNewTag> &o) : v(o.get().v)
	{
		o.get().v = -1;
		++g_live;
	}
	ThrowOnNewTag &operator=(const ThrowOnNewTag &o)
	{
		v = o.v;
		return *this;
	}
	~ThrowOnNewTag() { ++g_freed; }

	static void *operator new(::std::size_t __n)
	{
		if (g_new_throw)
		{
			throw 4;
		}
		return ::operator new(__n);
	}
	static void operator delete(void *__p) { ::operator delete(__p); }
};

} // namespace

TEST(MoveDefaultProtocol, StealConstructionThrowPropagates)
{
	/* steal_dispatch<false>：无 tag 入口 -> 拷贝放置构造抛。 */
	reset_all();
	ThrowOnCopy src(1);
	ThrowOnCopy dst(0);
	int live_before = g_live;
	g_copy_throw = 1;
	bool threw = false;
	try
	{
		cxx14::move_traits<ThrowOnCopy>::steal_from(&dst, src);
	}
	catch (int e)
	{
		threw = true;
		EXPECT_EQ(1, e);
	}
	EXPECT_TRUE(threw);
	EXPECT_EQ(live_before, g_live); /* 目标未构造、无资源泄漏 */
	g_copy_throw = 0;

	/* steal_dispatch<true>：有 tag 入口 -> tag 构造抛。 */
	ThrowOnTagCtor tsrc(2);
	ThrowOnTagCtor tdst(0);
	live_before = g_live;
	g_tag_throw = 1;
	threw = false;
	try
	{
		cxx14::move_traits<ThrowOnTagCtor>::steal_from(&tdst, tsrc);
	}
	catch (int e)
	{
		threw = true;
		EXPECT_EQ(2, e);
	}
	EXPECT_TRUE(threw);
	EXPECT_EQ(live_before, g_live);
	EXPECT_EQ(2, tsrc.v); /* 源未被搬空（tag 构造先抛） */
}

TEST(MoveDefaultProtocol, HeapDispatchAllocationThrowPropagates)
{
	/* heap_dispatch<false>：拷贝回退的 new 抛。 */
	reset_all();
	ThrowOnNew src(3);
	g_new_throw = 1;
	bool threw = false;
	try
	{
		ThrowOnNew *p = cxx14::move_traits<ThrowOnNew>::move_to_heap(src);
		(void)p;
	}
	catch (int e)
	{
		threw = true;
		EXPECT_EQ(3, e);
	}
	EXPECT_TRUE(threw);
	EXPECT_EQ(3, src.v); /* 源不变 */

	/* heap_dispatch<true>：tag 移动的 new 抛。 */
	reset_all();
	ThrowOnNewTag tsrc(4);
	g_new_throw = 1;
	threw = false;
	try
	{
		ThrowOnNewTag *p = cxx14::move_traits<ThrowOnNewTag>::move_to_heap(tsrc);
		(void)p;
	}
	catch (int e)
	{
		threw = true;
		EXPECT_EQ(4, e);
	}
	EXPECT_TRUE(threw);
	EXPECT_EQ(4, tsrc.v);
}

TEST(MoveDefaultProtocol, ReleaseAllocationThrowKeepsCarrierIntact)
{
	reset_all();
	{
		ThrowOnNewTag src(5);
		cxx14::rvalue<ThrowOnNewTag> r(src);
		EXPECT_FALSE(r.empty());

		g_new_throw = 1;
		bool threw = false;
		try
		{
			ThrowOnNewTag *p = r.release();
			(void)p;
		}
		catch (int e)
		{
			threw = true;
			EXPECT_EQ(4, e);
		}
		EXPECT_TRUE(threw);
		EXPECT_FALSE(r.empty()); /* 分配失败：release 不动载体，可重试 */
		g_new_throw = 0;

		ThrowOnNewTag *p = r.release();
		EXPECT_TRUE(r.empty());
		EXPECT_TRUE(p != 0);
		delete p;
	}
	EXPECT_EQ(g_live, g_freed); /* 全部对象已析构，无泄漏 */
}

TEST(MoveDefaultProtocol, MakeRvalueCopyAllocationOrCopyThrow)
{
	/* make_rvalue_copy：拷贝构造抛 -> 分配出的堆壳？new T(v) 先分配后构造；
	   构造抛由编译器回收分配，异常传播即可。 */
	reset_all();
	ThrowOnCopy src(6);
	g_copy_throw = 1;
	bool threw = false;
	try
	{
		cxx14::rvalue<ThrowOnCopy> r = cxx14::make_rvalue_copy(src);
		(void)r;
	}
	catch (int e)
	{
		threw = true;
		EXPECT_EQ(1, e);
	}
	EXPECT_TRUE(threw);
	g_copy_throw = 0;

	/* 正常路径对照：拷贝一份进载体，源不变。 */
	ThrowOnCopy src2(7);
	{
		cxx14::rvalue<ThrowOnCopy> r = cxx14::make_rvalue_copy(src2);
		EXPECT_EQ(7, r.get().v);
		EXPECT_EQ(7, src2.v);
	}
}
