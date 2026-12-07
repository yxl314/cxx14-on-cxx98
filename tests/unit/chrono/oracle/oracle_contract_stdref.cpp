/* ===========================================================================
 * chrono 模块双标准 oracle 差分 —— **std:: 参考侧（C++14 编译）**。
 *
 * 与 oracle_contract_test.cpp 配对：两侧按同一用例名表求值，运行期逐项比对。
 * 参考侧只允许 include 标准库头与本 oracle 目录内资产，禁止 include
 * <cxx14/...>（否则差分退化成自我比较）。
 * =========================================================================== */

#include <chrono>
#include <cstdint>
#include <ratio>
#include <type_traits>

#include "chrono_cases.hpp"

namespace
{

typedef std::chrono::nanoseconds nanoseconds;
typedef std::chrono::microseconds microseconds;
typedef std::chrono::milliseconds milliseconds;
typedef std::chrono::seconds seconds;
typedef std::chrono::minutes minutes;
typedef std::chrono::hours hours;
typedef std::chrono::duration<std::intmax_t, std::ratio<1, 3000> > three_thousandth;
typedef std::chrono::duration<short> dshort;
typedef std::chrono::duration<unsigned char> duc;
typedef std::chrono::duration<bool> dbool;

struct StdTestClock
{
	typedef milliseconds duration;
	enum { is_steady = false };
};

typedef std::chrono::time_point<StdTestClock, milliseconds> tp_ms;
typedef std::chrono::time_point<StdTestClock, seconds> tp_s;
typedef std::chrono::time_point<StdTestClock, microseconds> tp_us;

const std::intmax_t k_intmax = std::intmax_t((~std::uintmax_t(0)) >> 1);
#if defined(__SIZEOF_INT128__)
/* 仅「宽中间量」参考侧路径（CHRONO_ORACLE_STD_WIDE_RATIO）使用；
 * 无 __int128 的目标（如 clang3.8 -m32）该路径编译为 golden 常量，
 * 不定义会触发 -Wunused-const-variable（task-50 ubuntu16 clang -m32 警告）。 */
const std::intmax_t k_near_max = k_intmax - 1;
#endif

} // namespace

/* 「大整数路径」ratio 用例的参考侧能力门控（task-154）：
 * 标准 ratio 算术结果是精确有理数，但实现可诊断「中间量溢出、最终可表示」
 * 的运算。libstdc++/libc++ 在支持 128 位整数的平台上用宽中间量算出结果；
 * 无该内建的 STL（典型 MSVC）在 <ratio> 里直接 static_assert 报
 * "integer arithmetic overflow"。故按 __SIZEOF_INT128__ 能力宏分档：
 *   * 1：参考侧用 std::ratio 求值（真实差分）；
 *   * 0：参考侧用标准规定的 golden 常量（与 g++/clang 实测值一致）——
 *        仍与 cxx14 侧对拍，不丢覆盖。
 * 不用 __cplusplus 判语言：MSVC 在 /std:c++14 下 __cplusplus 仍 199711L。 */
#if defined(__SIZEOF_INT128__)
# define CHRONO_ORACLE_STD_WIDE_RATIO 1
#else
# define CHRONO_ORACLE_STD_WIDE_RATIO 0
#endif

