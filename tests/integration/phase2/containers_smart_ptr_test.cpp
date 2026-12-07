/* ===========================================================================
 * Phase 2 集成测试 · 日常调用线 1：容器 + 智能指针
 *
 * 真实场景：一个内存对象仓库——vector<unique_ptr> 排序/查找/erase、deque
 * 双端增删、map<string, shared_ptr> 生命周期与弱引用观察、allocator 手工
 * 管理。调用链跨 5 个模块：
 *   container（vector/deque/map/erase/sort 用迭代器） + smart_ptr（unique_ptr/
 *   shared_ptr/weak_ptr/make_shared） + memory（allocator/addressof） +
 *   algorithm（sort/find_if/for_each） + functional（比较/谓词函子 + mem_fn）
 * 黑盒：只 include 伞头。
 * =========================================================================== */

#include <cxx14/cxx14.hpp>

#include <gtest/gtest.h>

#include <string>

namespace
{

int g_live = 0;
int g_copies = 0;
int g_tag_moves = 0;

/* 资源型对象：计数生存/拷贝/移动，用于验证容器搬移不泄漏、不重复析构。 */
struct Tracked
{
	int v;

	explicit Tracked(int x) : v(x) { ++g_live; }
	Tracked(const Tracked &o) : v(o.v)
	{
		++g_live;
		++g_copies;
	}
	Tracked(const cxx14::tag<Tracked> &o) : v(o.get().v)
	{
		++g_live;
		++g_tag_moves;
		o.get().v = -1;
	}
	Tracked &operator=(const Tracked &o)
	{
		v = o.v;
		++g_copies;
		return *this;
	}
	Tracked &operator=(const cxx14::tag<Tracked> &o)
	{
		v = o.get().v;
		++g_tag_moves;
		o.get().v = -1;
		return *this;
	}
	~Tracked() { --g_live; }
};

struct IntPtrLess
{
	bool operator()(const cxx14::unique_ptr<int> &a, const cxx14::unique_ptr<int> &b) const
	{
		return *a < *b;
	}
};

struct SharedIntLess
{
	bool operator()(const cxx14::shared_ptr<int> &a, const cxx14::shared_ptr<int> &b) const
	{
		return *a < *b;
	}
};

struct IntPtrEquals
{
	int target;
	explicit IntPtrEquals(int t) : target(t) {}
	bool operator()(const cxx14::unique_ptr<int> &p) const { return *p == target; }
};

struct IntPtrSum
{
	long total;
	IntPtrSum() : total(0) {}
	void operator()(const cxx14::unique_ptr<int> &p) { total += *p; }
};

struct TrackedMoves
{
	int n;
	TrackedMoves() : n(0) {}
	void operator()(const Tracked &) { ++n; }
};

} // namespace

TEST(IntegrationContainersSmartPtr, VectorUniquePtrFindErase)
{
	cxx14::vector<cxx14::unique_ptr<int> > v;
	const int raw[] = {7, 2, 9, 4, 1, 6};
	for (int i = 0; i < 6; ++i)
	{
		cxx14::unique_ptr<int> p(new int(raw[i]));
		v.push_back(cxx14::move(p));
		EXPECT_TRUE(p.get() == 0); /* push_back(tag) 后源被搬空 */
	}
	ASSERT_EQ(6u, v.size());
	/* 注：unique_ptr 元素在 C++98 载体下是可移动但不可拷贝的；cxx14::sort 的
	   实现内部含 value_type 拷贝路径（见报告 Facade F1），因此本集成线对
	   unique_ptr 只做 find/erase 遍历，排序用可拷贝的 shared_ptr 容器另行覆盖。 */

	/* find_if + erase：删除值为 4 的元素，其余顺序/所有权保持。 */
	cxx14::vector<cxx14::unique_ptr<int> >::iterator it =
		cxx14::find_if(v.begin(), v.end(), IntPtrEquals(4));
	ASSERT_TRUE(it != v.end());
	EXPECT_EQ(4, **it);
	v.erase(it);
	EXPECT_EQ(5u, v.size());

	IntPtrSum sum = cxx14::for_each(v.begin(), v.end(), IntPtrSum());
	EXPECT_EQ(7 + 2 + 9 + 1 + 6, sum.total); /* 插入序，未排序 */

	/* 拷贝出首元素指针地址，clear 后所有权释放（无崩溃 + 计数归零）。 */
	int *first = v.front().get();
	EXPECT_TRUE(first != 0);
	v.clear();
	EXPECT_TRUE(v.empty());
}

