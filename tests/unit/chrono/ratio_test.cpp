/* ===========================================================================
 * chrono 契约测试：<ratio>（[time.ratio] 20.11.4 / [ratio] 20.4）。
 *
 * 黑盒：只 include 模块聚合头 <cxx14/chrono/chrono.hpp>（ratio.hpp 经它导出）。
 * 覆盖契约（docs/test-contract/chrono.md §1.1 #1~#9）：
 *   归一化/符号/type、SI 前缀、6 个比较、四则精确值与约分、::type 身份、
 *   大整数接受集合（中间量超宽、最终可表示）、intmax 定宽类型、static 成员 ODR。
 * 历史逃逸回归：BUG-CHRONO-001（窄 rep 公共类型）、BUG-CHRONO-002（类外定义）、
 *               BUG-CHRONO-004（3+ 元 common_type 截断）。
 * =========================================================================== */

#include <cxx14/chrono/chrono.hpp>

#include <gtest/gtest.h>

namespace
{

/* intmax_t 边界：用表达式构造，避免在 C++98 -pedantic 下写超长整型字面量。 */
cxx14::intmax_t
big_1e9()
{
	return cxx14::intmax_t(1000000000);
}

cxx14::intmax_t
big_1e18()
{
	const cxx14::intmax_t b = big_1e9();
	return b * b;
}

static const cxx14::intmax_t k_intmax = cxx14::intmax_t(cxx14::uint64_t(-1) >> 1);
static const cxx14::intmax_t k_near_max = k_intmax - 1;

} // namespace

/* ------------------------------------------------------------------------- */
/* 1. ratio 归一化、符号与 type（[ratio] 20.4/1；GCC <ratio> 文档示例）      */
/* ------------------------------------------------------------------------- */
TEST(ChronoRatio, NormalizationSymbolAndType)
{
	/* 符号归一：分母的负号移到分子 */
	EXPECT_TRUE((cxx14::ratio<7, -21>::num == -1));
	EXPECT_TRUE((cxx14::ratio<7, -21>::den == 3));
	EXPECT_TRUE((cxx14::ratio<-4, -8>::num == 1));
	EXPECT_TRUE((cxx14::ratio<-4, -8>::den == 2));
	/* 约分 */
	EXPECT_TRUE((cxx14::ratio<4, 8>::num == 1));
	EXPECT_TRUE((cxx14::ratio<4, 8>::den == 2));
	EXPECT_TRUE((cxx14::ratio<100, 250>::num == 2));
	EXPECT_TRUE((cxx14::ratio<100, 250>::den == 5));
	/* 零与默认分母 */
	EXPECT_TRUE((cxx14::ratio<0, 5>::num == 0));
	EXPECT_TRUE((cxx14::ratio<0, 5>::den == 1));
	EXPECT_TRUE((cxx14::ratio<5>::den == 1));
	EXPECT_TRUE((cxx14::ratio<5>::num == 5));
	/* type 是归一化后的自身（[ratio] 20.4/2） */
	EXPECT_TRUE(!!(cxx14::is_same<cxx14::ratio<4, 8>::type,
			      cxx14::ratio<1, 2> >::value));
	EXPECT_TRUE(!!(cxx14::is_same<cxx14::ratio<7, -21>::type,
			      cxx14::ratio<-1, 3> >::value));
	/* 边界量级归一化（约分前不改值，只约分） */
	EXPECT_TRUE((cxx14::ratio<k_near_max, k_near_max>::num == 1));
	EXPECT_TRUE((cxx14::ratio<k_near_max, k_near_max>::den == 1));
}

/* ------------------------------------------------------------------------- */
/* 2. 定宽类型面：intmax_t/uintmax_t/int64_t/uint64_t（契约 #9，B 类）       */
/* ------------------------------------------------------------------------- */
TEST(ChronoRatio, IntmaxWidths)
{
	EXPECT_TRUE((sizeof(cxx14::intmax_t) == 8));
	EXPECT_TRUE((sizeof(cxx14::uintmax_t) == 8));
	EXPECT_TRUE((sizeof(cxx14::int64_t) == 8));
	EXPECT_TRUE((sizeof(cxx14::uint64_t) == 8));
	EXPECT_TRUE((cxx14::intmax_t(-1) < cxx14::intmax_t(0)));
	EXPECT_TRUE((cxx14::uintmax_t(0) < cxx14::uintmax_t(-1)));
	/* 极限值关系：intmax_t 最大 = uintmax_t 最大 >> 1（ratio 实现前提） */
	EXPECT_TRUE((cxx14::uintmax_t(k_intmax) == (cxx14::uintmax_t(-1) >> 1)));
}

