/* ===========================================================================
 * move 模块契约测试：rvalue<T> 持有式载体生命周期（task-56）
 *
 * 契约来源：<cxx14/move/move.hpp> 构件 2)（公开文档）：
 *   - T 就地对齐存储在载体内（不再额外 new 堆对象）；
 *   - explicit rvalue(T*)：接管堆对象（窃取内容后释放堆壳）；空指针得到空载体；
 *   - explicit rvalue(T&)：构造即窃取（有 tag 移动构造用移动，否则拷贝），
 *     源进入“有效但内容未指定”状态；
 *   - rvalue(const tag<T>&)：非 explicit（copy-init “存包装”合法）；
 *   - rvalue(const rvalue&)：复制即转移（源载体被搬空）；operator= 同语义，
 *     自赋值无操作；
 *   - T* release()：内容搬回堆并交出所有权；空载体返回 0；
 *   - 未被消费时析构回收（不泄漏）；empty() 报告是否仍持有对象；
 *   - 单次消费契约：被 T(const tag<T>&) 借用消费后载体仍持 moved-from 空壳，
 *     empty() 仍为 false，直到转移/release/析构。
 * =========================================================================== */

#include <cxx14/move/move.hpp>

#include <gtest/gtest.h>

#include <cstddef>

namespace
{

int g_copies = 0;
int g_heap_news = 0;
int g_heap_deletes = 0;
int g_tag_moves = 0;
int g_copies_assign = 0;
int g_tag_assigns = 0;
int g_destroys = 0;

void reset_counters()
{
	g_copies = 0;
	g_heap_news = 0;
	g_heap_deletes = 0;
	g_tag_moves = 0;
	g_copies_assign = 0;
	g_tag_assigns = 0;
	g_destroys = 0;
}

/* tag 可移动值类型：资源在成员指针里，便于用分配计数验证不泄漏。 */
struct Tracked
{
	int v;
	int *heap;

	explicit Tracked(int x) : v(x), heap(new int(x)) {}
	Tracked(const Tracked &o) : v(o.v), heap(new int(*o.heap)) { ++g_copies; }
	Tracked(const cxx14::tag<Tracked> &o) : v(o.get().v), heap(o.get().heap)
	{
		++g_tag_moves;
		o.get().v = -1;
		o.get().heap = 0;
	}
	Tracked &operator=(const Tracked &o)
	{
		++g_copies_assign;
		v = o.v;
		delete heap;
		heap = o.heap ? new int(*o.heap) : 0;
		return *this;
	}
	Tracked &operator=(const cxx14::tag<Tracked> &o)
	{
		++g_tag_assigns;
		v = o.get().v;
		delete heap;
		heap = o.get().heap;
		o.get().v = -1;
		o.get().heap = 0;
		return *this;
	}
	~Tracked()
	{
		++g_destroys;
		delete heap;
	}

	/* 类级 operator new/delete：真实记账“堆壳”分配/释放（rvalue 内部
	   placement-new 走 ::new，不经过这里）。 */
	static void *operator new(::std::size_t __n)
	{
		++g_heap_news;
		return ::operator new(__n);
	}
	static void operator delete(void *__p)
	{
		++g_heap_deletes;
		::operator delete(__p);
	}
};

/* 无 tag 移动入口的纯拷贝类型：载体走拷贝回退协议。 */
struct CopyOnly
{
	int v;

	explicit CopyOnly(int x) : v(x) {}
	CopyOnly(const CopyOnly &o) : v(o.v) { ++g_copies; }
	CopyOnly &operator=(const CopyOnly &o)
	{
		++g_copies_assign;
		v = o.v;
		return *this;
	}
};

} // namespace

TEST(MoveRvalue, HeapPointerConstructorStealsAndDeletesShell)
{
	reset_counters();
	Tracked *p = new Tracked(5);
	{
		cxx14::rvalue<Tracked> r(p);
		EXPECT_FALSE(r.empty());
		EXPECT_EQ(5, r.get().v);
		EXPECT_EQ(1, g_tag_moves); /* 窃取走 tag 移动构造 */
		EXPECT_EQ(5, *(r.get().heap));
		EXPECT_EQ(1, g_heap_news);   /* 堆壳在构造时释放 */
		EXPECT_EQ(1, g_heap_deletes);
	}

	/* 未消费：析构回收存储中的对象 -> 资源释放，不泄漏。
	   g_destroys=2：堆壳 delete（~Tracked 跑一次）+ 载体存储对象析构。 */
	EXPECT_EQ(2, g_destroys);
	EXPECT_EQ(1, g_heap_news);
	EXPECT_EQ(1, g_heap_deletes);
	EXPECT_EQ(0, g_copies);
	EXPECT_EQ(0, g_copies_assign);
}

