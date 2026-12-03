/* ===========================================================================
 * chrono 契约测试：time_point（[time.point] 20.11.6）。
 *
 * 黑盒：只 include 模块聚合头 <cxx14/chrono/chrono.hpp>。
 * 覆盖契约（docs/test-contract/chrono.md §1.3 #26~#34）：
 *   clock/duration/rep/period 类型别名、三种构造、time_since_epoch、
 *   += -=、四种自由算术、六种比较、time_point_cast、min/max。
 * 时钟测试不依赖真实时间：这里全部用自定义 TestClock + duration 构造。
 * =========================================================================== */

#include <cxx14/chrono/chrono.hpp>

#include <gtest/gtest.h>

namespace
{

typedef cxx14::chrono::milliseconds milliseconds;
typedef cxx14::chrono::seconds seconds;
typedef cxx14::chrono::nanoseconds nanoseconds;

/* 自定义时钟：只要求公有 duration 成员（[time.clock.req]）。 */
struct TestClock
{
	typedef milliseconds duration;
	typedef duration::rep rep;
	typedef duration::period period;
	typedef cxx14::chrono::time_point<TestClock, duration> time_point;
	static const bool is_steady = false;
};

typedef cxx14::chrono::time_point<TestClock, milliseconds> tp_ms;
typedef cxx14::chrono::time_point<TestClock, seconds> tp_s;

} // namespace

/* ------------------------------------------------------------------------- */
/* 1. 类型别名（契约 #26）                                                    */
/* ------------------------------------------------------------------------- */
TEST(ChronoTimePoint, TypeAliases)
{
	EXPECT_TRUE(!!(cxx14::is_same<tp_ms::clock, TestClock>::value));
	EXPECT_TRUE((!TestClock::is_steady));	/* 自定义 Clock 的 is_steady 可读 */
	EXPECT_TRUE(!!(cxx14::is_same<tp_ms::duration, milliseconds>::value));
	EXPECT_TRUE(!!(cxx14::is_same<tp_ms::rep, milliseconds::rep>::value));
	EXPECT_TRUE(!!(cxx14::is_same<tp_ms::period, milliseconds::period>::value));
	EXPECT_TRUE(!!(cxx14::is_same<TestClock::time_point, tp_ms>::value));
	/* 默认 duration 参数 = Clock::duration */
	EXPECT_TRUE(!!(cxx14::is_same<
		       cxx14::chrono::time_point<TestClock>,
		       tp_ms>::value));
}

/* ------------------------------------------------------------------------- */
/* 2. 构造与观察（契约 #27~#29）                                              */
/* ------------------------------------------------------------------------- */
TEST(ChronoTimePoint, ConstructAndObserve)
{
	/* 默认构造 = epoch（duration::zero()） */
	EXPECT_TRUE((tp_ms().time_since_epoch().count() == 0));
	EXPECT_TRUE((tp_s().time_since_epoch().count() == 0));
	/* explicit duration 构造 */
	tp_ms tp(milliseconds(1000));
	EXPECT_TRUE((tp.time_since_epoch().count() == 1000));
	EXPECT_TRUE((tp_ms(seconds(2)).time_since_epoch().count() == 2000));
	/* 转换构造：duration 可隐式转换时才可隐式转换（毫秒→秒 不可逆，反向可） */
	tp_s tps(seconds(2));
	tp_ms tpm(tps);
	EXPECT_TRUE((tpm.time_since_epoch().count() == 2000));
	tp_ms tpm2 = tps;
	EXPECT_TRUE((tpm2 == tpm));
	/* time_since_epoch 返回 duration（可绑定 const duration&） */
	const tp_ms::duration &epoch = tp.time_since_epoch();
	EXPECT_TRUE((epoch.count() == 1000));
	/* 拷贝/赋值 */
	tp_ms cp(tp);
	EXPECT_TRUE((cp == tp));
	cp = tp_ms(milliseconds(5));
	EXPECT_TRUE((cp.time_since_epoch().count() == 5));
}