/* ------------------------------------------------------------------------- */
/* 3. SI 前缀 16 个（[ratio.si] 20.4/2）：num/den 与标准表一致               */
/* ------------------------------------------------------------------------- */
TEST(ChronoRatio, SiPrefixes)
{
	/* 小于 1 的前缀：den 精确，用比值形式避免 1e18 超 int 可表示范围 */
	EXPECT_TRUE((cxx14::atto::num == 1));
	EXPECT_TRUE((cxx14::femto::num == 1));
	EXPECT_TRUE((cxx14::pico::num == 1));
	EXPECT_TRUE((cxx14::nano::num == 1));
	EXPECT_TRUE((cxx14::micro::num == 1));
	EXPECT_TRUE((cxx14::milli::num == 1));
	EXPECT_TRUE((cxx14::centi::num == 1));
	EXPECT_TRUE((cxx14::deci::num == 1));
	EXPECT_TRUE((bool)(cxx14::atto::den == big_1e18()));
	EXPECT_TRUE((bool)(cxx14::femto::den == cxx14::intmax_t(1000000000)
			   * cxx14::intmax_t(1000000)));
	/* 1e12 不能写成整型字面量：32 位 long 下 1000000000000 会退化为 long long
	 * 扩展（-std=c++98 -pedantic 报 -Wlong-long，-Werror 下编译失败）→ 拆成
	 * intmax_t 乘法（C++98 可移植写法，与上面 femto/peta 的写法一致）。 */
	EXPECT_TRUE((cxx14::pico::den
		     == cxx14::intmax_t(1000000) * cxx14::intmax_t(1000000)));
	EXPECT_TRUE((cxx14::nano::den == 1000000000));
	EXPECT_TRUE((cxx14::micro::den == 1000000));
	EXPECT_TRUE((cxx14::milli::den == 1000));
	EXPECT_TRUE((cxx14::centi::den == 100));
	EXPECT_TRUE((cxx14::deci::den == 10));
	/* 大于 1 的前缀 */
	EXPECT_TRUE((cxx14::deca::num == 10));
	EXPECT_TRUE((cxx14::deca::den == 1));
	EXPECT_TRUE((cxx14::hecto::num == 100));
	EXPECT_TRUE((cxx14::kilo::num == 1000));
	EXPECT_TRUE((cxx14::mega::num == 1000000));
	EXPECT_TRUE((cxx14::giga::num == 1000000000));
	EXPECT_TRUE((bool)(cxx14::tera::num
			   == cxx14::intmax_t(1000000) * cxx14::intmax_t(1000000)));
	EXPECT_TRUE((bool)(cxx14::peta::num == cxx14::intmax_t(1000000)
			   * cxx14::intmax_t(1000000000)));
	EXPECT_TRUE((cxx14::exa::num == big_1e18()));
	EXPECT_TRUE((cxx14::exa::den == 1));
	/* 前缀间关系：exa/giga = 1e9 */
	EXPECT_TRUE((cxx14::ratio_divide<cxx14::exa, cxx14::giga>::num == 1000000000));
	EXPECT_TRUE((cxx14::ratio_divide<cxx14::exa, cxx14::giga>::den == 1));
}

