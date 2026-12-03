/* ===========================================================================
 * chrono 契约测试：static 数据成员的类外定义（ODR）——BUG-CHRONO-002 回归面。
 *
 * 黑盒：只 include 模块聚合头 <cxx14/chrono/chrono.hpp>。
 * 契约（docs/test-contract/chrono.md #2、#38）：取地址 / 绑定 const 引用是
 * ODR-use，-O0 下必须链接成功（-O1+ 的常量折叠会掩盖缺定义问题）。
 * 覆盖：ratio<N,D>::num/den、ratio_add/subtract/multiply/divide 的 num/den、
 *       system_clock::is_steady、steady_clock::is_steady（条件提供）。
 * 证据：本 TU 在覆盖率构建（-O0）与六机手工 -O0 链接矩阵中均必须 PASS。
 * =========================================================================== */

#include <cxx14/chrono/chrono.hpp>

#include <gtest/gtest.h>

namespace
{

static const cxx14::intmax_t k_intmax = cxx14::intmax_t(cxx14::uint64_t(-1) >> 1);

} // namespace

/* ------------------------------------------------------------------------- */
/* 1. ratio::num/den 的 ODR 使用                                             */
/* ------------------------------------------------------------------------- */
TEST(ChronoOdr, RatioStaticMembers)
{
	/* 取地址：若头文件里没有 `template<...> const intmax_t ratio<...>::num;`
	 * 的类外定义，-O0 链接会报 undefined reference。 */
	const cxx14::intmax_t *num12 = &cxx14::ratio<1, 2>::num;
	const cxx14::intmax_t *den12 = &cxx14::ratio<1, 2>::den;
	EXPECT_TRUE((*num12 == 1));
	EXPECT_TRUE((*den12 == 2));
	/* 绑定 const 引用（同为 ODR-use） */
	const cxx14::intmax_t &num_neg = cxx14::ratio<7, -21>::num;
	const cxx14::intmax_t &den_neg = cxx14::ratio<7, -21>::den;
	EXPECT_TRUE((num_neg == -1));
	EXPECT_TRUE((den_neg == 3));
	/* SI 前缀的 num/den */
	const cxx14::intmax_t *p_den_nano = &cxx14::nano::den;
	EXPECT_TRUE((*p_den_nano == 1000000000));
	/* 边界量级 */
	const cxx14::intmax_t *p_max = &cxx14::ratio<k_intmax, 1>::num;
	EXPECT_TRUE((*p_max == k_intmax));
}

/* ------------------------------------------------------------------------- */
/* 2. ratio_* 运算结果的 num/den ODR 使用                                    */
/* ------------------------------------------------------------------------- */
TEST(ChronoOdr, RatioArithmeticStaticMembers)
{
	const cxx14::intmax_t *a_num = &cxx14::ratio_add<cxx14::ratio<1, 3>,
							 cxx14::ratio<1, 6> >::num;
	const cxx14::intmax_t *a_den = &cxx14::ratio_add<cxx14::ratio<1, 3>,
							 cxx14::ratio<1, 6> >::den;
	EXPECT_TRUE((*a_num == 1));
	EXPECT_TRUE((*a_den == 2));
	const cxx14::intmax_t *s_den = &cxx14::ratio_subtract<cxx14::ratio<1, 2>,
							      cxx14::ratio<1, 3> >::den;
	EXPECT_TRUE((*s_den == 6));
	const cxx14::intmax_t *m_num = &cxx14::ratio_multiply<cxx14::ratio<2, 3>,
							      cxx14::ratio<3, 4> >::num;
	EXPECT_TRUE((*m_num == 1));
	const cxx14::intmax_t *d_den = &cxx14::ratio_divide<cxx14::ratio<1, 2>,
							    cxx14::ratio<1, 4> >::den;
	EXPECT_TRUE((*d_den == 1));
}

/* ------------------------------------------------------------------------- */
/* 3. clock::is_steady 的 ODR 使用（类模板基类 COMDAT 方案；多 TU 安全）      */
/* ------------------------------------------------------------------------- */
TEST(ChronoOdr, ClockSteadyFlagStaticMember)
{
	/* system_clock::is_steady：非模板 static 成员的 weak 数据在 PE/COFF 上不可靠，
	 * 修复方案把它放进类模板基类；取地址类型必须是 const bool*。 */
	const bool *p_sys = &cxx14::chrono::system_clock::is_steady;
	EXPECT_TRUE((*p_sys == false));
	EXPECT_TRUE((sizeof(*p_sys) == sizeof(bool)));
	/* 绑定引用同样 ODR-use */
	const bool &r_sys = cxx14::chrono::system_clock::is_steady;
	EXPECT_TRUE((r_sys == false));
	/* 空基类不改变 sizeof：system_clock 仍是空类（全部成员为静态/嵌套类型） */
	EXPECT_TRUE((sizeof(cxx14::chrono::system_clock) == 1));
#if CXX14_CHRONO_HAS_STEADY_CLOCK
	const bool *p_mono = &cxx14::chrono::steady_clock::is_steady;
	EXPECT_TRUE((*p_mono == true));
	EXPECT_TRUE((sizeof(cxx14::chrono::steady_clock) == 1));
	const bool *p_hires = &cxx14::chrono::high_resolution_clock::is_steady;
	EXPECT_TRUE((*p_hires == cxx14::chrono::high_resolution_clock::is_steady));
#endif
}

/* ------------------------------------------------------------------------- */
/* 4. 值可用性与 const / 常量表达式语义（不因 ODR 定义改变名字查找）          */
/* ------------------------------------------------------------------------- */
TEST(ChronoOdr, StaticMembersRemainConstantExpressions)
{
	/* is_steady 仍是可按值使用的常量（[time.clock.general] 20.11.7/2） */
	EXPECT_TRUE((cxx14::chrono::system_clock::is_steady == false));
#if CXX14_CHRONO_HAS_STEADY_CLOCK
	EXPECT_TRUE((cxx14::chrono::steady_clock::is_steady == true));
#endif
	/* ratio 的 num/den 可直接作模板实参（整型常量表达式） */
	typedef cxx14::ratio<cxx14::ratio<4, 8>::num, cxx14::ratio<4, 8>::den> normalized;
	EXPECT_TRUE(!!(cxx14::is_same<normalized, cxx14::ratio<1, 2> >::value));
}