/* ------------------------------------------------------------------------- */
/* 3. 算术：+= -=、四种自由算符、tp-tp（契约 #30、#33）                       */
/* ------------------------------------------------------------------------- */
TEST(ChronoTimePoint, Arithmetic)
{
	tp_ms tp(milliseconds(1000));
	/* += / -= 就地修改 */
	tp += milliseconds(500);
	EXPECT_TRUE((tp.time_since_epoch().count() == 1500));
	tp -= milliseconds(300);
	EXPECT_TRUE((tp.time_since_epoch().count() == 1200));
	/* time_point + duration → time_point（公共 duration 类型） */
	tp_ms t1 = tp + milliseconds(100);
	EXPECT_TRUE((t1.time_since_epoch().count() == 1300));
	tp_ms t2 = tp + seconds(2);
	EXPECT_TRUE((t2.time_since_epoch().count() == 3200));
	EXPECT_TRUE((sizeof(tp + seconds(1)) == sizeof(tp_ms)));
	/* duration + time_point（另一种参数顺序，[time.point.arithmetic]） */
	tp_ms t3 = milliseconds(500) + tp;
	EXPECT_TRUE((t3.time_since_epoch().count() == 1700));
	EXPECT_TRUE((seconds(1) + tp).time_since_epoch().count() == 2200);
	/* time_point - duration */
	tp_ms t4 = tp - milliseconds(200);
	EXPECT_TRUE((t4.time_since_epoch().count() == 1000));
	/* time_point - time_point → duration（公共类型） */
	EXPECT_TRUE(((t1 - tp).count() == 100));
	EXPECT_TRUE((sizeof(t2 - tp) == sizeof(milliseconds)));
	EXPECT_TRUE(((tp_ms(milliseconds(3000)) - tp_ms(milliseconds(1000))).count()
		     == 2000));
	/* 零点参与 */
	EXPECT_TRUE(((tp_ms() + milliseconds(7)).time_since_epoch().count() == 7));
}

/* ------------------------------------------------------------------------- */
/* 4. 比较六种（契约 #34）                                                    */
/* ------------------------------------------------------------------------- */
TEST(ChronoTimePoint, Comparisons)
{
	tp_ms a(milliseconds(1000));
	tp_ms b(milliseconds(2000));
	tp_ms c(milliseconds(1000));
	EXPECT_TRUE((a == c));
	EXPECT_TRUE((a != b));
	EXPECT_TRUE((a < b));
	EXPECT_TRUE((b > a));
	EXPECT_TRUE((a <= c));
	EXPECT_TRUE((a <= b));
	EXPECT_TRUE((a >= c));
	EXPECT_TRUE((b >= a));
	EXPECT_TRUE((!(a < c)));
	/* 不同 duration 的 time_point 比较（转公共类型） */
	EXPECT_TRUE((tp_ms(milliseconds(2000)) == tp_s(seconds(2))));
	EXPECT_TRUE((tp_ms(milliseconds(1500)) > tp_s(seconds(1))));
	EXPECT_TRUE((tp_s(seconds(1)) < tp_ms(milliseconds(1500))));
}

/* ------------------------------------------------------------------------- */
/* 5. time_point_cast（契约 #32）                                             */
/* ------------------------------------------------------------------------- */
TEST(ChronoTimePoint, Cast)
{
	tp_ms tp(milliseconds(1500));
	/* 毫秒 → 秒：截断，结果类型是 time_point<TestClock, seconds> */
	{
		cxx14::chrono::time_point<TestClock, seconds> s =
		    cxx14::chrono::time_point_cast<seconds>(tp);
		EXPECT_TRUE((s.time_since_epoch().count() == 1));
		EXPECT_TRUE((sizeof(s) == sizeof(tp_s)));
	}
	/* 负值截断方向 */
	EXPECT_TRUE((cxx14::chrono::time_point_cast<seconds>(
			 tp_ms(milliseconds(-1500))).time_since_epoch().count()
		     == -1));
	EXPECT_TRUE((cxx14::chrono::time_point_cast<seconds>(
			 tp_ms(milliseconds(999))).time_since_epoch().count()
		     == 0));
	/* 同单位 cast = 恒等 */
	EXPECT_TRUE((cxx14::chrono::time_point_cast<milliseconds>(tp)
		     .time_since_epoch().count() == 1500));
	/* 细→粗/粗→细（秒→毫秒） */
	EXPECT_TRUE((cxx14::chrono::time_point_cast<milliseconds>(tp_s(seconds(2)))
		     .time_since_epoch().count() == 2000));
}

/* ------------------------------------------------------------------------- */
/* 6. special values（契约 #31）                                              */
/* ------------------------------------------------------------------------- */
TEST(ChronoTimePoint, SpecialValues)
{
	EXPECT_TRUE((tp_ms::max() > tp_ms::min()));
	EXPECT_TRUE((tp_ms::min().time_since_epoch().count()
		     == cxx14::chrono::duration_values<milliseconds::rep>::min()));
	EXPECT_TRUE((tp_ms::max().time_since_epoch().count()
		     == cxx14::chrono::duration_values<milliseconds::rep>::max()));
	EXPECT_TRUE((tp_s::max() > tp_s::min()));
	/* 标准 real time_point 类型也可用（clock 关联） */
	EXPECT_TRUE((cxx14::chrono::system_clock::time_point::max()
		     > cxx14::chrono::system_clock::time_point::min()));
	EXPECT_TRUE((cxx14::chrono::system_clock::time_point::min()
		     <= cxx14::chrono::system_clock::now()));
	EXPECT_TRUE((cxx14::chrono::system_clock::now()
		     <= cxx14::chrono::system_clock::time_point::max()));
}