TEST(IntegrationContainersSmartPtr, SortSharedPtrOwnersByValue)
{
	/* 日常线：shared_ptr 集合按所指值排序（可拷贝句柄，容器元素搬移安全）。 */
	cxx14::vector<cxx14::shared_ptr<int> > owners;
	const int raw[] = {5, 1, 4, 2, 3};
	cxx14::shared_ptr<int> keep;
	for (int i = 0; i < 5; ++i)
	{
		cxx14::shared_ptr<int> p(new int(raw[i]));
		if (i == 2)
		{
			keep = p;
		}
		owners.push_back(p);
	}
	cxx14::sort(owners.begin(), owners.end(), SharedIntLess());
	for (cxx14::vector<cxx14::shared_ptr<int> >::size_type i = 1; i < owners.size(); ++i)
	{
		EXPECT_LE(*owners[i - 1], *owners[i]);
	}
	EXPECT_EQ(1, owners.front().use_count());
	EXPECT_EQ(2, keep.use_count()); /* keep + owners 中的 shared_ptr 各一份 */
	EXPECT_EQ(4, *keep);
}

TEST(IntegrationContainersSmartPtr, VectorMoveOnlyLifetimeAcrossGrowth)
{
	g_live = 0;
	g_copies = 0;
	g_tag_moves = 0;
	{
		cxx14::vector<Tracked> v;
		/* 逐步 push_back 触发多次扩容：扩容搬移必须走 tag 移动（不拷贝），
		   且旧元素析构后 live 计数必须收敛。 */
		for (int i = 0; i < 32; ++i)
		{
			Tracked t(i);
			v.push_back(cxx14::move(t));
		}
		EXPECT_EQ(32, g_live);
		EXPECT_EQ(32u, v.size());
		EXPECT_EQ(0, g_copies);     /* 扩容重定位 0 拷贝 */
		EXPECT_TRUE(g_tag_moves >= 31); /* 至少 31 次搬移（增长重定位） */

		v.erase(v.begin() + 5);
		EXPECT_EQ(31, g_live);
		EXPECT_EQ(6, v[5].v); /* 原 v[6] 前移 */
	}
	EXPECT_EQ(0, g_live); /* 全部析构，无泄漏/无重复析构 */
}

TEST(IntegrationContainersSmartPtr, MapStringSharedPtrLifetime)
{
	g_live = 0;
	{
		typedef cxx14::map<std::string, cxx14::shared_ptr<Tracked> > Registry;
		Registry registry;
		cxx14::shared_ptr<Tracked> keep = cxx14::make_shared<Tracked>(42);
		EXPECT_EQ(1, keep.use_count());

		Registry::iterator it =
			registry.insert(cxx14::make_pair(std::string("alpha"), keep)).first;
		EXPECT_EQ("alpha", it->first);
		EXPECT_EQ(42, it->second->v);
		EXPECT_EQ(2, keep.use_count());

		registry[std::string("beta")] = keep;
		EXPECT_EQ(3, keep.use_count());
		EXPECT_EQ(1, g_live);

		cxx14::weak_ptr<Tracked> observer = keep;
		EXPECT_FALSE(observer.expired());
		registry.erase(std::string("alpha"));
		EXPECT_EQ(2, keep.use_count());

		registry.clear();
		EXPECT_EQ(1, keep.use_count());
		EXPECT_FALSE(observer.expired());
		keep.reset();
		EXPECT_TRUE(observer.expired());
		EXPECT_TRUE(observer.lock().get() == 0);
		EXPECT_EQ(0, g_live);
	}
	EXPECT_EQ(0, g_live);
}

TEST(IntegrationContainersSmartPtr, DequeUniquePtrAndAllocator)
{
	/* deque 双端增删 unique_ptr：所有权随容器移动。 */
	cxx14::deque<cxx14::unique_ptr<int> > dq;
	for (int i = 0; i < 4; ++i)
	{
		cxx14::unique_ptr<int> p(new int(i));
		if (i % 2 == 0)
		{
			dq.push_back(cxx14::move(p));
		}
		else
		{
			dq.push_front(cxx14::move(p));
		}
	}
	ASSERT_EQ(4u, dq.size());
	EXPECT_EQ(3, *dq.front()); /* push_front 的最后一个：i=3 */
	EXPECT_EQ(2, *dq.back());  /* push_back 的最后一个：i=2 */
	dq.pop_front();
	dq.pop_back();
	EXPECT_EQ(2u, dq.size());

	long sum = 0;
	for (cxx14::deque<cxx14::unique_ptr<int> >::iterator it = dq.begin(); it != dq.end(); ++it)
	{
		sum += **it;
	}
	EXPECT_EQ(0 + 1, sum);

	/* memory::allocator 手工管理 + addressof（绕过重载 operator& 的公开设施）。 */
	cxx14::allocator<Tracked> alloc;
	Tracked *p = alloc.allocate(2);
	EXPECT_TRUE(p != 0);
	alloc.construct(p, Tracked(11));
	alloc.construct(p + 1, Tracked(12));
	EXPECT_EQ(11, p[0].v);
	EXPECT_EQ(12, p[1].v);
	EXPECT_TRUE(cxx14::addressof(p[0]) == p);
	EXPECT_TRUE(cxx14::addressof(p[1]) == p + 1);
	alloc.destroy(p + 1);
	alloc.destroy(p);
	alloc.deallocate(p, 2);
}
