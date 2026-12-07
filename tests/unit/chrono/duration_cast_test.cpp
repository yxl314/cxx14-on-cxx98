/* ===========================================================================
 * chrono 契约测试：duration_cast 与混合单位算术（[time.duration.cast]
 * 20.11.5.7、[time.duration.arithmetic] 20.11.5.3）。
 *
 * 黑盒：只 include 模块聚合头 <cxx14/chrono/chrono.hpp>。
 * 覆盖契约（docs/test-contract/chrono.md §1.2 #19、#21~#24）：
 *   - 6x6 标准单位换算表（含负值向零截断、精度上界断言）；
 *   - duration_cast 四路分派（num==1&&den==1 / 乘 / 除 / 通用）全覆盖；
 *   - 浮点 rep 的转换与目标；
 *   - duration/duration、duration/rep、rep*duration、% 两形态的返回类型/值。
 * =========================================================================== */

#include <cxx14/chrono/chrono.hpp>

#include <gtest/gtest.h>

namespace
{

typedef cxx14::chrono::nanoseconds nanoseconds;
typedef cxx14::chrono::microseconds microseconds;
typedef cxx14::chrono::milliseconds milliseconds;
typedef cxx14::chrono::seconds seconds;
typedef cxx14::chrono::minutes minutes;
typedef cxx14::chrono::hours hours;

/* 6x6 换算表：把 FROM 的 1 单位换算到 TO 后与期望值比较。
 * 用函数模板显式实例化，覆盖 __duration_cast_impl 的四条分派路径：
 *   (num==1,den==1) 同周期； (num==1,den!=1) 除； (!=1,den==1) 乘； 其余通用。 */
template<typename _From, typename _To>
cxx14::intmax_t
cast_one()
{
	return cxx14::intmax_t(cxx14::chrono::duration_cast<_To>(_From(1)).count());
}

} // namespace

/* ------------------------------------------------------------------------- */
/* 1. 标准单位 6x6 换算表（契约 #19）                                         */
/* ------------------------------------------------------------------------- */
TEST(ChronoDurationCast, StandardUnitMatrix)
{
	/* 行 nanoseconds：1ns = 0us = 0ms = 0s = 0min = 0h */
	EXPECT_TRUE((cast_one<nanoseconds, nanoseconds>() == 1));
	EXPECT_TRUE((cast_one<nanoseconds, microseconds>() == 0));
	EXPECT_TRUE((cast_one<nanoseconds, milliseconds>() == 0));
	EXPECT_TRUE((cast_one<nanoseconds, seconds>() == 0));
	EXPECT_TRUE((cast_one<nanoseconds, minutes>() == 0));
	EXPECT_TRUE((cast_one<nanoseconds, hours>() == 0));
	/* 行 microseconds：1us = 1000ns */
	EXPECT_TRUE((cast_one<microseconds, nanoseconds>() == 1000));
	EXPECT_TRUE((cast_one<microseconds, microseconds>() == 1));
	EXPECT_TRUE((cast_one<microseconds, milliseconds>() == 0));
	/* 行 milliseconds：1ms = 1e6 ns = 1e3 us = 0s */
	EXPECT_TRUE((cast_one<milliseconds, nanoseconds>() == 1000000));
	EXPECT_TRUE((cast_one<milliseconds, microseconds>() == 1000));
	EXPECT_TRUE((cast_one<milliseconds, milliseconds>() == 1));
	EXPECT_TRUE((cast_one<milliseconds, seconds>() == 0));
	/* 行 seconds：1s = 1e9ns = 1e6us = 1e3ms = 1min?→0 */
	EXPECT_TRUE((cast_one<seconds, nanoseconds>() == 1000000000));
	EXPECT_TRUE((cast_one<seconds, microseconds>() == 1000000));
	EXPECT_TRUE((cast_one<seconds, milliseconds>() == 1000));
	EXPECT_TRUE((cast_one<seconds, seconds>() == 1));
	EXPECT_TRUE((cast_one<seconds, minutes>() == 0));
	/* 行 minutes：1min = 60s = 60000ms */
	EXPECT_TRUE((cast_one<minutes, seconds>() == 60));
	EXPECT_TRUE((cast_one<minutes, milliseconds>() == 60000));
	EXPECT_TRUE((cast_one<minutes, hours>() == 0));
	/* 行 hours：1h = 60min = 3600s = 3.6e6ms */
	EXPECT_TRUE((cast_one<hours, minutes>() == 60));
	EXPECT_TRUE((cast_one<hours, seconds>() == 3600));
	EXPECT_TRUE((cast_one<hours, milliseconds>() == 3600000));
	EXPECT_TRUE((cast_one<hours, nanoseconds>()
		     == cxx14::intmax_t(3600) * cxx14::intmax_t(1000000000)));
}