/* ------------------------------------------------------------------------- */
/* 4. 比较 6 个（[ratio.comparison] 20.4/4）：正/负/零/边界                   */
/* ------------------------------------------------------------------------- */
TEST(ChronoRatio, Comparisons)
{
	EXPECT_TRUE(!!(cxx14::ratio_equal<cxx14::ratio<1, 2>,
			    cxx14::ratio<2, 4> >::value));
	EXPECT_TRUE(!!(!cxx14::ratio_equal<cxx14::ratio<1, 2>,
			     cxx14::ratio<1, 3> >::value));
	EXPECT_TRUE(!!(cxx14::ratio_not_equal<cxx14::ratio<1, 2>,
				cxx14::ratio<1, 3> >::value));
	EXPECT_TRUE(!!(cxx14::ratio_less<cxx14::ratio<1, 3>,
			   cxx14::ratio<2, 3> >::value));
	EXPECT_TRUE(!!(!cxx14::ratio_less<cxx14::ratio<2, 3>,
			    cxx14::ratio<1, 3> >::value));
	/* 负数比较走符号分派 */
	EXPECT_TRUE(!!(cxx14::ratio_less<cxx14::ratio<-3, 2>,
			   cxx14::ratio<-1, 2> >::value));
	EXPECT_TRUE(!!(cxx14::ratio_less<cxx14::ratio<-3, 2>,
			   cxx14::ratio<1, -1000> >::value));
	EXPECT_TRUE(!!(cxx14::ratio_less<cxx14::ratio<-1, 2>,
			   cxx14::ratio<0> >::value));
	EXPECT_TRUE(!!(cxx14::ratio_less<cxx14::ratio<0>,
			   cxx14::ratio<1, 1000> >::value));
	/* 边界量级：不因中间乘法溢出而误判（任意精度比较） */
	EXPECT_TRUE(!!(cxx14::ratio_less<cxx14::ratio<k_near_max, 5>,
			   cxx14::ratio<k_intmax, 5> >::value));
	EXPECT_TRUE(!!(cxx14::ratio_less<cxx14::ratio<k_intmax, k_near_max>,
			   cxx14::ratio<k_intmax, k_intmax - 2> >::value));
	/* less_equal/greater/greater_equal 语义 */
	EXPECT_TRUE(!!(cxx14::ratio_less_equal<cxx14::ratio<1, 2>,
				 cxx14::ratio<2, 4> >::value));
	EXPECT_TRUE(!!(cxx14::ratio_less_equal<cxx14::ratio<1, 3>,
				 cxx14::ratio<1, 2> >::value));
	EXPECT_TRUE(!!(cxx14::ratio_greater<cxx14::ratio<3, 4>,
			      cxx14::ratio<1, 4> >::value));
	EXPECT_TRUE(!!(cxx14::ratio_greater_equal<cxx14::ratio<3, 4>,
				    cxx14::ratio<1, 2> >::value));
	EXPECT_TRUE(!!(!cxx14::ratio_greater_equal<cxx14::ratio<1, 4>,
			     cxx14::ratio<3, 4> >::value));
}

