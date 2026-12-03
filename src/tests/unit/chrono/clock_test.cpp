/* ===========================================================================
 * chrono 契约测试：时钟（[time.clock] 20.11.7）。
 *
 * 黑盒：只 include 模块聚合头 <cxx14/chrono/chrono.hpp>。
 * 覆盖契约（docs/test-contract/chrono.md §1.4 #35~#38）：
 *   system_clock（类型面/is_steady/now/to_time_t/from_time_t）、
 *   steady_clock（类型面/is_steady/单调性，条件编译）、
 *   high_resolution_clock（允许为 system 或 steady 的实现定义别名）、
 *   is_steady 的 ODR 使用（取地址/绑定引用）。
 *
 * 不依赖真实时间：不断言绝对时刻，只做「同源往返误差上界」「同一进程内差值」
 * 「单调性」断言；跨机器/慢机器均不会 flaky。
 * =========================================================================== */

#include <cxx14/chrono/chrono.hpp>

#include <gtest/gtest.h>

#include <ctime>

namespace
{

typedef cxx14::chrono::nanoseconds nanoseconds;
typedef cxx14::chrono::microseconds microseconds;
typedef cxx14::chrono::milliseconds milliseconds;
typedef cxx14::chrono::seconds seconds;

} // namespace

/* ------------------------------------------------------------------------- */
/* 1. system_clock 类型面与 is_steady（契约 #35）                             */
/* ------------------------------------------------------------------------- */
TEST(ChronoClock, SystemClockTypeFace)
{
	EXPECT_TRUE(!!(cxx14::is_same<cxx14::chrono::system_clock::duration,
			      nanoseconds>::value));
	EXPECT_TRUE((sizeof(cxx14::chrono::system_clock::rep) == 8));
	EXPECT_TRUE(!!(cxx14::is_same<cxx14::chrono::system_clock::period,
			      nanoseconds::period>::value));
	EXPECT_TRUE(!!(!cxx14::chrono::system_clock::is_steady));
	EXPECT_TRUE((cxx14::chrono::system_clock::is_steady == false));
	/* time_point 关联：system_clock::time_point 是标准 time_point 实例 */
	EXPECT_TRUE(!!(cxx14::is_same<
		       cxx14::chrono::system_clock::time_point,
		       cxx14::chrono::time_point<
			   cxx14::chrono::system_clock,
			   nanoseconds> >::value));
	/* 时钟要求：now() 返回 time_point（[time.clock.req]） */
	cxx14::chrono::system_clock::time_point now =
	    cxx14::chrono::system_clock::now();
	EXPECT_TRUE((sizeof(now) == sizeof(cxx14::chrono::system_clock::time_point)));
}

/* ------------------------------------------------------------------------- */
/* 2. system_clock::now() 语义：不依赖绝对时刻的「合理墙钟」断言             */
/* ------------------------------------------------------------------------- */
TEST(ChronoClock, SystemClockNowSemantics)
{
	/* now() 必须可重复调用，且落在 time_point 的合法范围 [min, max] 内 */
	cxx14::chrono::system_clock::time_point t1 =
	    cxx14::chrono::system_clock::now();
	EXPECT_TRUE((t1 >= cxx14::chrono::system_clock::time_point::min()));
	EXPECT_TRUE((t1 <= cxx14::chrono::system_clock::time_point::max()));
	/* 同一线程连续两次 now() 的差值在一个宽松上界内（< 60s），且方向合理
	 * （system_clock 非单调，允许微小小负值；用 -1s 上界兜住极端调时） */
	cxx14::chrono::system_clock::time_point t2 =
	    cxx14::chrono::system_clock::now();
	const cxx14::intmax_t delta =
	    cxx14::chrono::duration_cast<seconds>(t2 - t1).count();
	EXPECT_TRUE((delta >= -1 && delta < 60));
	/* to_time_t(now) 与 C 库 time() 同源，误差须 <= 2 秒（不比较绝对值本身） */
	const std::time_t libc_now = std::time(0);
	const std::time_t conv_now = cxx14::chrono::system_clock::to_time_t(t1);
	const long diff = long(conv_now) - long(libc_now);
	EXPECT_TRUE((diff >= -2 && diff <= 2));
}

/* ------------------------------------------------------------------------- */
/* 3. to_time_t / from_time_t 往返（契约 #35：秒级截断，误差 <= 1s）          */
/* ------------------------------------------------------------------------- */
TEST(ChronoClock, TimeTConversion)
{
	cxx14::chrono::system_clock::time_point now =
	    cxx14::chrono::system_clock::now();
	std::time_t tt = cxx14::chrono::system_clock::to_time_t(now);
	cxx14::chrono::system_clock::time_point back =
	    cxx14::chrono::system_clock::from_time_t(tt);
	/* to_time_t 争议：标准要求向零截断/四舍五入皆可；往返误差上界 1 秒 */
	const cxx14::intmax_t gap =
	    cxx14::chrono::duration_cast<seconds>(back - now).count();
	EXPECT_TRUE((gap >= -1 && gap <= 1));
	/* 固定时间点往返（不依赖真实时间）：epoch 与整秒时刻精确往返 */
	const std::time_t epoch = 0;
	cxx14::chrono::system_clock::time_point tp0 =
	    cxx14::chrono::system_clock::from_time_t(epoch);
	EXPECT_TRUE((tp0.time_since_epoch().count() == 0));
	EXPECT_TRUE((cxx14::chrono::system_clock::to_time_t(tp0) == 0));
	const std::time_t some = 1234567890;
	cxx14::chrono::system_clock::time_point tp1 =
	    cxx14::chrono::system_clock::from_time_t(some);
	EXPECT_TRUE((cxx14::chrono::system_clock::to_time_t(tp1) == some));
	EXPECT_TRUE((tp1.time_since_epoch().count()
		     == cxx14::intmax_t(1234567890) * 1000000000));
	/* 负时间（1970 之前）也须可表示且往返一致（标准允许） */
	const std::time_t neg = static_cast<std::time_t>(-86400);
	cxx14::chrono::system_clock::time_point tpn =
	    cxx14::chrono::system_clock::from_time_t(neg);
	EXPECT_TRUE((cxx14::chrono::system_clock::to_time_t(tpn) == neg));
}

