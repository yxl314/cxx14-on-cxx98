/* ===========================================================================
 * chrono 模块双标准 oracle 差分：contract 主表（C++98 侧）。
 *
 * 黑盒：只 include 模块聚合头 <cxx14/chrono/chrono.hpp> 与 oracle 目录资产。
 * 参考侧 oracle/oracle_contract_stdref.cpp 用 C++14 std::chrono/std::ratio
 * 求同一张用例表，本 TU 用 C++98 编译、运行期逐项比对（名 + 值）。
 * 覆盖契约（docs/test-contract/chrono.md §2 组 1）：
 *   ratio 归一化/SI/比较/四则/大整数边界、duration 构造/cast 截断/算术/窄 rep、
 *   2~5 元 common_type（含 3+ 元不截断）、time_point 算术/比较/cast、时钟类型面。
 * 历史逃逸回归：BUG-CHRONO-001（窄 rep 类型未按标准推导）、
 *               BUG-CHRONO-004（3+ 元 common_type 绕过特化导致计数截断）。
 * =========================================================================== */

#include <cxx14/chrono/chrono.hpp>

#include <gtest/gtest.h>

#include "chrono_cases.hpp"

namespace
{

typedef cxx14::chrono::nanoseconds nanoseconds;
typedef cxx14::chrono::microseconds microseconds;
typedef cxx14::chrono::milliseconds milliseconds;
typedef cxx14::chrono::seconds seconds;
typedef cxx14::chrono::minutes minutes;
typedef cxx14::chrono::hours hours;
typedef cxx14::chrono::duration<cxx14::intmax_t, cxx14::ratio<1, 3000> > three_thousandth;
typedef cxx14::chrono::duration<short> dshort;
typedef cxx14::chrono::duration<unsigned char> duc;
typedef cxx14::chrono::duration<bool> dbool;

struct CxxTestClock
{
	typedef milliseconds duration;
	static const bool is_steady = false;
};

typedef cxx14::chrono::time_point<CxxTestClock, milliseconds> tp_ms;
typedef cxx14::chrono::time_point<CxxTestClock, seconds> tp_s;
typedef cxx14::chrono::time_point<CxxTestClock, microseconds> tp_us;

const cxx14::intmax_t k_intmax =
    cxx14::intmax_t((~cxx14::uintmax_t(0)) >> 1);
const cxx14::intmax_t k_near_max = k_intmax - 1;

} // namespace