/* ------------------------------------------------------------------------- */
/* 5. 四则：精确值、约分、::type 身份（[ratio.arithmetic] 20.4/3）           */
/* ------------------------------------------------------------------------- */
TEST(ChronoRatio, Arithmetic)
{
	/* ratio_add */
	EXPECT_TRUE((cxx14::ratio_add<cxx14::ratio<1, 3>,
				cxx14::ratio<1, 6> >::num == 1));
	EXPECT_TRUE((cxx14::ratio_add<cxx14::ratio<1, 3>,
				cxx14::ratio<1, 6> >::den == 2));
	EXPECT_TRUE((cxx14::ratio_add<cxx14::ratio<1, 1000>,
				cxx14::ratio<1, 1000000> >::num == 1001));
	EXPECT_TRUE((cxx14::ratio_add<cxx14::ratio<1, 1000>,
				cxx14::ratio<1, 1000000> >::den == 1000000));
	EXPECT_TRUE((cxx14::ratio_add<cxx14::ratio<-1, 3>,
				cxx14::ratio<-1, 6> >::num == -1));
	EXPECT_TRUE((cxx14::ratio_add<cxx14::ratio<-1, 3>,
				cxx14::ratio<-1, 6> >::den == 2));
	EXPECT_TRUE((cxx14::ratio_add<cxx14::ratio<1, 2>,
				cxx14::ratio<-1, 3> >::num == 1));
	EXPECT_TRUE((cxx14::ratio_add<cxx14::ratio<1, 2>,
				cxx14::ratio<-1, 3> >::den == 6));
	EXPECT_TRUE((cxx14::ratio_add<cxx14::ratio<0>, cxx14::ratio<0> >::num == 0));
	/* ratio_subtract */
	EXPECT_TRUE((cxx14::ratio_subtract<cxx14::ratio<1, 2>,
				cxx14::ratio<1, 3> >::num == 1));
	EXPECT_TRUE((cxx14::ratio_subtract<cxx14::ratio<1, 2>,
				cxx14::ratio<1, 3> >::den == 6));
	EXPECT_TRUE((cxx14::ratio_subtract<cxx14::ratio<1, 1000>,
				cxx14::ratio<1, 1> >::num == -999));
	EXPECT_TRUE((cxx14::ratio_subtract<cxx14::ratio<1, 1000>,
				cxx14::ratio<1, 1> >::den == 1000));
	EXPECT_TRUE((cxx14::ratio_subtract<cxx14::ratio<1, 2>,
				cxx14::ratio<1, 2> >::num == 0));
	EXPECT_TRUE((cxx14::ratio_subtract<cxx14::ratio<1, 2>,
				cxx14::ratio<1, 2> >::den == 1));
	EXPECT_TRUE((cxx14::ratio_subtract<cxx14::ratio<-1, 3>,
				cxx14::ratio<-1, 6> >::num == -1));
	/* ratio_multiply */
	EXPECT_TRUE((cxx14::ratio_multiply<cxx14::ratio<2, 3>,
				cxx14::ratio<3, 4> >::num == 1));
	EXPECT_TRUE((cxx14::ratio_multiply<cxx14::ratio<2, 3>,
				cxx14::ratio<3, 4> >::den == 2));
	EXPECT_TRUE((cxx14::ratio_multiply<cxx14::ratio<-2, 3>,
				cxx14::ratio<3, 4> >::num == -1));
	EXPECT_TRUE((cxx14::ratio_multiply<cxx14::ratio<-2, 3>,
				cxx14::ratio<3, 4> >::den == 2));
	EXPECT_TRUE((cxx14::ratio_multiply<cxx14::ratio<0>,
				cxx14::ratio<1, 3> >::num == 0));
	EXPECT_TRUE((cxx14::ratio_multiply<cxx14::ratio<1000000000, 1>,
				cxx14::ratio<1000000, 1> >::num
		     == cxx14::intmax_t(1000000000) * cxx14::intmax_t(1000000)));
	/* ratio_divide */
	EXPECT_TRUE((cxx14::ratio_divide<cxx14::ratio<1, 2>,
				cxx14::ratio<1, 4> >::num == 2));
	EXPECT_TRUE((cxx14::ratio_divide<cxx14::ratio<1, 2>,
				cxx14::ratio<1, 4> >::den == 1));
	EXPECT_TRUE((cxx14::ratio_divide<cxx14::ratio<1, 1000>,
				cxx14::ratio<1, 1000000> >::num == 1000));
	EXPECT_TRUE((cxx14::ratio_divide<cxx14::ratio<1, 1000>,
				cxx14::ratio<1, 1000000> >::den == 1));
	EXPECT_TRUE((cxx14::ratio_divide<cxx14::ratio<-1, 2>,
				cxx14::ratio<1, 4> >::num == -2));
	/* ::type 与 ::num/::den 一致（C++98 用同构类模板模拟 alias template） */
	EXPECT_TRUE(!!(cxx14::is_same<cxx14::ratio_add<cxx14::ratio<1, 3>,
			      cxx14::ratio<1, 6> >::type,
			      cxx14::ratio<1, 2> >::value));
	EXPECT_TRUE(!!(cxx14::is_same<cxx14::ratio_multiply<cxx14::ratio<2, 3>,
			      cxx14::ratio<3, 4> >::type,
			      cxx14::ratio<1, 2> >::value));
	/* 运算结果可继续参与运算（ratio_* 继承关系/嵌套） */
	{
		typedef cxx14::ratio_add<cxx14::ratio<1, 2>,
					 cxx14::ratio<1, 2> > __sum;
		EXPECT_TRUE((cxx14::ratio_subtract<__sum,
				 cxx14::ratio<1, 1> >::num == 0));
	}
}