/* ------------------------------------------------------------------------- */
/* 4. steady_clock（契约 #36；条件提供：无单调时钟源平台不提供该类型）       */
/* ------------------------------------------------------------------------- */
#if CXX14_CHRONO_HAS_STEADY_CLOCK
TEST(ChronoClock, SteadyClockMonotonic)
{
	EXPECT_TRUE(!!(cxx14::is_same<cxx14::chrono::steady_clock::duration,
			      nanoseconds>::value));
	EXPECT_TRUE((sizeof(cxx14::chrono::steady_clock::rep) == 8));
	EXPECT_TRUE(!!(cxx14::chrono::steady_clock::is_steady));
	EXPECT_TRUE((cxx14::chrono::steady_clock::is_steady == true));
	/* 单调性：多采样不得倒退（同一进程、同一后端） */
	cxx14::chrono::steady_clock::time_point prev =
	    cxx14::chrono::steady_clock::now();
	bool monotonic = true;
	bool non_negative_delta = true;
	for (int i = 0; i < 2000; ++i)
	{
		cxx14::chrono::steady_clock::time_point cur =
		    cxx14::chrono::steady_clock::now();
		if (cur < prev)
			monotonic = false;
		if (cxx14::chrono::duration_cast<nanoseconds>(cur - prev)
			< nanoseconds(0))
			non_negative_delta = false;
		prev = cur;
	}
	EXPECT_TRUE((monotonic));
	EXPECT_TRUE((non_negative_delta));
	/* epoch 未指定：不比较绝对时刻；但同钟差值必须可参与单位换算 */
	{
		cxx14::chrono::steady_clock::time_point a =
		    cxx14::chrono::steady_clock::now();
		cxx14::chrono::steady_clock::time_point b = a;
		const milliseconds ms =
		    cxx14::chrono::duration_cast<milliseconds>(b - a);
		EXPECT_TRUE((ms.count() == 0));
		EXPECT_TRUE((b == a));
	}
	/* ODR 使用 is_steady（地址存在且值正确） */
	const bool *psteady = &cxx14::chrono::steady_clock::is_steady;
	EXPECT_TRUE((*psteady == true));
}
#endif

/* ------------------------------------------------------------------------- */
/* 5. high_resolution_clock（契约 #37：允许 system 或 steady 的实现定义别名） */
/* ------------------------------------------------------------------------- */
TEST(ChronoClock, HighResolutionClock)
{
	typedef cxx14::chrono::high_resolution_clock hires;
	/* 标准只要求“最短 tick 的时钟”；实现定义可为 system 或 steady */
	const bool is_system =
	    cxx14::is_same<hires, cxx14::chrono::system_clock>::value;
#if CXX14_CHRONO_HAS_STEADY_CLOCK
	const bool is_steady_clock =
	    cxx14::is_same<hires, cxx14::chrono::steady_clock>::value;
	EXPECT_TRUE((is_system || is_steady_clock));
#else
	EXPECT_TRUE((is_system));
#endif
	/* 无论别名指向哪个时钟，now() 都必须可用且返回 time_point */
	hires::time_point t = hires::now();
	EXPECT_TRUE((sizeof(t) == sizeof(hires::time_point)));
	EXPECT_TRUE((t >= hires::time_point::min()));
	EXPECT_TRUE((t <= hires::time_point::max()));
	/* is_steady 与所选时钟一致（B 类实现定义边界） */
	if (is_system)
		EXPECT_TRUE((hires::is_steady == cxx14::chrono::system_clock::is_steady));
#if CXX14_CHRONO_HAS_STEADY_CLOCK
	else
		EXPECT_TRUE((hires::is_steady
			     == cxx14::chrono::steady_clock::is_steady));
#endif
}

/* ------------------------------------------------------------------------- */
/* 6. system_clock 与 steady_clock 的组合使用（跨时钟不混算，只做换算链）    */
/* ------------------------------------------------------------------------- */
TEST(ChronoClock, CrossClockUsagePatterns)
{
	/* 标准用法：各自取 now()，各自算区间，再换算到同一单位比较耗时上界 */
	cxx14::chrono::system_clock::time_point w1 =
	    cxx14::chrono::system_clock::now();
	cxx14::chrono::system_clock::time_point w2 =
	    cxx14::chrono::system_clock::now();
	const microseconds wall = cxx14::chrono::duration_cast<microseconds>(w2 - w1);
	EXPECT_TRUE((wall.count() >= 0 || wall.count() >= -1000000));
#if CXX14_CHRONO_HAS_STEADY_CLOCK
	cxx14::chrono::steady_clock::time_point s1 =
	    cxx14::chrono::steady_clock::now();
	cxx14::chrono::steady_clock::time_point s2 =
	    cxx14::chrono::steady_clock::now();
	const microseconds mono = cxx14::chrono::duration_cast<microseconds>(s2 - s1);
	EXPECT_TRUE((mono.count() >= 0));
#endif
}