/* cxx14 侧同一张用例名表（名字/顺序与 oracle_contract_stdref.cpp 逐项一致）。 */
static const CHRONO_CASE_ENTRY cxx_cases[] = {
	/* ---- ratio：归一化/符号/type ---- */
	CHRONO_CASE_TABLE_ENTRY(ratio_7_neg21_num, (cxx14::ratio<7, -21>::num))
	CHRONO_CASE_TABLE_ENTRY(ratio_7_neg21_den, (cxx14::ratio<7, -21>::den))
	CHRONO_CASE_TABLE_ENTRY(ratio_4_8_num, (cxx14::ratio<4, 8>::num))
	CHRONO_CASE_TABLE_ENTRY(ratio_4_8_den, (cxx14::ratio<4, 8>::den))
	CHRONO_CASE_TABLE_ENTRY(ratio_negneg_num, (cxx14::ratio<-4, -8>::num))
	CHRONO_CASE_TABLE_ENTRY(ratio_negneg_den, (cxx14::ratio<-4, -8>::den))
	CHRONO_CASE_TABLE_ENTRY(ratio_zero_num, (cxx14::ratio<0, 5>::num))
	CHRONO_CASE_TABLE_ENTRY(ratio_zero_den, (cxx14::ratio<0, 5>::den))
	CHRONO_CASE_TABLE_ENTRY(ratio_100_250_num, (cxx14::ratio<100, 250>::num))
	CHRONO_CASE_TABLE_ENTRY(ratio_100_250_den, (cxx14::ratio<100, 250>::den))
	CHRONO_CASE_TABLE_ENTRY(ratio_type_identity, ((cxx14::is_same<cxx14::ratio<4, 8>::type, cxx14::ratio<1, 2> >::value)))
	/* ---- ratio：比较 ---- */
	CHRONO_CASE_TABLE_ENTRY(ratio_eq, (cxx14::ratio_equal<cxx14::ratio<1, 2>,
	    cxx14::ratio<2, 4> >::value))
	CHRONO_CASE_TABLE_ENTRY(ratio_ne, (cxx14::ratio_not_equal<cxx14::ratio<1, 2>,
	    cxx14::ratio<1, 3> >::value))
	CHRONO_CASE_TABLE_ENTRY(ratio_lt, (cxx14::ratio_less<cxx14::ratio<1, 3>,
	    cxx14::ratio<2, 3> >::value))
	CHRONO_CASE_TABLE_ENTRY(ratio_lt_neg, (cxx14::ratio_less<cxx14::ratio<-3, 2>,
	    cxx14::ratio<-1, 2> >::value))
	CHRONO_CASE_TABLE_ENTRY(ratio_lt_zero, (cxx14::ratio_less<cxx14::ratio<-1, 2>,
	    cxx14::ratio<0> >::value))
	CHRONO_CASE_TABLE_ENTRY(ratio_le, (cxx14::ratio_less_equal<cxx14::ratio<1, 2>,
	    cxx14::ratio<2, 4> >::value))
	CHRONO_CASE_TABLE_ENTRY(ratio_gt, (cxx14::ratio_greater<cxx14::ratio<3, 4>,
	    cxx14::ratio<1, 4> >::value))
	CHRONO_CASE_TABLE_ENTRY(ratio_ge, (cxx14::ratio_greater_equal<cxx14::ratio<3, 4>,
	    cxx14::ratio<1, 2> >::value))
	CHRONO_CASE_TABLE_ENTRY(ratio_lt_big, (cxx14::ratio_less<cxx14::ratio<k_near_max, 5>,
			      cxx14::ratio<k_intmax, 5> >::value))
	/* ---- ratio：四则 ---- */
	CHRONO_CASE_TABLE_ENTRY(ratio_add_num, (cxx14::ratio_add<cxx14::ratio<1, 3>,
	    cxx14::ratio<1, 6> >::num))
	CHRONO_CASE_TABLE_ENTRY(ratio_add_den, (cxx14::ratio_add<cxx14::ratio<1, 3>,
	    cxx14::ratio<1, 6> >::den))
	CHRONO_CASE_TABLE_ENTRY(ratio_add_neg_num, (cxx14::ratio_add<cxx14::ratio<-1, 3>,
	    cxx14::ratio<-1, 6> >::num))
	CHRONO_CASE_TABLE_ENTRY(ratio_add_neg_den, (cxx14::ratio_add<cxx14::ratio<-1, 3>,
	    cxx14::ratio<-1, 6> >::den))
	CHRONO_CASE_TABLE_ENTRY(ratio_sub_num, (cxx14::ratio_subtract<cxx14::ratio<1, 2>,
	    cxx14::ratio<1, 3> >::num))
	CHRONO_CASE_TABLE_ENTRY(ratio_sub_den, (cxx14::ratio_subtract<cxx14::ratio<1, 2>,
	    cxx14::ratio<1, 3> >::den))
	CHRONO_CASE_TABLE_ENTRY(ratio_sub_zero_num, (cxx14::ratio_subtract<cxx14::ratio<1, 2>, cxx14::ratio<1, 2> >::num))
	CHRONO_CASE_TABLE_ENTRY(ratio_mul_num, (cxx14::ratio_multiply<cxx14::ratio<2, 3>,
	    cxx14::ratio<3, 4> >::num))
	CHRONO_CASE_TABLE_ENTRY(ratio_mul_den, (cxx14::ratio_multiply<cxx14::ratio<2, 3>,
	    cxx14::ratio<3, 4> >::den))
	CHRONO_CASE_TABLE_ENTRY(ratio_mul_neg_num, (cxx14::ratio_multiply<cxx14::ratio<-2, 3>, cxx14::ratio<3, 4> >::num))
	CHRONO_CASE_TABLE_ENTRY(ratio_div_num, (cxx14::ratio_divide<cxx14::ratio<1, 2>,
	    cxx14::ratio<1, 4> >::num))
	CHRONO_CASE_TABLE_ENTRY(ratio_div_den, (cxx14::ratio_divide<cxx14::ratio<1, 2>,
	    cxx14::ratio<1, 4> >::den))
	CHRONO_CASE_TABLE_ENTRY(ratio_add_type_identity, (cxx14::is_same<cxx14::ratio_add<cxx14::ratio<1, 3>,
					   cxx14::ratio<1, 6> >::type,
			   cxx14::ratio<1, 2> >::value))
	CHRONO_CASE_TABLE_ENTRY(ratio_mul_type_identity, (cxx14::is_same<cxx14::ratio_multiply<cxx14::ratio<2, 3>,
						cxx14::ratio<3, 4> >::type,
			   cxx14::ratio<1, 2> >::value))
	/* ---- ratio：大整数路径 ---- */
	CHRONO_CASE_TABLE_ENTRY(ratio_add_big1_num_is_max, ((cxx14::ratio_add<cxx14::ratio<k_intmax, 1>,
			      cxx14::ratio<-k_intmax, 2> >::num == k_intmax)))
	CHRONO_CASE_TABLE_ENTRY(ratio_add_big1_den, (cxx14::ratio_add<cxx14::ratio<k_intmax, 1>,
			     cxx14::ratio<-k_intmax, 2> >::den))
	CHRONO_CASE_TABLE_ENTRY(ratio_add_big2_num_is_max, ((cxx14::ratio_add<cxx14::ratio<k_intmax, 2>,
			      cxx14::ratio<k_intmax, 2> >::num == k_intmax)))
	CHRONO_CASE_TABLE_ENTRY(ratio_sub_big_num_is_max, ((cxx14::ratio_subtract<cxx14::ratio<k_intmax, 2>,
				   cxx14::ratio<k_intmax, 3> >::num == k_intmax)))
	CHRONO_CASE_TABLE_ENTRY(ratio_sub_big_den, (cxx14::ratio_subtract<cxx14::ratio<k_intmax, 2>,
				  cxx14::ratio<k_intmax, 3> >::den))
	CHRONO_CASE_TABLE_ENTRY(ratio_add_big_neg_num_is_min, ((cxx14::ratio_add<cxx14::ratio<-k_intmax, 2>,
			      cxx14::ratio<-k_intmax, 2> >::num == -k_intmax)))
	/* ---- SI 前缀 ---- */
	CHRONO_CASE_TABLE_ENTRY(si_nano_den, (cxx14::nano::den))
	CHRONO_CASE_TABLE_ENTRY(si_micro_den, (cxx14::micro::den))
	CHRONO_CASE_TABLE_ENTRY(si_milli_den, (cxx14::milli::den))
	CHRONO_CASE_TABLE_ENTRY(si_centi_den, (cxx14::centi::den))
	CHRONO_CASE_TABLE_ENTRY(si_deci_den, (cxx14::deci::den))
	CHRONO_CASE_TABLE_ENTRY(si_deca_num, (cxx14::deca::num))
	CHRONO_CASE_TABLE_ENTRY(si_hecto_num, (cxx14::hecto::num))
	CHRONO_CASE_TABLE_ENTRY(si_kilo_num, (cxx14::kilo::num))
	CHRONO_CASE_TABLE_ENTRY(si_mega_num, (cxx14::mega::num))
	CHRONO_CASE_TABLE_ENTRY(si_giga_num, (cxx14::giga::num))
	CHRONO_CASE_TABLE_ENTRY(si_tera_rel_num, (cxx14::ratio_divide<cxx14::tera, cxx14::giga>::num))
	CHRONO_CASE_TABLE_ENTRY(si_peta_rel_num, (cxx14::ratio_divide<cxx14::peta, cxx14::tera>::num))
	CHRONO_CASE_TABLE_ENTRY(si_exa_rel_num, (cxx14::ratio_divide<cxx14::exa, cxx14::peta>::num))
	CHRONO_CASE_TABLE_ENTRY(si_atto_rel_den, (cxx14::ratio_divide<cxx14::atto, cxx14::femto>::den))
	CHRONO_CASE_TABLE_ENTRY(si_femto_rel_den, (cxx14::ratio_divide<cxx14::femto, cxx14::pico>::den))
	/* ---- duration：构造/观察/转换 ---- */
	CHRONO_CASE_TABLE_ENTRY(dur_count, (seconds(3).count()))
	CHRONO_CASE_TABLE_ENTRY(dur_neg_count, (seconds(-3).count()))
	CHRONO_CASE_TABLE_ENTRY(dur_default_count, (seconds().count()))
	CHRONO_CASE_TABLE_ENTRY(dur_implicit_ms_from_s, (milliseconds(seconds(2)).count()))
	CHRONO_CASE_TABLE_ENTRY(dur_float_conv, ((int)(cxx14::chrono::duration<double>(milliseconds(500)).count() * 10)))
	CHRONO_CASE_TABLE_ENTRY(dur_us_count, (microseconds(1500).count()))
	/* ---- duration_cast ---- */
	CHRONO_CASE_TABLE_ENTRY(dur_cast_ms_to_s, (cxx14::chrono::duration_cast<seconds>(milliseconds(1500)).count()))
	CHRONO_CASE_TABLE_ENTRY(dur_cast_neg, (cxx14::chrono::duration_cast<seconds>(milliseconds(-1500)).count()))
	CHRONO_CASE_TABLE_ENTRY(dur_cast_999, (cxx14::chrono::duration_cast<seconds>(milliseconds(999)).count()))
	CHRONO_CASE_TABLE_ENTRY(dur_cast_1999ns, (cxx14::chrono::duration_cast<microseconds>(nanoseconds(1999)).count()))
	CHRONO_CASE_TABLE_ENTRY(dur_cast_hours, (cxx14::chrono::duration_cast<hours>(minutes(90)).count()))
	CHRONO_CASE_TABLE_ENTRY(dur_cast_minutes, (cxx14::chrono::duration_cast<minutes>(hours(2)).count()))
	CHRONO_CASE_TABLE_ENTRY(dur_cast_big_ns, (cxx14::chrono::duration_cast<nanoseconds>(cxx14::chrono::duration<
		cxx14::intmax_t, cxx14::ratio<1, 3000> >(1)).count()))
	CHRONO_CASE_TABLE_ENTRY(dur_cast_float, (cxx14::chrono::duration_cast<seconds>(
		cxx14::chrono::duration<double, cxx14::milli>(1500.0)).count()))
	CHRONO_CASE_TABLE_ENTRY(dur_cast_to_double, ((int)(cxx14::chrono::duration_cast<cxx14::chrono::duration<double> >(
		      milliseconds(2500)).count() * 10)))
	/* ---- duration：算术/比较 ---- */
	CHRONO_CASE_TABLE_ENTRY(dur_add, ((seconds(1) + milliseconds(500)).count()))
	CHRONO_CASE_TABLE_ENTRY(dur_sub, ((minutes(2) - seconds(30)).count()))
	CHRONO_CASE_TABLE_ENTRY(dur_mul_scalar, ((seconds(3) * 4).count()))
	CHRONO_CASE_TABLE_ENTRY(dur_mul_scalar_rev, ((4 * seconds(3)).count()))
	CHRONO_CASE_TABLE_ENTRY(dur_div_rep, ((seconds(5) / 2).count()))
	CHRONO_CASE_TABLE_ENTRY(dur_div_dur, (seconds(3) / milliseconds(1500)))
	CHRONO_CASE_TABLE_ENTRY(dur_mod_dur, ((seconds(7) % seconds(3)).count()))
	CHRONO_CASE_TABLE_ENTRY(dur_mod_neg, ((seconds(-7) % seconds(3)).count()))
	CHRONO_CASE_TABLE_ENTRY(dur_cmp_eq, (seconds(1) == milliseconds(1000)))
	CHRONO_CASE_TABLE_ENTRY(dur_cmp_lt, (seconds(1) < milliseconds(1500)))
	CHRONO_CASE_TABLE_ENTRY(dur_cmp_neg, (seconds(-1) < milliseconds(0)))
	CHRONO_CASE_TABLE_ENTRY(dur_cmp_float, (cxx14::chrono::duration<double>(1.5) == milliseconds(1500)))
	/* ---- duration：特殊值/定额/窄 rep ---- */
	CHRONO_CASE_TABLE_ENTRY(dur_zero, (seconds::zero().count()))
	CHRONO_CASE_TABLE_ENTRY(dur_max_is_imax, ((seconds::max().count() == k_intmax)))
	CHRONO_CASE_TABLE_ENTRY(dur_min_is_lowest, ((seconds::min().count() == -k_intmax - 1)))
	CHRONO_CASE_TABLE_ENTRY(dur_values_max, ((cxx14::chrono::duration_values<cxx14::intmax_t>::max() == k_intmax)))
	CHRONO_CASE_TABLE_ENTRY(treat_float, (cxx14::chrono::treat_as_floating_point<double>::value))
	CHRONO_CASE_TABLE_ENTRY(treat_int, (cxx14::chrono::treat_as_floating_point<cxx14::intmax_t>::value))
	CHRONO_CASE_TABLE_ENTRY(narrow_short_sum, ((dshort(2) + dshort(3)).count()))
	CHRONO_CASE_TABLE_ENTRY(narrow_short_size, ((sizeof(dshort(2) + dshort(3)) == sizeof(dshort))))
	CHRONO_CASE_TABLE_ENTRY(narrow_uc_sum, ((duc((unsigned char)200) + duc((unsigned char)100)).count()))
	CHRONO_CASE_TABLE_ENTRY(narrow_uc_size, ((sizeof(duc((unsigned char)200) + duc((unsigned char)100)) == sizeof(duc))))
	CHRONO_CASE_TABLE_ENTRY(narrow_bool_sum, ((dbool(true) + dbool(true)).count()))
	CHRONO_CASE_TABLE_ENTRY(narrow_bool_size, ((sizeof(dbool(true) + dbool(true)) == sizeof(dbool))))
	CHRONO_CASE_TABLE_ENTRY(narrow_schar_sum, ((cxx14::chrono::duration<signed char>(127)
	     + cxx14::chrono::duration<signed char>(1)).count()))
	CHRONO_CASE_TABLE_ENTRY(cm_short_short, (cxx14::is_same<cxx14::common_type<short, short>::type, short>::value))
	CHRONO_CASE_TABLE_ENTRY(cm_dshort_dshort, (cxx14::is_same<cxx14::common_type<dshort, dshort>::type, dshort>::value))
	/* ---- common_type：2 元 / 3~5 元 ---- */
	CHRONO_CASE_TABLE_ENTRY(cm_seconds_ms, (cxx14::is_same<cxx14::common_type<seconds, milliseconds>::type,
			   milliseconds>::value))
	CHRONO_CASE_TABLE_ENTRY(cm_minutes_seconds, (cxx14::is_same<cxx14::common_type<minutes, seconds>::type, seconds>::value))
	CHRONO_CASE_TABLE_ENTRY(cm_hours_minutes, (cxx14::is_same<cxx14::common_type<hours, minutes>::type, minutes>::value))
	CHRONO_CASE_TABLE_ENTRY(cm_hours_seconds, (cxx14::is_same<cxx14::common_type<hours, seconds>::type, seconds>::value))
	CHRONO_CASE_TABLE_ENTRY(cm_3ary, (cxx14::is_same<cxx14::common_type<seconds, milliseconds, microseconds>::type,
			   microseconds>::value))
	CHRONO_CASE_TABLE_ENTRY(cm_4ary, (cxx14::is_same<cxx14::common_type<seconds, milliseconds, microseconds,
					     nanoseconds>::type,
			   nanoseconds>::value))
	CHRONO_CASE_TABLE_ENTRY(cm_5ary_rep_size, ((sizeof(cxx14::common_type<seconds, milliseconds, microseconds,
				       nanoseconds, three_thousandth>::type::rep) == 8)))
	CHRONO_CASE_TABLE_ENTRY(cm_3ary_nontruncate, ((int)(cxx14::common_type<seconds, three_thousandth, milliseconds>::type(
		      seconds(1000000)).count() / 1000000000)))
	CHRONO_CASE_TABLE_ENTRY(cm_3ary_nontruncate_positive, ((cxx14::common_type<seconds, three_thousandth, milliseconds>::type(
		 seconds(1000000)).count() > 0)))
	CHRONO_CASE_TABLE_ENTRY(cm_tp_2ary, (cxx14::is_same<cxx14::common_type<tp_s, tp_ms>::type, tp_ms>::value))
	CHRONO_CASE_TABLE_ENTRY(cm_tp_3ary, (cxx14::is_same<cxx14::common_type<tp_s, tp_ms, tp_us>::type, tp_us>::value))
	/* ---- time_point ---- */
	CHRONO_CASE_TABLE_ENTRY(tp_epoch, (tp_ms().time_since_epoch().count()))
	CHRONO_CASE_TABLE_ENTRY(tp_add, ((tp_ms(milliseconds(1000)) + milliseconds(500))
		.time_since_epoch().count()))
	CHRONO_CASE_TABLE_ENTRY(tp_add_s, ((tp_ms(milliseconds(1000)) + seconds(2)).time_since_epoch().count()))
	CHRONO_CASE_TABLE_ENTRY(tp_sub_dur, ((tp_ms(milliseconds(1000)) - milliseconds(300))
		.time_since_epoch().count()))
	CHRONO_CASE_TABLE_ENTRY(tp_sub_tp, ((tp_ms(milliseconds(2000)) - tp_ms(milliseconds(1000))).count()))
	CHRONO_CASE_TABLE_ENTRY(tp_cmp_eq, (tp_ms(milliseconds(1000)) == tp_ms(milliseconds(1000))))
	CHRONO_CASE_TABLE_ENTRY(tp_cmp_lt, (tp_ms(milliseconds(1000)) < tp_ms(milliseconds(2000))))
	CHRONO_CASE_TABLE_ENTRY(tp_cross_dur_cmp, (tp_ms(milliseconds(2000)) == tp_s(seconds(2))))
	CHRONO_CASE_TABLE_ENTRY(tp_cast, (cxx14::chrono::time_point_cast<seconds>(tp_ms(milliseconds(1500)))
		.time_since_epoch().count()))
	CHRONO_CASE_TABLE_ENTRY(tp_cast_neg, (cxx14::chrono::time_point_cast<seconds>(tp_ms(milliseconds(-1500)))
		.time_since_epoch().count()))
	CHRONO_CASE_TABLE_ENTRY(tp_min_lt_max, (tp_ms::min() < tp_ms::max()))
	CHRONO_CASE_TABLE_ENTRY(tp_max_is_limit, ((tp_ms::max().time_since_epoch().count()
	     == cxx14::chrono::duration_values<milliseconds::rep>::max())))
	/* ---- clock 类型面 ---- */
	CHRONO_CASE_TABLE_ENTRY(sys_is_steady, (cxx14::chrono::system_clock::is_steady))
	CHRONO_CASE_TABLE_ENTRY(sys_rep_size, (sizeof(cxx14::chrono::system_clock::rep) == 8))
	CHRONO_CASE_TABLE_ENTRY(sys_duration_size, (sizeof(cxx14::chrono::system_clock::duration) == 8))
	CHRONO_CASE_TABLE_ENTRY(sys_epoch_zero_ns, (cxx14::chrono::duration_cast<nanoseconds>(
		cxx14::chrono::duration<cxx14::intmax_t, cxx14::nano>(0)).count()))
};

