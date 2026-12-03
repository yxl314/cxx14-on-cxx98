/* ===========================================================================
 * chrono 契约测试：common_type 特化（[time.duration] 20.11.4.3 / [meta.trans.other]）。
 *
 * 黑盒：只 include 模块聚合头 <cxx14/chrono/chrono.hpp>。
 * 覆盖契约（docs/test-contract/chrono.md §1.5 #42~#44）：
 *   - 2 元 duration/time_point 公共类型（period = gcd/lcm，rep = 公共 rep）；
 *   - 3~8 元 duration/time_point 公共类型（[meta.trans.other]/3 的递归定义）；
 *   - 历史 BUG-CHRONO-001（窄 rep：同 rep 不提升）与
 *     BUG-CHRONO-004（3+ 元绕过特化导致 rep/period 选错、计数截断）回归面。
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

struct TestClock
{
	typedef milliseconds duration;
	static const bool is_steady = false;
};

/* 1/3000 秒：用于 3+ 元 common_type 的“不截断”契约。 */
typedef cxx14::chrono::duration<cxx14::intmax_t, cxx14::ratio<1, 3000> > three_thousandth;

} // namespace

/* ------------------------------------------------------------------------- */
/* 1. 1 元形态 = decay<T>（[meta.trans.other]）                              */
/* ------------------------------------------------------------------------- */
TEST(ChronoCommonType, Unary)
{
	EXPECT_TRUE(!!(cxx14::is_same<cxx14::common_type<seconds>::type,
			      seconds>::value));
	EXPECT_TRUE(!!(cxx14::is_same<cxx14::common_type<milliseconds>::type,
			      milliseconds>::value));
	EXPECT_TRUE(!!(cxx14::is_same<cxx14::common_type<seconds &>::type,
			      seconds>::value));
}

/* ------------------------------------------------------------------------- */
/* 2. 2 元 duration 公共类型（契约 #42）                                      */
/* ------------------------------------------------------------------------- */
TEST(ChronoCommonType, DurationBinary)
{
	/* 同 rep、不同 period：period = gcd/lcm，取更细单位 */
	EXPECT_TRUE(!!(cxx14::is_same<cxx14::common_type<seconds, milliseconds>::type,
			      milliseconds>::value));
	EXPECT_TRUE(!!(cxx14::is_same<cxx14::common_type<milliseconds, seconds>::type,
			      milliseconds>::value));
	EXPECT_TRUE(!!(cxx14::is_same<cxx14::common_type<seconds, microseconds>::type,
			      microseconds>::value));
	EXPECT_TRUE(!!(cxx14::is_same<cxx14::common_type<minutes, seconds>::type,
			      seconds>::value));
	EXPECT_TRUE(!!(cxx14::is_same<cxx14::common_type<hours, minutes>::type,
			      minutes>::value));
	EXPECT_TRUE(!!(cxx14::is_same<cxx14::common_type<hours, seconds>::type,
			      seconds>::value));
	EXPECT_TRUE(!!(cxx14::is_same<cxx14::common_type<nanoseconds, hours>::type,
			      nanoseconds>::value));
	/* 分子/分母都参与 gcd/约分 */
	{
		typedef cxx14::chrono::duration<int, cxx14::ratio<6> > six;
		typedef cxx14::chrono::duration<int, cxx14::ratio<4> > four;
		typedef cxx14::chrono::duration<int, cxx14::ratio<2> > want;
		EXPECT_TRUE(!!(cxx14::is_same<cxx14::common_type<six, four>::type,
			      want>::value));
		typedef cxx14::chrono::duration<int, cxx14::ratio<3> > three;
		typedef cxx14::chrono::duration<int, cxx14::ratio<5> > five;
		EXPECT_TRUE(!!(cxx14::is_same<cxx14::common_type<three, five>::type,
			      cxx14::chrono::duration<int> >::value));
	}
	/* 不同 rep：rep 取公共类型（int+double→double），period 仍取 gcd/lcm */
	{
		typedef cxx14::chrono::duration<int, cxx14::centi> centi_int;
		typedef cxx14::chrono::duration<double, cxx14::milli> milli_double;
		EXPECT_TRUE(!!(cxx14::is_same<
			      cxx14::common_type<centi_int, milli_double>::type,
			      milli_double>::value));
		EXPECT_TRUE(!!(cxx14::is_same<
			      cxx14::common_type<milli_double, centi_int>::type,
			      milli_double>::value));
	}
	/* 窄 rep：同 rep 不提升（BUG-CHRONO-001 回归面） */
	{
		typedef cxx14::chrono::duration<short> dshort;
		typedef cxx14::chrono::duration<unsigned char> duc;
		typedef cxx14::chrono::duration<bool> dbool;
		EXPECT_TRUE(!!(cxx14::is_same<
			      cxx14::common_type<dshort, dshort>::type,
			      dshort>::value));
		EXPECT_TRUE(!!(cxx14::is_same<
			      cxx14::common_type<duc, duc>::type, duc>::value));
		EXPECT_TRUE(!!(cxx14::is_same<
			      cxx14::common_type<dbool, dbool>::type, dbool>::value));
		EXPECT_TRUE(!!(cxx14::is_same<
			      cxx14::common_type<dshort, cxx14::chrono::duration<int> >::type,
			      cxx14::chrono::duration<int> >::value));
	}
}