/* ------------------------------------------------------------------------- */
/* 6. ratio_add/subtract 大整数路径（任意精度中间量）                        */
/*                                                                           */
/* 契约（§1.1 #4/#5）：只在最终结果不可表示时拒绝；中间量超 intmax_t 但最终   */
/* 可表示的实例必须接受（与 GCC 6.4 <ratio> 原文及 std::ratio 一致）。        */
/* ------------------------------------------------------------------------- */
TEST(ChronoRatio, AddSubtractBigIntegerBoundary)
{
	/* max/1 + (-max/2) = max/2：中间量 2*max 超宽 */
	typedef cxx14::ratio_add<cxx14::ratio<k_intmax, 1>,
				 cxx14::ratio<-k_intmax, 2> > __a;
	EXPECT_TRUE((__a::num == k_intmax));
	EXPECT_TRUE((__a::den == 2));
	/* max/2 + max/2 = max/1 */
	typedef cxx14::ratio_add<cxx14::ratio<k_intmax, 2>,
				 cxx14::ratio<k_intmax, 2> > __b;
	EXPECT_TRUE((__b::num == k_intmax));
	EXPECT_TRUE((__b::den == 1));
	/* max/3 + max/6 = max/2 */
	typedef cxx14::ratio_add<cxx14::ratio<k_intmax, 3>,
				 cxx14::ratio<k_intmax, 6> > __c;
	EXPECT_TRUE((__c::num == k_intmax));
	EXPECT_TRUE((__c::den == 2));
	/* max/5 - max/10 = max/10 */
	typedef cxx14::ratio_subtract<cxx14::ratio<k_intmax, 5>,
				      cxx14::ratio<k_intmax, 10> > __d;
	EXPECT_TRUE((__d::num == k_intmax));
	EXPECT_TRUE((__d::den == 10));
	/* max/2 - max/3 = max/6 */
	typedef cxx14::ratio_subtract<cxx14::ratio<k_intmax, 2>,
				      cxx14::ratio<k_intmax, 3> > __e;
	EXPECT_TRUE((__e::num == k_intmax));
	EXPECT_TRUE((__e::den == 6));
	/* 负数分支：-max/2 + -max/2 = -max/1 */
	typedef cxx14::ratio_add<cxx14::ratio<-k_intmax, 2>,
				 cxx14::ratio<-k_intmax, 2> > __f;
	EXPECT_TRUE((__f::num == -k_intmax));
	EXPECT_TRUE((__f::den == 1));
	/* 异号：-max/1 + max/2 = -max/2 */
	typedef cxx14::ratio_add<cxx14::ratio<-k_intmax, 1>,
				 cxx14::ratio<k_intmax, 2> > __g;
	EXPECT_TRUE((__g::num == -k_intmax));
	EXPECT_TRUE((__g::den == 2));
	/* 零参与：0 + max/2 = max/2 */
	typedef cxx14::ratio_add<cxx14::ratio<0>,
				 cxx14::ratio<k_intmax, 2> > __h;
	EXPECT_TRUE((__h::num == k_intmax));
	EXPECT_TRUE((__h::den == 2));
	/* 相减归零：max/7 - max/7 = 0/1 */
	typedef cxx14::ratio_subtract<cxx14::ratio<k_intmax, 7>,
				      cxx14::ratio<k_intmax, 7> > __i;
	EXPECT_TRUE((__i::num == 0));
	EXPECT_TRUE((__i::den == 1));
	/* 最大结果 = max/1（max - max/2 - max/2 逐步） */
	typedef cxx14::ratio_subtract<cxx14::ratio<k_intmax, 1>,
				      cxx14::ratio<k_intmax, 2> > __j;
	EXPECT_TRUE((__j::num == k_intmax));
	EXPECT_TRUE((__j::den == 2));
}