/* ------------------------------------------------------------------------- */
/* oracle 差分：逐项比对（名 + 值），规模哨兵防截断                          */
/* ------------------------------------------------------------------------- */
TEST(ChronoOracle, RatioDurationTimePointMatchStd)
{
	const CHRONO_CASE_ENTRY *std_cases = chrono_std_cases();
	const int std_count = chrono_std_count();
	const int local_count =
	    (int)(sizeof(cxx_cases) / sizeof(cxx_cases[0]));
	/* 表规模哨兵：用例表被截断/漏拷时立即 FAIL（防止“少比几项”假绿） */
	ASSERT_TRUE((std_count >= 100)) << "std 侧用例表过小：" << std_count;
	ASSERT_EQ(std_count, local_count) << "两侧用例数不一致";
	for (int i = 0; i < std_count; ++i)
	{
		EXPECT_STREQ(cxx_cases[i].name, std_cases[i].name)
		    << "case #" << i;
		EXPECT_EQ(std_cases[i].value, cxx_cases[i].value)
		    << "case " << cxx_cases[i].name;
	}
}

/* ------------------------------------------------------------------------- */
/* oracle 差分：关键契约点的显式双向核对（不依赖表遍历，名字独立）          */
/* ------------------------------------------------------------------------- */
TEST(ChronoOracle, KeyContractPointsMatchStd)
{
	EXPECT_TRUE((!CxxTestClock::is_steady));	/* 自定义 Clock 的 is_steady 可读 */
	/* 窄 rep（BUG-CHRONO-001 回归面）：std 与 cxx14 同值 */
	EXPECT_TRUE((sizeof(cxx14::chrono::duration<short>(2)
			    + cxx14::chrono::duration<short>(3))
		     == sizeof(cxx14::chrono::duration<short>)));
	EXPECT_TRUE(((cxx14::chrono::duration<unsigned char>(
			  (unsigned char)200)
		      + cxx14::chrono::duration<unsigned char>(
			  (unsigned char)100)).count()
		     == (unsigned char)44));
	/* 3+ 元 common_type 不截断（BUG-CHRONO-004 回归面）：3e9 计数可表示 */
	{
		typedef cxx14::common_type<seconds, three_thousandth,
					   milliseconds>::type ct;
		EXPECT_TRUE((ct(seconds(1000000)).count()
			     == cxx14::intmax_t(3) * cxx14::intmax_t(1000000000)));
		EXPECT_TRUE((sizeof(ct::rep) == 8));
	}
	/* duration_cast 截断方向（向零取整） */
	EXPECT_TRUE((cxx14::chrono::duration_cast<seconds>(milliseconds(-1500))
		     .count() == -1));
}