TEST(MoveRvalue, NullPointerConstructorGivesEmptyCarrier)
{
	reset_counters();
	{
		cxx14::rvalue<Tracked> r(static_cast<Tracked *>(0));
		EXPECT_TRUE(r.empty());
		EXPECT_EQ(static_cast<Tracked *>(0), r.release());
		EXPECT_TRUE(r.empty());
	}
	EXPECT_EQ(0, g_destroys);
	EXPECT_EQ(0, g_tag_moves);

	/* 工厂形态：make_rvalue(0) 也是空载体。 */
	cxx14::rvalue<Tracked> r2 = cxx14::make_rvalue(static_cast<Tracked *>(0));
	EXPECT_TRUE(r2.empty());
}

TEST(MoveRvalue, LvalueConstructorSteals)
{
	reset_counters();
	Tracked src(9);
	{
		cxx14::rvalue<Tracked> r(src);
		EXPECT_FALSE(r.empty());
		EXPECT_EQ(9, r.get().v);
		EXPECT_EQ(-1, src.v);            /* 源进入“有效但内容未指定” */
		EXPECT_EQ(static_cast<int *>(0), src.heap);
		EXPECT_EQ(1, g_tag_moves);
	}
	/* 载体析构回收窃取来的对象。 */
	EXPECT_EQ(1, g_destroys);
	/* 源对象仍可析构/赋值（有效状态）。 */
	src.v = 3;
	EXPECT_EQ(3, src.v);
}

TEST(MoveRvalue, TagConstructorIsImplicitForCopyInitWrapping)
{
	reset_counters();
	Tracked src(4);
	{
		cxx14::rvalue<Tracked> w = cxx14::move(src); /* copy-init 存包装合法 */
		EXPECT_FALSE(w.empty());
		EXPECT_EQ(4, w.get().v);
		EXPECT_EQ(1, g_tag_moves);
	}
	EXPECT_EQ(1, g_destroys);
}

TEST(MoveRvalue, CopyIsTransfer)
{
	reset_counters();
	{
		cxx14::rvalue<Tracked> a(new Tracked(6));
		cxx14::rvalue<Tracked> b(a); /* 复制即转移 */
		EXPECT_TRUE(a.empty());
		EXPECT_FALSE(b.empty());
		EXPECT_EQ(6, b.get().v);
		EXPECT_EQ(2, g_tag_moves); /* a 构造窃取 1 + a->b 转移 1 */

		cxx14::rvalue<Tracked> c(static_cast<Tracked *>(0));
		c = b; /* 赋值同转移 */
		EXPECT_TRUE(b.empty());
		EXPECT_FALSE(c.empty());
		EXPECT_EQ(6, c.get().v);
		EXPECT_EQ(3, g_tag_moves); /* a 构造 1 + a->b + b->c 各 1 */
	}
	/* 堆壳删除 + 两次转移的源空壳析构 + 最终载体内容析构 = 4 次 destroy。 */
	EXPECT_EQ(4, g_destroys);
}

TEST(MoveRvalue, SelfAssignmentIsNoOp)
{
	reset_counters();
	{
		cxx14::rvalue<Tracked> a(new Tracked(8));
		cxx14::rvalue<Tracked> &ref = a;
		reset_counters(); /* 归零构造期计数，只测自赋值 */
		a = ref;
		EXPECT_FALSE(a.empty());
		EXPECT_EQ(8, a.get().v);
		EXPECT_EQ(0, g_tag_moves);
		EXPECT_EQ(0, g_destroys);
	}
	EXPECT_EQ(1, g_destroys);
}

TEST(MoveRvalue, AssignFromEmptyResetsTarget)
{
	reset_counters();
	{
		cxx14::rvalue<Tracked> a(new Tracked(2));
		cxx14::rvalue<Tracked> empty(static_cast<Tracked *>(0));
		reset_counters(); /* 归零构造期计数，只测赋值 */
		a = empty;
		EXPECT_TRUE(a.empty());
		EXPECT_EQ(1, g_destroys); /* 原持有对象被销毁 */
		EXPECT_EQ(0, g_tag_moves);
	}
}

