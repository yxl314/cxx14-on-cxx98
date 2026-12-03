/* ===========================================================================
 * Phase 2 集成测试 · 日常调用线 4：chrono + 算法/容器
 *
 * 真实场景：事件时间线——duration_cast 换算、按 duration 排序、time_point
 * 作 map 键、steady_clock 单调性 + 给排序计时。调用链跨 4 个模块：
 *   chrono（duration/duration_cast/milliseconds/seconds/steady_clock/
 *   time_point） + algorithm（sort/find_if/upper_bound） + container（vector/map）
 *   + functional（比较/查询函子）
 * 黑盒：只 include 伞头。
 * =========================================================================== */

#include <cxx14/cxx14.hpp>

#include <gtest/gtest.h>

namespace
{

typedef cxx14::chrono::milliseconds Ms;
typedef cxx14::chrono::seconds Sec;
typedef cxx14::chrono::microseconds Us;

struct DurationLess
{
	bool operator()(Ms a, Ms b) const { return a.count() < b.count(); }
};

struct DurationAbove
{
	long limit;
	explicit DurationAbove(long l) : limit(l) {}
	bool operator()(Ms d) const { return d.count() > limit; }
};

} // namespace

TEST(IntegrationChronoAlgo, DurationArithmeticAndCasts)
{
	Ms ms(1500);
	Sec s = cxx14::chrono::duration_cast<Sec>(ms);
	EXPECT_EQ(1, s.count()); /* 截断 */

	Us us = cxx14::chrono::duration_cast<Us>(ms);
	EXPECT_EQ(1500000, us.count());

	Ms total = ms + Ms(500);
	EXPECT_EQ(2000, total.count());
	total -= Ms(250);
	EXPECT_EQ(1750, total.count());

	EXPECT_TRUE(ms > Sec(1));
	EXPECT_TRUE(ms >= Ms(1500));
	EXPECT_FALSE(ms < Sec(1));

	/* 秒 -> 毫秒（放大）与纳秒（截断）。 */
	Sec three(3);
	EXPECT_EQ(3000, cxx14::chrono::duration_cast<Ms>(three).count());
	Ms tiny(2);
	EXPECT_EQ(2000, cxx14::chrono::duration_cast<Us>(tiny).count());
}

TEST(IntegrationChronoAlgo, SortDurationsAndQuery)
{
	cxx14::vector<Ms> durs;
	durs.push_back(Ms(250));
	durs.push_back(Ms(1100));
	durs.push_back(Ms(30));
	durs.push_back(Ms(600));
	durs.push_back(Ms(90));

	cxx14::sort(durs.begin(), durs.end(), DurationLess());
	EXPECT_EQ(30, durs[0].count());
	EXPECT_EQ(90, durs[1].count());
	EXPECT_EQ(250, durs[2].count());
	EXPECT_EQ(600, durs[3].count());
	EXPECT_EQ(1100, durs[4].count());

	EXPECT_EQ(2u, cxx14::count_if(durs.begin(), durs.end(), DurationAbove(500)));
	EXPECT_EQ(600, cxx14::find_if(durs.begin(), durs.end(), DurationAbove(500))->count());

	Ms sum(0);
	for (cxx14::vector<Ms>::size_type i = 0; i < durs.size(); ++i)
	{
		sum += durs[i];
	}
	EXPECT_EQ(2070, sum.count());
	EXPECT_EQ(1130, cxx14::chrono::duration_cast<Ms>(durs[0] + durs[4]).count());
}

TEST(IntegrationChronoAlgo, SteadyClockMonotonicAndTimingSort)
{
	typedef cxx14::chrono::steady_clock Clock;
	Clock::time_point t0 = Clock::now();
	Clock::time_point t1 = Clock::now();
	Clock::time_point t2 = Clock::now();
	EXPECT_TRUE(t1 >= t0);
	EXPECT_TRUE(t2 >= t1);
	EXPECT_TRUE(t0 <= t2);
	EXPECT_TRUE(t2 - t0 >= Clock::duration::zero());

	/* 给排序计时（确定性数据，只断言时长为非负且排序正确）。 */
	cxx14::vector<int> v;
	for (int i = 0; i < 2048; ++i)
	{
		v.push_back((i * 37 + 11) % 101);
	}
	Clock::time_point start = Clock::now();
	cxx14::sort(v.begin(), v.end());
	Clock::time_point stop = Clock::now();
	cxx14::chrono::microseconds elapsed =
		cxx14::chrono::duration_cast<cxx14::chrono::microseconds>(stop - start);
	EXPECT_TRUE(elapsed.count() >= 0);
	for (cxx14::vector<int>::size_type i = 1; i < v.size(); ++i)
	{
		EXPECT_LE(v[i - 1], v[i]);
	}
}

TEST(IntegrationChronoAlgo, TimePointAsMapKey)
{
	typedef cxx14::chrono::steady_clock Clock;
	typedef Clock::time_point TimePoint;

	TimePoint base = Clock::now();
	cxx14::map<TimePoint, int> events;
	/* 乱序插入三个时刻。 */
	events[base + cxx14::chrono::seconds(3)] = 3;
	events[base + cxx14::chrono::seconds(1)] = 1;
	events[base + cxx14::chrono::seconds(2)] = 2;
	ASSERT_EQ(3u, events.size());

	/* map 顺序 = time_point 升序。 */
	cxx14::map<TimePoint, int>::iterator it = events.begin();
	EXPECT_EQ(1, it->second);
	++it;
	EXPECT_EQ(2, it->second);
	++it;
	EXPECT_EQ(3, it->second);
	EXPECT_TRUE(++it == events.end());

	/* 时间点检索（upper_bound：第一个严格大于 base+1s 的键）。 */
	cxx14::map<TimePoint, int>::iterator ub =
		events.upper_bound(base + cxx14::chrono::seconds(1));
	ASSERT_TRUE(ub != events.end());
	EXPECT_EQ(2, ub->second);

	cxx14::map<TimePoint, int>::iterator lb =
		events.lower_bound(base + cxx14::chrono::seconds(2));
	ASSERT_TRUE(lb != events.end());
	EXPECT_EQ(2, lb->second);

	/* 时长换算进容器键：base + 1000ms 与 base + 1s 相等。 */
	EXPECT_TRUE(base + cxx14::chrono::milliseconds(1000) == base + cxx14::chrono::seconds(1));
	EXPECT_EQ(1u, events.count(base + cxx14::chrono::milliseconds(1000)));
}