/* ------------------------------------------------------------------------- */
/* 2. 截断方向：整数除法向零取整（C++14 [time.duration.cast]）               */
/* ------------------------------------------------------------------------- */
TEST(ChronoDurationCast, TruncationTowardZero)
{
	EXPECT_TRUE((cxx14::chrono::duration_cast<seconds>(milliseconds(1500))
		     .count() == 1));
	EXPECT_TRUE((cxx14::chrono::duration_cast<seconds>(milliseconds(-1500))
		     .count() == -1));
	EXPECT_TRUE((cxx14::chrono::duration_cast<seconds>(milliseconds(999))
		     .count() == 0));
	EXPECT_TRUE((cxx14::chrono::duration_cast<seconds>(milliseconds(-999))
		     .count() == 0));
	EXPECT_TRUE((cxx14::chrono::duration_cast<milliseconds>(seconds(-1))
		     .count() == -1000));
	EXPECT_TRUE((cxx14::chrono::duration_cast<microseconds>(nanoseconds(1999))
		     .count() == 1));
	EXPECT_TRUE((cxx14::chrono::duration_cast<microseconds>(nanoseconds(-1999))
		     .count() == -1));
	EXPECT_TRUE((cxx14::chrono::duration_cast<hours>(minutes(90)).count()
		     == 1));
	EXPECT_TRUE((cxx14::chrono::duration_cast<minutes>(hours(2)).count()
		     == 120));
	EXPECT_TRUE((cxx14::chrono::duration_cast<seconds>(nanoseconds(1234567890))
		     .count() == 1));
	/* 截断上界：|cast<seconds>(d).count()*1000 - d.count()| < 1000 */
	{
		const cxx14::intmax_t raw = 1234567;
		const cxx14::intmax_t got =
		    cxx14::chrono::duration_cast<seconds>(milliseconds(raw)).count();
		const cxx14::intmax_t err = raw - got * 1000;
		EXPECT_TRUE((err >= 0 && err < 1000));
	}
}

/* ------------------------------------------------------------------------- */
/* 3. 四路分派专项（实现内部分支覆盖，语义由标准公式定义）                    */
/* ------------------------------------------------------------------------- */
TEST(ChronoDurationCast, FourDispatchPaths)
{
	/* (num==1, den==1)：同 period，纯 rep 转换 */
	{
		typedef cxx14::chrono::duration<int, cxx14::milli> int_ms;
		typedef cxx14::chrono::duration<double, cxx14::milli> dbl_ms;
		EXPECT_TRUE((cxx14::chrono::duration_cast<dbl_ms>(int_ms(1500))
			     .count() == 1500.0));
		EXPECT_TRUE((cxx14::chrono::duration_cast<int_ms>(int_ms(1500))
			     .count() == 1500));
	}
	/* (num==1, den!=1)：除法路径（细→粗） */
	{
		EXPECT_TRUE((cxx14::chrono::duration_cast<seconds>(nanoseconds(999))
			     .count() == 0));
		EXPECT_TRUE((cxx14::chrono::duration_cast<nanoseconds>(seconds(2))
			     .count() == 2000000000));
	}
	/* (num!=1, den==1)：乘法路径（粗→细） */
	{
		EXPECT_TRUE((cxx14::chrono::duration_cast<milliseconds>(seconds(2))
			     .count() == 2000));
	}
	/* (num!=1, den!=1)：通用路径，两边都乘除 */
	{
		typedef cxx14::chrono::duration<cxx14::intmax_t, cxx14::ratio<1, 3> > third;
		typedef cxx14::chrono::duration<cxx14::intmax_t, cxx14::ratio<1, 7> > seventh;
		/* 1/3 单位 → 1/7 单位：count*7/3 */
		EXPECT_TRUE((cxx14::chrono::duration_cast<seventh>(third(3))
			     .count() == 7));
		EXPECT_TRUE((cxx14::chrono::duration_cast<third>(seventh(7))
			     .count() == 3));
		EXPECT_TRUE((cxx14::chrono::duration_cast<seventh>(third(1))
			     .count() == 2));
		EXPECT_TRUE((cxx14::chrono::duration_cast<third>(seventh(1))
			     .count() == 0));
	}
}

