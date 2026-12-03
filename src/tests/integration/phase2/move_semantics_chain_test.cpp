/* ===========================================================================
 * Phase 2 集成测试 · 日常调用线 7：move 语义链
 *
 * 真实场景：资源转移流水线——vector 扩容对 move-only 元素零拷贝、载体
 * rvalue<T> 交付、tuple/unique_ptr 的移动、swap/exchange 组合。调用链跨
 * 5 个模块：
 *   move（move/rvalue/swap/exchange/move_if_noexcept/tag） + container（vector
 *   扩容/erase/swap） + smart_ptr（unique_ptr 转移） + tuple（move-only 元素
 *   的 tuple swap） + utility（pair/make_pair 移交）
 * 黑盒：只 include 伞头。
 * =========================================================================== */

#include <cxx14/cxx14.hpp>

#include <gtest/gtest.h>

namespace
{

int g_live = 0;
int g_copies = 0;
int g_tag_moves = 0;

struct MoveOnlyResource
{
	int id;
	int *payload;

	explicit MoveOnlyResource(int x) : id(x), payload(new int(x)) { ++g_live; }
	MoveOnlyResource(const cxx14::tag<MoveOnlyResource> &o)
		: id(o.get().id), payload(o.get().payload)
	{
		++g_live;
		++g_tag_moves;
		o.get().id = -1;
		o.get().payload = 0;
	}
	MoveOnlyResource &operator=(const cxx14::tag<MoveOnlyResource> &o)
	{
		++g_tag_moves;
		delete payload;
		id = o.get().id;
		payload = o.get().payload;
		o.get().id = -1;
		o.get().payload = 0;
		return *this;
	}
	~MoveOnlyResource()
	{
		--g_live;
		delete payload;
	}

private:
	MoveOnlyResource(const MoveOnlyResource &);
	MoveOnlyResource &operator=(const MoveOnlyResource &);
};

} // namespace

TEST(IntegrationMoveChain, VectorGrowthUsesMoveNoCopies)
{
	g_live = 0;
	g_copies = 0;
	g_tag_moves = 0;
	{
		cxx14::vector<MoveOnlyResource> resources;
		/* 反复扩容：元素重定位必须全部走 tag 移动，且不泄漏。 */
		for (int i = 0; i < 64; ++i)
		{
			MoveOnlyResource r(i);
			resources.push_back(cxx14::move(r));
		}
		EXPECT_EQ(64, g_live);
		EXPECT_EQ(0, g_copies);
		EXPECT_TRUE(g_tag_moves >= 63);
		EXPECT_EQ(64u, resources.size());

		/* 中间 erase：后续元素前移（移动赋值），id 顺序保持。 */
		resources.erase(resources.begin() + 10);
		EXPECT_EQ(63, g_live);
		EXPECT_EQ(11, resources[10].id); /* 原 11 前移 */
		EXPECT_EQ(63, resources[62].id);
	}
	EXPECT_EQ(0, g_live);
}

TEST(IntegrationMoveChain, RvalueCarrierDeliversIntoContainer)
{
	g_live = 0;
	g_tag_moves = 0;
	{
		cxx14::vector<MoveOnlyResource> resources;
		/* 载体 rvalue<T>：先存包装、再交付给容器（单次消费）。 */
		MoveOnlyResource seed(100);
		cxx14::rvalue<MoveOnlyResource> carrier(cxx14::move(seed));
		EXPECT_FALSE(carrier.empty());
		EXPECT_EQ(-1, seed.id); /* 构造即窃取 */

		resources.push_back(cxx14::move(carrier.get()));
		EXPECT_EQ(100, resources[0].id);
		EXPECT_EQ(1u, resources.size());

		/* 未消费载体析构回收（不泄漏），再用载体交付第二个元素。 */
		cxx14::rvalue<MoveOnlyResource> second(new MoveOnlyResource(200));
		resources.push_back(cxx14::move(second.get()));
		EXPECT_EQ(200, resources[1].id);
		EXPECT_EQ(2u, resources.size());
	}
	EXPECT_EQ(0, g_live);
}

TEST(IntegrationMoveChain, ExchangeAndSwapWithMoveOnly)
{
	/* exchange 的 tag 入口：旧值搬进载体、新值移动进对象（零拷贝）。 */
	{
		MoveOnlyResource current(1);
		MoveOnlyResource incoming(2);
		cxx14::rvalue<MoveOnlyResource> old =
			cxx14::exchange(current, cxx14::move(incoming));
		EXPECT_EQ(1, old.get().id);
		EXPECT_EQ(2, current.id);
		EXPECT_EQ(-1, incoming.id);
	}

	/* cxx14::swap + 载体：两个 unique_ptr 经 exchange 交换所有权。 */
	{
		cxx14::unique_ptr<int> a(new int(7));
		cxx14::unique_ptr<int> b(new int(8));
		cxx14::swap(a, b);
		EXPECT_EQ(8, *a);
		EXPECT_EQ(7, *b);

		cxx14::rvalue<cxx14::unique_ptr<int> > held =
			cxx14::exchange(a, cxx14::move(b));
		EXPECT_EQ(8, *held.get()); /* 旧值 a（swap 后为 8）搬进载体 */
		EXPECT_EQ(7, *a);          /* 新值 b（7）移动进 a */
		EXPECT_TRUE(b.get() == 0); /* b 被搬空 */
	}

	/* tuple<unique_ptr,int> 的 swap：tuple 模块的移动感知交换（跨 move/tuple）。 */
	{
		/* C++98 的转发构造入口：move-only 元素必须以 tag 载体显式移动
		   （直接传右值 unique_ptr 会落到 const& 拷贝重载 → 编译失败）。 */
		cxx14::unique_ptr<int> p1(new int(11));
		cxx14::unique_ptr<int> p2(new int(22));
		cxx14::tuple<cxx14::unique_ptr<int>, int> t1(cxx14::move(p1), 1);
		cxx14::tuple<cxx14::unique_ptr<int>, int> t2(cxx14::move(p2), 2);
		cxx14::swap(t1, t2);
		EXPECT_EQ(22, *cxx14::get<0>(t1));
		EXPECT_EQ(2, cxx14::get<1>(t1));
		EXPECT_EQ(11, *cxx14::get<0>(t2));
		EXPECT_EQ(1, cxx14::get<1>(t2));
	}
}

TEST(IntegrationMoveChain, VectorSwapAndMoveIfNoexceptRelocation)
{
	g_live = 0;
	g_copies = 0;
	{
		cxx14::vector<MoveOnlyResource> left;
		cxx14::vector<MoveOnlyResource> right;
		MoveOnlyResource a(1);
		MoveOnlyResource b(2);
		left.push_back(cxx14::move(a));
		right.push_back(cxx14::move(b));

		left.swap(right);
		EXPECT_EQ(2, left[0].id);
		EXPECT_EQ(1, right[0].id);

		/* 容器扩容统一走 move_if_noexcept 分派（tag 移动分支）。 */
		cxx14::vector<MoveOnlyResource> grown;
		for (int i = 0; i < 16; ++i)
		{
			MoveOnlyResource r(100 + i);
			grown.push_back(cxx14::move(r));
		}
		EXPECT_EQ(16u, grown.size());
		EXPECT_EQ(0, g_copies);
	}
	EXPECT_EQ(0, g_live);
}