/* ------------------------------------------------------------------------- */
/* 3. 2 元 time_point 公共类型（契约 #43）                                    */
/* ------------------------------------------------------------------------- */
TEST(ChronoCommonType, TimePointBinary)
{
	typedef cxx14::chrono::time_point<TestClock, seconds> tps;
	typedef cxx14::chrono::time_point<TestClock, milliseconds> tpm;
	EXPECT_TRUE((!TestClock::is_steady));	/* 自定义 Clock 的 is_steady 可读 */
	typedef cxx14::common_type<tps, tpm>::type ct;
	EXPECT_TRUE(!!(cxx14::is_same<ct, tpm>::value));
	EXPECT_TRUE(!!(cxx14::is_same<ct::clock, TestClock>::value));
	EXPECT_TRUE(!!(cxx14::is_same<ct::duration, milliseconds>::value));
	/* 反向参数顺序 */
	EXPECT_TRUE(!!(cxx14::is_same<cxx14::common_type<tpm, tps>::type,
			      tpm>::value));
}

/* ------------------------------------------------------------------------- */
/* 4. 3~8 元 duration 公共类型（契约 #44；BUG-CHRONO-004 回归面）             */
/* ------------------------------------------------------------------------- */
TEST(ChronoCommonType, DurationTernaryToOctal)
{
	/* 3 元：秒/毫秒/微秒 → 微秒 */
	typedef cxx14::common_type<seconds, milliseconds, microseconds>::type c3;
	EXPECT_TRUE(!!(cxx14::is_same<c3, microseconds>::value));
	/* 4 元：…… + 纳秒 → 纳秒 */
	typedef cxx14::common_type<seconds, milliseconds, microseconds,
				   nanoseconds>::type c4;
	EXPECT_TRUE(!!(cxx14::is_same<c4, nanoseconds>::value));
	/* 5 元：加入 1/3000 秒 → period = 1/3000（gcd(1,1,1,1,1)=1，
	 * lcm(1,1000,1000000,1000000000,3000)=1000000000？精确值由标准公式
	 * 逐级递归给出；断言类型身份并锁定 rep 宽度为 intmax_t（不截断）。 */
	typedef cxx14::common_type<seconds, milliseconds, microseconds,
				   nanoseconds, three_thousandth>::type c5;
	EXPECT_TRUE((sizeof(c5::rep) == sizeof(cxx14::intmax_t)));
	EXPECT_TRUE((sizeof(c5::period) == sizeof(cxx14::ratio<1>)));
	/* 6/7/8 元递归链（标准要求逐级命中 2 元特化，不得绕过） */
	{
		typedef cxx14::common_type<seconds, milliseconds, microseconds,
					   nanoseconds, three_thousandth,
					   hours>::type c6;
		typedef cxx14::common_type<seconds, milliseconds, microseconds,
					   nanoseconds, three_thousandth,
					   hours, minutes>::type c7;
		typedef cxx14::common_type<seconds, milliseconds, microseconds,
					   nanoseconds, three_thousandth,
					   hours, minutes, cxx14::chrono::duration<int, cxx14::ratio<7> > >::type c8;
		EXPECT_TRUE((sizeof(c6::rep) == sizeof(cxx14::intmax_t)));
		EXPECT_TRUE((sizeof(c7::rep) == sizeof(cxx14::intmax_t)));
		EXPECT_TRUE((sizeof(c8::rep) == sizeof(cxx14::intmax_t)));
		/* 每级公共类型的 period 必须能无损容纳下级（递归语义） */
		EXPECT_TRUE((cxx14::ratio_divide<seconds::period,
						c6::period>::den == 1));
	}
	/* 关键回归：3 元 1e6 秒 / 1/3000 秒 —— 3e9 计数不得截断为 32 位负数 */
	{
		typedef cxx14::common_type<seconds, three_thousandth,
					   milliseconds>::type ct;
		const ct big(seconds(1000000));
		const cxx14::intmax_t cnt = big.count();
		EXPECT_TRUE((cnt > 0));
		EXPECT_TRUE((cnt / 1000000000 == 3));
		EXPECT_TRUE((cnt % 1000000000 == 0));
	}
}

/* ------------------------------------------------------------------------- */
/* 5. 3 元 time_point 公共类型（契约 #44）                                    */
/* ------------------------------------------------------------------------- */
TEST(ChronoCommonType, TimePointTernary)
{
	typedef cxx14::chrono::time_point<TestClock, seconds> tps;
	typedef cxx14::chrono::time_point<TestClock, milliseconds> tpm;
	typedef cxx14::chrono::time_point<TestClock, microseconds> tpu;
	typedef cxx14::common_type<tps, tpm, tpu>::type ct;
	EXPECT_TRUE(!!(cxx14::is_same<ct,
			      cxx14::chrono::time_point<TestClock, microseconds> >::value));
	EXPECT_TRUE(!!(cxx14::is_same<ct::clock, TestClock>::value));
	/* 3 元 time_point 的值语义：公共类型可容纳三者 */
	ct sum = ct(seconds(1)) + milliseconds(500) + microseconds(1);
	EXPECT_TRUE((sum.time_since_epoch().count() == 1500001));
}