/* ------------------------------------------------------------------------- */
/* 4. 浮点 rep 的转换（契约 #19）                                             */
/* ------------------------------------------------------------------------- */
TEST(ChronoDurationCast, FloatingRep)
{
	EXPECT_TRUE((cxx14::chrono::duration_cast<seconds>(
			 cxx14::chrono::duration<double, cxx14::milli>(1500.0))
		     .count() == 1));
	EXPECT_TRUE((cxx14::chrono::duration_cast<seconds>(
			 cxx14::chrono::duration<double, cxx14::milli>(-1500.0))
		     .count() == -1));
	EXPECT_TRUE((cxx14::chrono::duration_cast<cxx14::chrono::duration<double> >(
			 milliseconds(2500)).count() == 2.5));
	/* 浮点目标 rep 精度保留 */
	{
		cxx14::chrono::duration<double> d =
		    cxx14::chrono::duration_cast<cxx14::chrono::duration<double> >(
			cxx14::chrono::duration<double, cxx14::micro>(1234567.0));
		EXPECT_TRUE((d.count() > 1.2345 && d.count() < 1.2346));
	}
	/* 浮点→整型 cast 截断（向零） */
	{
		typedef cxx14::chrono::duration<double, cxx14::milli> dms;
		EXPECT_TRUE((cxx14::chrono::duration_cast<seconds>(dms(999.9))
			     .count() == 0));
		EXPECT_TRUE((cxx14::chrono::duration_cast<seconds>(dms(-999.9))
			     .count() == 0));
		EXPECT_TRUE((cxx14::chrono::duration_cast<seconds>(dms(1999.9))
			     .count() == 1));
	}
}

/* ------------------------------------------------------------------------- */
/* 5. 混合单位算术与除法/取模（契约 #21~#24）                                 */
/* ------------------------------------------------------------------------- */
TEST(ChronoDurationCast, MixedArithmetic)
{
	/* + 的结果是公共类型（更细单位），不丢精度 */
	EXPECT_TRUE((seconds(1) + milliseconds(500)).count() == 1500);
	EXPECT_TRUE((milliseconds(1500)) - seconds(1) == milliseconds(500));
	EXPECT_TRUE((minutes(2) - seconds(30)).count() == 90);
	EXPECT_TRUE((hours(1) + minutes(30)).count() == 90);
	EXPECT_TRUE((milliseconds(1) + nanoseconds(1000)).count() == 1001000);
	/* duration / duration：公共 rep 的商 */
	EXPECT_TRUE((seconds(3) / milliseconds(1500)) == 2);
	EXPECT_TRUE((minutes(2) / seconds(30)) == 4);
	EXPECT_TRUE((hours(1) / minutes(7)) == 8);
	/* duration / rep */
	EXPECT_TRUE((seconds(5) / 2).count() == 2);
	EXPECT_TRUE((milliseconds(1500) / 4).count() == 375);
	/* rep * duration / duration * rep */
	EXPECT_TRUE(((3 * seconds(2)).count() == 6));
	EXPECT_TRUE(((seconds(2) * 3).count() == 6));
	EXPECT_TRUE((2.5 * seconds(2)).count() == 5.0);
	/* duration % duration */
	EXPECT_TRUE((seconds(7) % seconds(3)).count() == 1);
	EXPECT_TRUE((milliseconds(1500) % seconds(1)).count() == 500);
	EXPECT_TRUE((seconds(-7) % seconds(3)).count() == -1);
	/* duration % rep */
	EXPECT_TRUE((seconds(7) % 3).count() == 1);
}

/* ------------------------------------------------------------------------- */
/* 6. 特殊值在 cast 中的稳定性（max/min 同单位往返）                          */
/* ------------------------------------------------------------------------- */
TEST(ChronoDurationCast, SpecialValuesRoundTrip)
{
	/* 同单位/同 rep 的 cast 是恒等（num==1,den==1 路径），max/min 不变 */
	EXPECT_TRUE((cxx14::chrono::duration_cast<seconds>(seconds::max()).count()
		     == seconds::max().count()));
	EXPECT_TRUE((cxx14::chrono::duration_cast<seconds>(seconds::min()).count()
		     == seconds::min().count()));
	/* 粗→细乘 1000：max 溢出是标准未定义行为，不做断言；只测小值 */
	EXPECT_TRUE((cxx14::chrono::duration_cast<milliseconds>(seconds(3)).count()
		     == 3000));
	/* duration_cast 的目标类型可作模板参数（type 面） */
	EXPECT_TRUE((sizeof(cxx14::chrono::duration_cast<milliseconds>(
			  seconds(1))) == sizeof(milliseconds)));
}