/* ------------------------------------------------------------------------- */
/* 7. static 数据成员 ODR（BUG-CHRONO-002 回归面；-O0 取址链接）             */
/* ------------------------------------------------------------------------- */
TEST(ChronoRatio, StaticMembersHaveOutOfClassDefinitions)
{
	/* 取地址是 ODR-use：没有类外定义时 -O0 链接失败 */
	const cxx14::intmax_t *pnum = &cxx14::ratio<1, 2>::num;
	const cxx14::intmax_t *pden = &cxx14::ratio<1, 2>::den;
	EXPECT_TRUE((*pnum == 1));
	EXPECT_TRUE((*pden == 2));
	/* 绑定 const 引用同样是 ODR-use */
	const cxx14::intmax_t &rnum = cxx14::ratio<7, -21>::num;
	const cxx14::intmax_t &rden = cxx14::ratio<7, -21>::den;
	EXPECT_TRUE((rnum == -1));
	EXPECT_TRUE((rden == 3));
	/* ratio_* 的 num/den 同样被 ODR-use */
	const cxx14::intmax_t *padd = &cxx14::ratio_add<cxx14::ratio<1, 3>,
							cxx14::ratio<1, 6> >::num;
	const cxx14::intmax_t *pmul = &cxx14::ratio_multiply<cxx14::ratio<2, 3>,
							     cxx14::ratio<3, 4> >::den;
	EXPECT_TRUE((*padd == 1));
	EXPECT_TRUE((*pmul == 2));
	/* 取址类型必须是 const intmax_t*（不是临时/代理对象） */
	EXPECT_TRUE((sizeof(*pnum) == sizeof(cxx14::intmax_t)));
}

// ---------------------------------------------------------------------------
// 补强 hunt2 变异真空洞：ratio/duration 编译期判据边界（chrono.hpp:169/173/209/420）
// ---------------------------------------------------------------------------
namespace
{

template <bool _B>
struct ChronoStaticAssert;
template <>
struct ChronoStaticAssert<true>
{
  typedef int type;
};

} // namespace

// 转换约束真值组合表：A && (B || C) / A || (B && C) 在 A=false 行必须为 false/true
typedef ChronoStaticAssert<
    (cxx14::chrono::__duration_convert_ok<false, true, true>::value
     == false)>::type chrono_check_convert_ok_false_row;
typedef ChronoStaticAssert<
    (cxx14::chrono::__duration_convert_ok<true, true, false>::value
     == true)>::type chrono_check_convert_ok_true_row;
typedef ChronoStaticAssert<
    (cxx14::chrono::__duration_dur_convert_ok<false, true, false>::value
     == false)>::type chrono_check_dur_convert_ok_false_row;
typedef ChronoStaticAssert<
    (cxx14::chrono::__duration_dur_convert_ok<true, false, false>::value
     == true)>::type chrono_check_dur_convert_ok_second_row;
typedef ChronoStaticAssert<
    (cxx14::chrono::__is_ratio<cxx14::ratio<1, 2> >::value == true)>::type
    chrono_check_is_ratio_true;
typedef ChronoStaticAssert<
    (cxx14::chrono::__is_ratio<int>::value == false)>::type
    chrono_check_is_ratio_false;

TEST(ChronoRatio, MutationGapTraitTruthTables)
{
  // 先做静态真值表（上方 typedef 已在编译期断言）；运行时用局部常量观测，
  // 避免直接 ODR 使用静态 const 成员。
  const bool __cv1
      = cxx14::chrono::__duration_convert_ok<false, true, true>::value;
  const bool __cv2
      = cxx14::chrono::__duration_convert_ok<true, true, false>::value;
  const bool __cv3
      = cxx14::chrono::__duration_dur_convert_ok<false, true, false>::value;
  const bool __cv4
      = cxx14::chrono::__duration_dur_convert_ok<true, false, false>::value;
  const bool __isr1 = cxx14::chrono::__is_ratio<cxx14::ratio<1, 2> >::value;
  const bool __isr2 = cxx14::chrono::__is_ratio<int>::value;
  EXPECT_FALSE(__cv1);
  EXPECT_TRUE(__cv2);
  EXPECT_FALSE(__cv3);
  EXPECT_TRUE(__cv4);
  EXPECT_TRUE(__isr1);
  EXPECT_FALSE(__isr2);
}