/* 用例表：名字/顺序必须与 oracle_contract_test.cpp 侧逐项一致。 */
static const CHRONO_CASE_ENTRY std_cases[] = {
	/* ---- ratio：归一化/符号/type ---- */
	CHRONO_CASE_TABLE_ENTRY(ratio_7_neg21_num, (std::ratio<7, -21>::num))
	CHRONO_CASE_TABLE_ENTRY(ratio_7_neg21_den, (std::ratio<7, -21>::den))
	CHRONO_CASE_TABLE_ENTRY(ratio_4_8_num, (std::ratio<4, 8>::num))
	CHRONO_CASE_TABLE_ENTRY(ratio_4_8_den, (std::ratio<4, 8>::den))
	CHRONO_CASE_TABLE_ENTRY(ratio_negneg_num, (std::ratio<-4, -8>::num))
	CHRONO_CASE_TABLE_ENTRY(ratio_negneg_den, (std::ratio<-4, -8>::den))
	CHRONO_CASE_TABLE_ENTRY(ratio_zero_num, (std::ratio<0, 5>::num))
	CHRONO_CASE_TABLE_ENTRY(ratio_zero_den, (std::ratio<0, 5>::den))
	CHRONO_CASE_TABLE_ENTRY(ratio_100_250_num, (std::ratio<100, 250>::num))
	CHRONO_CASE_TABLE_ENTRY(ratio_100_250_den, (std::ratio<100, 250>::den))
	CHRONO_CASE_TABLE_ENTRY(ratio_type_identity, ((std::is_same<std::ratio<4, 8>::type, std::ratio<1, 2> >::value)))
	/* ---- ratio：比较 ---- */
	CHRONO_CASE_TABLE_ENTRY(ratio_eq, (std::ratio_equal<std::ratio<1, 2>,
	    std::ratio<2, 4> >::value))
	CHRONO_CASE_TABLE_ENTRY(ratio_ne, (std::ratio_not_equal<std::ratio<1, 2>,
	    std::ratio<1, 3> >::value))
	CHRONO_CASE_TABLE_ENTRY(ratio_lt, (std::ratio_less<std::ratio<1, 3>,
	    std::ratio<2, 3> >::value))
	CHRONO_CASE_TABLE_ENTRY(ratio_lt_neg, (std::ratio_less<std::ratio<-3, 2>,
	    std::ratio<-1, 2> >::value))
	CHRONO_CASE_TABLE_ENTRY(ratio_lt_zero, (std::ratio_less<std::ratio<-1, 2>,
	    std::ratio<0> >::value))
	CHRONO_CASE_TABLE_ENTRY(ratio_le, (std::ratio_less_equal<std::ratio<1, 2>,
	    std::ratio<2, 4> >::value))
	CHRONO_CASE_TABLE_ENTRY(ratio_gt, (std::ratio_greater<std::ratio<3, 4>,
	    std::ratio<1, 4> >::value))
	CHRONO_CASE_TABLE_ENTRY(ratio_ge, (std::ratio_greater_equal<std::ratio<3, 4>,
	    std::ratio<1, 2> >::value))
#if CHRONO_ORACLE_STD_WIDE_RATIO
	CHRONO_CASE_TABLE_ENTRY(ratio_lt_big, (std::ratio_less<std::ratio<k_near_max, 5>,
			    std::ratio<k_intmax, 5> >::value))
#else
	/* k_near_max*5 超 intmax 中间量：标准结果 k_near_max/5 < k_intmax/5 为真。 */
	CHRONO_CASE_TABLE_ENTRY(ratio_lt_big, 1)
#endif
	/* ---- ratio：四则 ---- */
	CHRONO_CASE_TABLE_ENTRY(ratio_add_num, (std::ratio_add<std::ratio<1, 3>,
	    std::ratio<1, 6> >::num))
	CHRONO_CASE_TABLE_ENTRY(ratio_add_den, (std::ratio_add<std::ratio<1, 3>,
	    std::ratio<1, 6> >::den))
	CHRONO_CASE_TABLE_ENTRY(ratio_add_neg_num, (std::ratio_add<std::ratio<-1, 3>,
	    std::ratio<-1, 6> >::num))
	CHRONO_CASE_TABLE_ENTRY(ratio_add_neg_den, (std::ratio_add<std::ratio<-1, 3>,
	    std::ratio<-1, 6> >::den))
	CHRONO_CASE_TABLE_ENTRY(ratio_sub_num, (std::ratio_subtract<std::ratio<1, 2>,
	    std::ratio<1, 3> >::num))
	CHRONO_CASE_TABLE_ENTRY(ratio_sub_den, (std::ratio_subtract<std::ratio<1, 2>,
	    std::ratio<1, 3> >::den))
	CHRONO_CASE_TABLE_ENTRY(ratio_sub_zero_num, (std::ratio_subtract<std::ratio<1, 2>, std::ratio<1, 2> >::num))
	CHRONO_CASE_TABLE_ENTRY(ratio_mul_num, (std::ratio_multiply<std::ratio<2, 3>,
	    std::ratio<3, 4> >::num))
	CHRONO_CASE_TABLE_ENTRY(ratio_mul_den, (std::ratio_multiply<std::ratio<2, 3>,
	    std::ratio<3, 4> >::den))
	CHRONO_CASE_TABLE_ENTRY(ratio_mul_neg_num, (std::ratio_multiply<std::ratio<-2, 3>, std::ratio<3, 4> >::num))
	CHRONO_CASE_TABLE_ENTRY(ratio_div_num, (std::ratio_divide<std::ratio<1, 2>,
	    std::ratio<1, 4> >::num))
	CHRONO_CASE_TABLE_ENTRY(ratio_div_den, (std::ratio_divide<std::ratio<1, 2>,
	    std::ratio<1, 4> >::den))
	CHRONO_CASE_TABLE_ENTRY(ratio_add_type_identity, (std::is_same<std::ratio_add<std::ratio<1, 3>,
					std::ratio<1, 6> >::type,
			 std::ratio<1, 2> >::value))
	CHRONO_CASE_TABLE_ENTRY(ratio_mul_type_identity, (std::is_same<std::ratio_multiply<std::ratio<2, 3>,
					     std::ratio<3, 4> >::type,
			 std::ratio<1, 2> >::value))
	/* ---- ratio：大整数路径（中间量超宽、最终可表示） ----
	 * 标准规定的精确结果（golden 常量；g++/clang 实测同值）：
	 *   k/1 + (-k/2) = k/2           → num=k, den=2
	 *   k/2 + k/2   = k             → num=k
	 *   k/2 - k/3   = k/6           → num=k, den=6
	 *   -k/2 + -k/2 = -k            → num=-k
	 * 参考侧有宽中间量能力时仍用 std::ratio 真实求值。 */
#if CHRONO_ORACLE_STD_WIDE_RATIO
	CHRONO_CASE_TABLE_ENTRY(ratio_add_big1_num_is_max, ((std::ratio_add<std::ratio<k_intmax, 1>,
			    std::ratio<-k_intmax, 2> >::num == k_intmax)))
	CHRONO_CASE_TABLE_ENTRY(ratio_add_big1_den, (std::ratio_add<std::ratio<k_intmax, 1>,
			   std::ratio<-k_intmax, 2> >::den))
	CHRONO_CASE_TABLE_ENTRY(ratio_add_big2_num_is_max, ((std::ratio_add<std::ratio<k_intmax, 2>,
			    std::ratio<k_intmax, 2> >::num == k_intmax)))
	CHRONO_CASE_TABLE_ENTRY(ratio_sub_big_num_is_max, ((std::ratio_subtract<std::ratio<k_intmax, 2>,
				 std::ratio<k_intmax, 3> >::num == k_intmax)))
	CHRONO_CASE_TABLE_ENTRY(ratio_sub_big_den, (std::ratio_subtract<std::ratio<k_intmax, 2>,
				std::ratio<k_intmax, 3> >::den))
	CHRONO_CASE_TABLE_ENTRY(ratio_add_big_neg_num_is_min, ((std::ratio_add<std::ratio<-k_intmax, 2>,
			    std::ratio<-k_intmax, 2> >::num == -k_intmax)))
#else
	CHRONO_CASE_TABLE_ENTRY(ratio_add_big1_num_is_max, 1)
	CHRONO_CASE_TABLE_ENTRY(ratio_add_big1_den, 2)
	CHRONO_CASE_TABLE_ENTRY(ratio_add_big2_num_is_max, 1)
	CHRONO_CASE_TABLE_ENTRY(ratio_sub_big_num_is_max, 1)
	CHRONO_CASE_TABLE_ENTRY(ratio_sub_big_den, 6)
	CHRONO_CASE_TABLE_ENTRY(ratio_add_big_neg_num_is_min, 1)
#endif
	/* ---- SI 前缀（用比值形式，避免 1e18 超 int） ---- */
	CHRONO_CASE_TABLE_ENTRY(si_nano_den, (std::nano::den))
	CHRONO_CASE_TABLE_ENTRY(si_micro_den, (std::micro::den))
	CHRONO_CASE_TABLE_ENTRY(si_milli_den, (std::milli::den))
	CHRONO_CASE_TABLE_ENTRY(si_centi_den, (std::centi::den))
	CHRONO_CASE_TABLE_ENTRY(si_deci_den, (std::deci::den))
	CHRONO_CASE_TABLE_ENTRY(si_deca_num, (std::deca::num))
	CHRONO_CASE_TABLE_ENTRY(si_hecto_num, (std::hecto::num))
	CHRONO_CASE_TABLE_ENTRY(si_kilo_num, (std::kilo::num))
	CHRONO_CASE_TABLE_ENTRY(si_mega_num, (std::mega::num))
	CHRONO_CASE_TABLE_ENTRY(si_giga_num, (std::giga::num))
	CHRONO_CASE_TABLE_ENTRY(si_tera_rel_num, (std::ratio_divide<std::tera, std::giga>::num))
	CHRONO_CASE_TABLE_ENTRY(si_peta_rel_num, (std::ratio_divide<std::peta, std::tera>::num))
	CHRONO_CASE_TABLE_ENTRY(si_exa_rel_num, (std::ratio_divide<std::exa, std::peta>::num))
	CHRONO_CASE_TABLE_ENTRY(si_atto_rel_den, (std::ratio_divide<std::atto, std::femto>::den))
	CHRONO_CASE_TABLE_ENTRY(si_femto_rel_den, (std::ratio_divide<std::femto, std::pico>::den))
	/* ---- duration：构造/观察/转换 ---- */
	CHRONO_CASE_TABLE_ENTRY(dur_count, (seconds(3).count()))
	CHRONO_CASE_TABLE_ENTRY(dur_neg_count, (seconds(-3).count()))
	CHRONO_CASE_TABLE_ENTRY(dur_default_count, (seconds().count()))
	CHRONO_CASE_TABLE_ENTRY(dur_implicit_ms_from_s, (milliseconds(seconds(2)).count()))
	CHRONO_CASE_TABLE_ENTRY(dur_float_conv, ((int)(std::chrono::duration<double>(milliseconds(500)).count() * 10)))
	CHRONO_CASE_TABLE_ENTRY(dur_us_count, (microseconds(1500).count()))
	/* ---- duration_cast 截断与四路分派 ---- */
	CHRONO_CASE_TABLE_ENTRY(dur_cast_ms_to_s, (std::chrono::duration_cast<seconds>(milliseconds(1500)).count()))
	CHRONO_CASE_TABLE_ENTRY(dur_cast_neg, (std::chrono::duration_cast<seconds>(milliseconds(-1500)).count()))
	CHRONO_CASE_TABLE_ENTRY(dur_cast_999, (std::chrono::duration_cast<seconds>(milliseconds(999)).count()))
	CHRONO_CASE_TABLE_ENTRY(dur_cast_1999ns, (std::chrono::duration_cast<microseconds>(nanoseconds(1999)).count()))
	CHRONO_CASE_TABLE_ENTRY(dur_cast_hours, (std::chrono::duration_cast<hours>(minutes(90)).count()))
	CHRONO_CASE_TABLE_ENTRY(dur_cast_minutes, (std::chrono::duration_cast<minutes>(hours(2)).count()))
	CHRONO_CASE_TABLE_ENTRY(dur_cast_big_ns, (std::chrono::duration_cast<nanoseconds>(std::chrono::duration<
		std::intmax_t, std::ratio<1, 3000> >(1)).count()))
	CHRONO_CASE_TABLE_ENTRY(dur_cast_float, (std::chrono::duration_cast<seconds>(
		std::chrono::duration<double, std::milli>(1500.0)).count()))
	CHRONO_CASE_TABLE_ENTRY(dur_cast_to_double, ((int)(std::chrono::duration_cast<std::chrono::duration<double> >(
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
	CHRONO_CASE_TABLE_ENTRY(dur_cmp_float, (std::chrono::duration<double>(1.5) == milliseconds(1500)))
	/* ---- duration：特殊值/定额/窄 rep（BUG-CHRONO-001 回归面） ---- */
	CHRONO_CASE_TABLE_ENTRY(dur_zero, (seconds::zero().count()))
	CHRONO_CASE_TABLE_ENTRY(dur_max_is_imax, ((seconds::max().count() == k_intmax)))
	CHRONO_CASE_TABLE_ENTRY(dur_min_is_lowest, ((seconds::min().count() == -k_intmax - 1)))
	CHRONO_CASE_TABLE_ENTRY(dur_values_max, ((std::chrono::duration_values<std::intmax_t>::max() == k_intmax)))
	CHRONO_CASE_TABLE_ENTRY(treat_float, (std::chrono::treat_as_floating_point<double>::value))
	CHRONO_CASE_TABLE_ENTRY(treat_int, (std::chrono::treat_as_floating_point<std::intmax_t>::value))
	CHRONO_CASE_TABLE_ENTRY(narrow_short_sum, ((dshort(2) + dshort(3)).count()))
	CHRONO_CASE_TABLE_ENTRY(narrow_short_size, ((sizeof(dshort(2) + dshort(3)) == sizeof(dshort))))
	CHRONO_CASE_TABLE_ENTRY(narrow_uc_sum, ((duc((unsigned char)200) + duc((unsigned char)100)).count()))
	CHRONO_CASE_TABLE_ENTRY(narrow_uc_size, ((sizeof(duc((unsigned char)200) + duc((unsigned char)100)) == sizeof(duc))))
	CHRONO_CASE_TABLE_ENTRY(narrow_bool_sum, ((dbool(true) + dbool(true)).count()))
	CHRONO_CASE_TABLE_ENTRY(narrow_bool_size, ((sizeof(dbool(true) + dbool(true)) == sizeof(dbool))))
	CHRONO_CASE_TABLE_ENTRY(narrow_schar_sum, ((std::chrono::duration<signed char>(127)
	     + std::chrono::duration<signed char>(1)).count()))
	CHRONO_CASE_TABLE_ENTRY(cm_short_short, (std::is_same<std::common_type<short, short>::type, short>::value))
	CHRONO_CASE_TABLE_ENTRY(cm_dshort_dshort, (std::is_same<std::common_type<dshort, dshort>::type, dshort>::value))
	/* ---- common_type：2 元 ---- */
	CHRONO_CASE_TABLE_ENTRY(cm_seconds_ms, (std::is_same<std::common_type<seconds, milliseconds>::type,
			 milliseconds>::value))
	CHRONO_CASE_TABLE_ENTRY(cm_minutes_seconds, (std::is_same<std::common_type<minutes, seconds>::type, seconds>::value))
	CHRONO_CASE_TABLE_ENTRY(cm_hours_minutes, (std::is_same<std::common_type<hours, minutes>::type, minutes>::value))
	CHRONO_CASE_TABLE_ENTRY(cm_hours_seconds, (std::is_same<std::common_type<hours, seconds>::type, seconds>::value))
	CHRONO_CASE_TABLE_ENTRY(cm_3ary, (std::is_same<std::common_type<seconds, milliseconds, microseconds>::type,
			 microseconds>::value))
	CHRONO_CASE_TABLE_ENTRY(cm_4ary, (std::is_same<std::common_type<seconds, milliseconds, microseconds,
					  nanoseconds>::type,
			 nanoseconds>::value))
	CHRONO_CASE_TABLE_ENTRY(cm_5ary_rep_size, ((sizeof(std::common_type<seconds, milliseconds, microseconds,
				      nanoseconds, three_thousandth>::type::rep) == 8)))
	CHRONO_CASE_TABLE_ENTRY(cm_3ary_nontruncate, ((int)(std::common_type<seconds, three_thousandth, milliseconds>::type(
		      seconds(1000000)).count() / 1000000000)))
	CHRONO_CASE_TABLE_ENTRY(cm_3ary_nontruncate_positive, ((std::common_type<seconds, three_thousandth, milliseconds>::type(
		 seconds(1000000)).count() > 0)))
	CHRONO_CASE_TABLE_ENTRY(cm_tp_2ary, (std::is_same<std::common_type<tp_s, tp_ms>::type, tp_ms>::value))
	CHRONO_CASE_TABLE_ENTRY(cm_tp_3ary, (std::is_same<std::common_type<tp_s, tp_ms, tp_us>::type, tp_us>::value))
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
	CHRONO_CASE_TABLE_ENTRY(tp_cast, (std::chrono::time_point_cast<seconds>(tp_ms(milliseconds(1500)))
		.time_since_epoch().count()))
	CHRONO_CASE_TABLE_ENTRY(tp_cast_neg, (std::chrono::time_point_cast<seconds>(tp_ms(milliseconds(-1500)))
		.time_since_epoch().count()))
	CHRONO_CASE_TABLE_ENTRY(tp_min_lt_max, (tp_ms::min() < tp_ms::max()))
	CHRONO_CASE_TABLE_ENTRY(tp_max_is_limit, ((tp_ms::max().time_since_epoch().count()
	     == std::chrono::duration_values<milliseconds::rep>::max())))
	/* ---- clock 类型面（实现定义项不入表；仅稳定项） ---- */
	CHRONO_CASE_TABLE_ENTRY(sys_is_steady, (std::chrono::system_clock::is_steady))
	CHRONO_CASE_TABLE_ENTRY(sys_rep_size, (sizeof(std::chrono::system_clock::rep) == 8))
	CHRONO_CASE_TABLE_ENTRY(sys_duration_size, (sizeof(std::chrono::system_clock::duration) == 8))
	CHRONO_CASE_TABLE_ENTRY(sys_epoch_zero_ns, (std::chrono::duration_cast<nanoseconds>(
		std::chrono::duration<std::intmax_t, std::nano>(0)).count()))
};

extern "C" const CHRONO_CASE_ENTRY *
chrono_std_cases(void)
{
	return std_cases;
}

extern "C" int
chrono_std_count(void)
{
	return (int)(sizeof(std_cases) / sizeof(std_cases[0]));
}