TEST(MoveRvalue, ReleaseTransfersOwnershipToHeap)
{
	reset_counters();
	{
		cxx14::rvalue<Tracked> r(new Tracked(11));
		Tracked *p = r.release();
		EXPECT_TRUE(r.empty());
		EXPECT_TRUE(p != 0);
		EXPECT_EQ(11, p->v);
		EXPECT_EQ(2, g_tag_moves); /* 构造窃取 1 + 搬回堆 1 */
		EXPECT_EQ(2, g_destroys);  /* 堆壳 delete 1 + release 搬空后销毁就地对象 1 */
		delete p;
		EXPECT_EQ(3, g_destroys);
		EXPECT_EQ(static_cast<Tracked *>(0), r.release()); /* 空载体返回 0 */
	}
	EXPECT_EQ(3, g_destroys);
}

TEST(MoveRvalue, ConsumeByTagLeavesMovedFromShell)
{
	reset_counters();
	{
		cxx14::rvalue<Tracked> r(new Tracked(13));
		Tracked out(r); /* 载体派生自 tag<Tracked>，被 tag 移动构造消费 */
		EXPECT_EQ(13, out.v);
		EXPECT_EQ(13, *(out.heap));
		EXPECT_EQ(2, g_tag_moves); /* 构造窃取 1 + 借用消费 1 */
		/* 单次消费契约：载体仍持有被搬空的空壳。 */
		EXPECT_FALSE(r.empty());
		EXPECT_EQ(-1, r.get().v);
	}
	/* 空壳在载体析构时销毁；不泄漏、不双删。 */
	EXPECT_EQ(3, g_destroys); /* 堆壳 delete + out + 载体空壳 */
}

TEST(MoveRvalue, MakeRvalueFactories)
{
	/* make_rvalue(T*)：接管堆对象。 */
	reset_counters();
	{
		cxx14::rvalue<Tracked> r = cxx14::make_rvalue(new Tracked(1));
		EXPECT_EQ(1, r.get().v);
		EXPECT_EQ(1, g_tag_moves);
	}
	EXPECT_EQ(2, g_destroys); /* 堆壳 delete + 载体内容析构 */

	/* make_rvalue_copy(T&)：复制进载体，源不变。 */
	reset_counters();
	Tracked src(2);
	{
		cxx14::rvalue<Tracked> r = cxx14::make_rvalue_copy(src);
		EXPECT_EQ(2, r.get().v);
		EXPECT_EQ(2, src.v);
		EXPECT_EQ(1, g_copies);      /* 复制一份进堆壳 */
		EXPECT_EQ(1, g_tag_moves);   /* 再从堆壳窃取进载体 */
	}
	EXPECT_EQ(2, g_destroys); /* 堆壳 delete + 载体存储对象析构 */
	EXPECT_EQ(2, src.v);      /* 源完好 */
}

TEST(MoveRvalue, CopyConstructFromEmptyCarrier)
{
	reset_counters();
	cxx14::rvalue<Tracked> empty(static_cast<Tracked *>(0));
	cxx14::rvalue<Tracked> copy(empty); /* 从空载体复制：目标也是空载体 */
	EXPECT_TRUE(copy.empty());
	EXPECT_TRUE(empty.empty());
	EXPECT_EQ(0, g_tag_moves);
	EXPECT_EQ(0, g_destroys);
}

TEST(MoveRvalue, CopyOnlyTypeUsesCopyFallbackProtocol)
{
	/* 无 tag 移动入口的类型：steal 退化为拷贝（move_traits_base 默认协议）。 */
	reset_counters();
	CopyOnly src(21);
	{
		cxx14::rvalue<CopyOnly> r(src);
		EXPECT_EQ(21, r.get().v);
		EXPECT_EQ(21, src.v); /* 拷贝回退：源不被搬空 */
		EXPECT_EQ(1, g_copies);
	}
}

TEST(MoveRvalue, ChainTransferKeepsSingleOwner)
{
	reset_counters();
	{
		cxx14::rvalue<Tracked> a(new Tracked(31));
		cxx14::rvalue<Tracked> b(a);
		cxx14::rvalue<Tracked> c(b);
		EXPECT_TRUE(a.empty());
		EXPECT_TRUE(b.empty());
		EXPECT_FALSE(c.empty());
		EXPECT_EQ(31, c.get().v);
		/* 每次转移各自销毁源载体空壳：a、b 的壳析构不重复销毁对象。 */
	}
	EXPECT_EQ(4, g_destroys); /* 堆壳 + a/b 转移空壳 + c 内容 */
	EXPECT_EQ(1, g_heap_news);   /* 只有 b 构造时的堆壳 */
	EXPECT_EQ(1, g_heap_deletes); /* 壳已释放，无壳泄漏 */
}
