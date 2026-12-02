// src/tests/unit/chrono/chrono_ratio_test.cpp
// cxx14/chrono 模块自测 TU：<ratio> + <chrono> 的纯 C++98 实现（GCC 6.4
// libstdc++ C++14 源码改造），GCC 4.4.7 / GCC 9.1.1 / GCC 15 下都要零告警
// 编译运行。
//
// 覆盖：
//   1) ratio：约分/符号、num/den/type、SI 前缀别名、比较（含负数）、
//      ratio_add/subtract/multiply/divide 的精确值；**大整数路径边界**
//      （中间量超出 intmax_t、最终结果可表示时必须接受——与 GCC 6.4 原文的
//      __big_mul/__big_add/__big_sub/__big_div 任意精度中间计算一致）；
//   2) duration：构造/观察/算术/复合赋值/自增自减/取模、duration_values、
//      treat_as_floating_point、rep/period、隐式与显式转换约束、
//      duration_cast 的截断语义（含负数）；
//   3) common_type：duration/time_point 的 20.11.4.3 特化（period 取
//      gcd/lcm、rep 取公共类型）；
//   4) time_point：构造、time_since_epoch、算术、比较、time_point_cast、min/max；
//   5) clocks：system_clock（now/to_time_t/from_time_t 往返）、high_resolution_clock
//      别名、is_steady；steady_clock（多采样单调性）**仅在
//      CXX14_CHRONO_HAS_STEADY_CLOCK == 1 时**测试——无单调时钟平台它不存在
//      （C 类诚实降级，不拿墙钟冒充 is_steady）；
//   6) C++14 差分（仅当本 TU 以 C++14 编译器模式重编时启用）：
//      与真实 std::chrono/std::ratio 的 duration_cast 6x6 换算表、混合算术、
//      time_point_cast、ratio_* 结果、ratio_add/subtract 边界实例、common_type
//      语义、时钟 is_steady 逐一比对（el6 g++-9 -std=c++14 实测入口）。
//
// 编译（el6）：g++ -std=c++98 -O2 -pthread -Wall -Wextra -pedantic
//              -I src/include src/tests/unit/chrono/chrono_ratio_test.cpp -o t && ./t
// 差分模式：  /usr/local/bin/g++-9 -std=c++14 ...（同上，含 <chrono> 差分）
// 降级模式：  g++ -std=c++98 -DCXX14_CHRONO_HAS_STEADY_CLOCK=0 ...（本 TU 跳过
//              steady_clock 用例；负向用例 neg_chrono_steady_clock_no_monotonic
//              验证此时 steady_clock 类型确实不存在）
//
// 约定：断言统一用 gtest 的 EXPECT_TRUE((表达式))——表达式多包一层括号，避免
// 模板实参里的逗号在 EXPECT_TRUE 宏参数解析阶段被拆成多参数；差分表格宏内部同理。

#include <gtest/gtest.h>
#include <cxx14/chrono/chrono.hpp>

#include <cstdio>

#if __cplusplus >= 201103L
# include <chrono>
# include <ratio>
# include <type_traits>
# define CXX14_CHRONO_HAVE_STD_DIFF 1
#endif

namespace
{


// 10^18 / 10^15 / 10^12 / intmax_t 边界：用乘法组合构造，避免在测试代码里
// 直接写超长整型字面量（C++98 -pedantic 在 LLP64 上会告警）。
cxx14::intmax_t
big_1e18()
{
  const cxx14::intmax_t __b = cxx14::intmax_t(1000000000);
  return __b * __b;
}

cxx14::intmax_t
big_1e15()
{
  return cxx14::intmax_t(1000000) * cxx14::intmax_t(1000000000);
}

cxx14::intmax_t
big_1e12()
{
  return cxx14::intmax_t(1000) * cxx14::intmax_t(1000000000);
}

cxx14::intmax_t
imax()
{
  return cxx14::intmax_t(cxx14::uint64_t(-1) >> 1);
}

// 编译期 intmax_t 边界常量（供 ratio<> 模板实参使用）。
const cxx14::intmax_t k_intmax = cxx14::intmax_t(cxx14::uint64_t(-1) >> 1);
const cxx14::intmax_t k_near_max = k_intmax - 1;

template<typename _Rep>
cxx14::intmax_t
as_int(const _Rep& __v)
{
  return cxx14::intmax_t(__v);
}

struct TestClock
{
  typedef cxx14::chrono::milliseconds duration;
  static const bool is_steady = false;
};

// ---------------------------------------------------------------------------
// 1. <ratio>：约分/符号/前缀/比较/四则
// ---------------------------------------------------------------------------
TEST(ChronoRatio, ratio)
{
  // 约分与符号（GCC <ratio> 文档示例：ratio<7,-21> 的 num=-1、den=3）
  EXPECT_TRUE((cxx14::ratio<7, -21>::num == -1));
  EXPECT_TRUE((cxx14::ratio<7, -21>::den == 3));
  EXPECT_TRUE((cxx14::ratio<4, 8>::num == 1));
  EXPECT_TRUE((cxx14::ratio<4, 8>::den == 2));
  EXPECT_TRUE((cxx14::ratio<-4, 8>::num == -1));
  EXPECT_TRUE((cxx14::ratio<-4, -8>::num == 1));
  EXPECT_TRUE((cxx14::ratio<0, 5>::num == 0));
  EXPECT_TRUE((cxx14::ratio<0, 5>::den == 1));
  EXPECT_TRUE((cxx14::ratio<5>::den == 1));

  // num/den/type（type 是归一化后的同名 ratio）
  EXPECT_TRUE(!!(cxx14::is_same<cxx14::ratio<4, 8>::type,
			      cxx14::ratio<1, 2> >::value));

  // SI 前缀别名（GCC 6.4 <ratio> 的全部 16 个）
  EXPECT_TRUE((cxx14::atto::num == 1 && cxx14::atto::den == big_1e18()));
  EXPECT_TRUE((cxx14::femto::den == big_1e15()));
  EXPECT_TRUE((cxx14::pico::den == big_1e12()));
  EXPECT_TRUE((cxx14::nano::den == 1000000000));
  EXPECT_TRUE((cxx14::micro::den == 1000000));
  EXPECT_TRUE((cxx14::milli::den == 1000));
  EXPECT_TRUE((cxx14::centi::den == 100));
  EXPECT_TRUE((cxx14::deci::den == 10));
  EXPECT_TRUE((cxx14::deca::num == 10));
  EXPECT_TRUE((cxx14::hecto::num == 100));
  EXPECT_TRUE((cxx14::kilo::num == 1000));
  EXPECT_TRUE((cxx14::mega::num == 1000000));
  EXPECT_TRUE((cxx14::giga::num == 1000000000));
  EXPECT_TRUE((cxx14::tera::num == big_1e12()));
  EXPECT_TRUE((cxx14::peta::num == big_1e15()));
  EXPECT_TRUE((cxx14::exa::num == big_1e18()));

  // 比较：正数/负数/零/边界量级（负数走 __ratio_less_impl 的符号分派）
  EXPECT_TRUE(!!(cxx14::ratio_equal<cxx14::ratio<1, 2>,
				  cxx14::ratio<2, 4> >::value));
  EXPECT_TRUE(!!(cxx14::ratio_not_equal<cxx14::ratio<1, 2>,
				      cxx14::ratio<1, 3> >::value));
  EXPECT_TRUE(!!(cxx14::ratio_less<cxx14::ratio<1, 3>,
				 cxx14::ratio<2, 3> >::value));
  EXPECT_TRUE((!cxx14::ratio_less<cxx14::ratio<2, 3>,
				  cxx14::ratio<1, 3> >::value));
  EXPECT_TRUE(!!(cxx14::ratio_less<cxx14::ratio<-3, 2>,
				 cxx14::ratio<-1, 2> >::value));
  EXPECT_TRUE(!!(cxx14::ratio_less<cxx14::ratio<-3, 2>,
				 cxx14::ratio<1, -1000> >::value));
  EXPECT_TRUE(!!(cxx14::ratio_less<cxx14::ratio<k_near_max, 5>,
				 cxx14::ratio<k_intmax, 5> >::value));
  EXPECT_TRUE(!!(cxx14::ratio_less_equal<cxx14::ratio<1, 2>,
				       cxx14::ratio<2, 4> >::value));
  EXPECT_TRUE(!!(cxx14::ratio_greater<cxx14::ratio<3, 4>,
				    cxx14::ratio<1, 4> >::value));
  EXPECT_TRUE(!!(cxx14::ratio_greater_equal<cxx14::ratio<3, 4>,
					  cxx14::ratio<1, 2> >::value));

  // 四则：精确值与约分（同分母/异分母/负数/SI 量级）
  EXPECT_TRUE((cxx14::ratio_add<cxx14::ratio<1, 3>,
				cxx14::ratio<1, 6> >::num == 1));
  EXPECT_TRUE((cxx14::ratio_add<cxx14::ratio<1, 3>,
				cxx14::ratio<1, 6> >::den == 2));
  EXPECT_TRUE((cxx14::ratio_add<cxx14::ratio<1, 1000>,
				cxx14::ratio<1, 1000000> >::num == 1001));
  EXPECT_TRUE((cxx14::ratio_add<cxx14::ratio<1, 1000>,
				cxx14::ratio<1, 1000000> >::den == 1000000));
  EXPECT_TRUE((cxx14::ratio_add<cxx14::peta, cxx14::giga>::num
	       == big_1e15() + 1000000000));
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
  EXPECT_TRUE((cxx14::ratio_multiply<cxx14::ratio<2, 3>,
				     cxx14::ratio<3, 4> >::num == 1));
  EXPECT_TRUE((cxx14::ratio_multiply<cxx14::ratio<2, 3>,
				     cxx14::ratio<3, 4> >::den == 2));
  EXPECT_TRUE((cxx14::ratio_multiply<cxx14::ratio<-2, 3>,
				     cxx14::ratio<3, 4> >::num == -1));
  EXPECT_TRUE((cxx14::ratio_multiply<cxx14::ratio<1000000000, 1>,
				     cxx14::ratio<1000000, 1> >::num
	       == big_1e15()));
  EXPECT_TRUE((cxx14::ratio_divide<cxx14::ratio<1, 2>,
				   cxx14::ratio<1, 4> >::num == 2));
  EXPECT_TRUE((cxx14::ratio_divide<cxx14::ratio<1, 2>,
				   cxx14::ratio<1, 4> >::den == 1));
  EXPECT_TRUE((cxx14::ratio_divide<cxx14::ratio<1, 1000>,
				   cxx14::ratio<1, 1000000> >::num == 1000));
  EXPECT_TRUE((cxx14::ratio_divide<cxx14::ratio<1, 1000>,
				   cxx14::ratio<1, 1000000> >::den == 1));
  // ::type 与 ::num/::den 一致（ratio_* 用同构类模板模拟 alias template）
  EXPECT_TRUE(!!(cxx14::is_same<cxx14::ratio_add<cxx14::ratio<1, 3>,
				cxx14::ratio<1, 6> >::type,
				cxx14::ratio<1, 2> >::value));
}

// ---------------------------------------------------------------------------
// 1b. ratio_add/subtract 大整数路径边界（任意精度中间量语义）
//
// 与 GCC 6.4 原文一致：非负分支的分子/分母用 __big_mul/__big_add/__big_sub/
// __big_div 以任意精度计算，只在**最终结果**的 num/den 超出 intmax_t 时报
// "overflow in addition"。因此"中间乘积超过 intmax_t 但最终结果可表示"的实例
// 必须被接受（标准库 std::ratio 同样接受；这些值已与 std 差分核对）。
// ---------------------------------------------------------------------------
TEST(ChronoRatio, ratio_big_arith_boundary)
{
  // max/1 + (-max/2) = max/2：中间量 2*max 超出 intmax_t。
  typedef cxx14::ratio_add<cxx14::ratio<k_intmax, 1>,
			   cxx14::ratio<-k_intmax, 2> > __a;
  EXPECT_TRUE((__a::num == k_intmax));
  EXPECT_TRUE((__a::den == 2));

  // max/2 + max/2 = max/1：中间分子 2*max 超宽。
  typedef cxx14::ratio_add<cxx14::ratio<k_intmax, 2>,
			   cxx14::ratio<k_intmax, 2> > __b;
  EXPECT_TRUE((__b::num == k_intmax));
  EXPECT_TRUE((__b::den == 1));

  // max/3 + max/6 = max/2：中间量 6*max / 3*max 超宽。
  typedef cxx14::ratio_add<cxx14::ratio<k_intmax, 3>,
			   cxx14::ratio<k_intmax, 6> > __c;
  EXPECT_TRUE((__c::num == k_intmax));
  EXPECT_TRUE((__c::den == 2));

  // max/5 - max/10 = max/10（减法分支的大整数差）。
  typedef cxx14::ratio_subtract<cxx14::ratio<k_intmax, 5>,
				cxx14::ratio<k_intmax, 10> > __d;
  EXPECT_TRUE((__d::num == k_intmax));
  EXPECT_TRUE((__d::den == 10));

  // max/2 - max/3 = max/6：中间量 3*max、2*max 超宽，最终可表示。
  typedef cxx14::ratio_subtract<cxx14::ratio<k_intmax, 2>,
				cxx14::ratio<k_intmax, 3> > __e;
  EXPECT_TRUE((__e::num == k_intmax));
  EXPECT_TRUE((__e::den == 6));

  // 负数分支：-max/2 + -max/2 = -max/1（符号分派 + 大整数路径）。
  typedef cxx14::ratio_add<cxx14::ratio<-k_intmax, 2>,
			   cxx14::ratio<-k_intmax, 2> > __f;
  EXPECT_TRUE((__f::num == -k_intmax));
  EXPECT_TRUE((__f::den == 1));

  // -max/1 + max/2 = -max/2（异号、负方绝对值大）。
  typedef cxx14::ratio_add<cxx14::ratio<-k_intmax, 1>,
			   cxx14::ratio<k_intmax, 2> > __g;
  EXPECT_TRUE((__g::num == -k_intmax));
  EXPECT_TRUE((__g::den == 2));

  // 零参与：0 + max/2 = max/2。
  typedef cxx14::ratio_add<cxx14::ratio<0>,
			   cxx14::ratio<k_intmax, 2> > __h;
  EXPECT_TRUE((__h::num == k_intmax));
  EXPECT_TRUE((__h::den == 2));

  // max/7 - max/7 = 0/1。
  typedef cxx14::ratio_subtract<cxx14::ratio<k_intmax, 7>,
				cxx14::ratio<k_intmax, 7> > __i;
  EXPECT_TRUE((__i::num == 0));
  EXPECT_TRUE((__i::den == 1));

  // 普通量级回归（确保大整数路径没有改变常规行为）。
  EXPECT_TRUE((cxx14::ratio_add<cxx14::ratio<-1, 3>,
				cxx14::ratio<-1, 6> >::num == -1));
  EXPECT_TRUE((cxx14::ratio_add<cxx14::ratio<-1, 3>,
				cxx14::ratio<-1, 6> >::den == 2));
}

// ---------------------------------------------------------------------------
// 2. duration：构造/观察/算术/转换/特殊值
// ---------------------------------------------------------------------------
TEST(ChronoRatio, duration)
{
  using cxx14::chrono::hours;
  using cxx14::chrono::microseconds;
  using cxx14::chrono::milliseconds;
  using cxx14::chrono::minutes;
  using cxx14::chrono::nanoseconds;
  using cxx14::chrono::seconds;

  // rep/period 类型面（GCC 6.4 的别名都是 duration<int64_t, ...>）
  EXPECT_TRUE((sizeof(seconds::rep) == 8));
  EXPECT_TRUE(!!(cxx14::is_same<seconds::period, cxx14::ratio<1> >::value));
  EXPECT_TRUE(!!(cxx14::is_same<milliseconds::period, cxx14::milli>::value));
  EXPECT_TRUE(!!(cxx14::is_same<minutes::period, cxx14::ratio<60> >::value));
  EXPECT_TRUE(!!(cxx14::is_same<hours::period, cxx14::ratio<3600> >::value));
  EXPECT_TRUE(!!(cxx14::is_same<nanoseconds::rep, cxx14::int64_t>::value));

  // 构造与 count
  seconds s(3);
  EXPECT_TRUE((s.count() == 3));
  EXPECT_TRUE((seconds().count() == 0));	// 默认构造零初始化（见文档）
  EXPECT_TRUE((milliseconds(1500).count() == 1500));
  EXPECT_TRUE((cxx14::chrono::duration<double, cxx14::milli>(1.5).count()
	       == 1.5));

  // 算术
  EXPECT_TRUE(((s + seconds(4)).count() == 7));
  EXPECT_TRUE(((s - seconds(5)).count() == -2));
  EXPECT_TRUE(((s * 3).count() == 9));
  EXPECT_TRUE(((3 * s).count() == 9));
  EXPECT_TRUE(((s / 2).count() == 1));
  EXPECT_TRUE(((-s).count() == -3));
  EXPECT_TRUE(((+s).count() == 3));
  EXPECT_TRUE(((s % seconds(2)).count() == 1));
  EXPECT_TRUE(((s / seconds(2)) == 1));

  // 复合赋值/自增自减
  seconds acc(0);
  acc += seconds(2);
  acc -= seconds(1);
  acc *= 5;
  acc /= 5;
  acc %= seconds(2);
  EXPECT_TRUE((acc == seconds(1)));
  seconds post = acc++;
  EXPECT_TRUE((post == seconds(1)));
  EXPECT_TRUE((acc == seconds(2)));
  EXPECT_TRUE(((--acc) == seconds(1)));

  // 混合单位的公共类型与比较（__duration_common_type 路径）
  EXPECT_TRUE(((milliseconds(1500) + milliseconds(500)) == seconds(2)));
  EXPECT_TRUE((seconds(1) > milliseconds(999)));
  EXPECT_TRUE((milliseconds(1500) != seconds(1)));
  EXPECT_TRUE((minutes(1) == seconds(60)));
  EXPECT_TRUE((hours(1) == minutes(60)));
  EXPECT_TRUE(((milliseconds(1) + nanoseconds(1000)) == nanoseconds(1001000)));
  EXPECT_TRUE((seconds(-1) < milliseconds(0)));

  // duration_cast：截断语义（向零取整）
  EXPECT_TRUE((cxx14::chrono::duration_cast<seconds>(milliseconds(1500))
	       .count() == 1));
  EXPECT_TRUE((cxx14::chrono::duration_cast<seconds>(milliseconds(-1500))
	       .count() == -1));
  EXPECT_TRUE((cxx14::chrono::duration_cast<milliseconds>(seconds(-1))
	       .count() == -1000));
  EXPECT_TRUE((cxx14::chrono::duration_cast<microseconds>(nanoseconds(1999))
	       .count() == 1));
  EXPECT_TRUE((cxx14::chrono::duration_cast<nanoseconds>(seconds(2)).count()
	       == as_int(2000000000)));
  EXPECT_TRUE((cxx14::chrono::duration_cast<hours>(minutes(90)).count() == 1));
  EXPECT_TRUE((cxx14::chrono::duration_cast<minutes>(hours(2)).count() == 120));

  // 浮点 rep 的 duration_cast（C++14 语义：公共 rep 乘除后截断）
  EXPECT_TRUE((cxx14::chrono::duration_cast<seconds>(
		 cxx14::chrono::duration<double, cxx14::milli>(1500.0)).count()
	       == 1));
  EXPECT_TRUE((cxx14::chrono::duration_cast<cxx14::chrono::duration<double> >(
		 milliseconds(2500)).count() == 2.5));

  // 隐式转换：无精度损失方向允许（秒→毫秒）；有损方向必须显式 duration_cast
  milliseconds from_seconds = seconds(2);
  EXPECT_TRUE((from_seconds.count() == 2000));
  cxx14::chrono::duration<double> from_ms = milliseconds(500);
  EXPECT_TRUE((from_ms.count() == 0.5));
  seconds back = cxx14::chrono::duration_cast<seconds>(milliseconds(1500));
  EXPECT_TRUE((back.count() == 1));

  // duration_values / 特殊值
  EXPECT_TRUE((seconds::zero().count() == 0));
  EXPECT_TRUE((seconds::max().count() == imax()));
  EXPECT_TRUE((seconds::min().count() == -imax() - 1));
  EXPECT_TRUE((cxx14::chrono::duration_values<seconds::rep>::zero() == 0));
  EXPECT_TRUE((cxx14::chrono::duration_values<seconds::rep>::max() > 0));
  EXPECT_TRUE((cxx14::chrono::duration_values<seconds::rep>::min() < 0));
  EXPECT_TRUE((cxx14::chrono::duration_values<
	       cxx14::chrono::duration<double>::rep>::min() < 0));

  // treat_as_floating_point 是 rep 级 trait
  EXPECT_TRUE(!!(cxx14::chrono::treat_as_floating_point<double>::value));
  EXPECT_TRUE(!!((!cxx14::chrono::treat_as_floating_point<seconds::rep>::value)));
}

// ---------------------------------------------------------------------------
// 3. common_type 特化（20.11.4.3：duration + time_point）
//
// period = ratio<gcd(num1,num2), (den1/gcd(den1,den2))*den2>，rep = 公共 rep；
// 与 C++14 标准库同一个公式（C++14 模式下另有与 std 的差分断言）。
// ---------------------------------------------------------------------------
TEST(ChronoRatio, common_type)
{
  using cxx14::chrono::hours;
  using cxx14::chrono::microseconds;
  using cxx14::chrono::milliseconds;
  using cxx14::chrono::minutes;
  using cxx14::chrono::nanoseconds;
  using cxx14::chrono::seconds;

  // 1 元形态：decay<T>（C++14 的 common_type<T>）
  EXPECT_TRUE(!!(cxx14::is_same<cxx14::common_type<seconds>::type,
			      seconds>::value));

  // 同 rep、不同 period：period 取 gcd/lcm（秒 & 毫秒 → 毫秒）
  EXPECT_TRUE(!!(cxx14::is_same<
	       cxx14::common_type<seconds, milliseconds>::type,
	       milliseconds>::value));
  EXPECT_TRUE(!!(cxx14::is_same<
	       cxx14::common_type<milliseconds, seconds>::type,
	       milliseconds>::value));
  EXPECT_TRUE(!!(cxx14::is_same<
	       cxx14::common_type<seconds, microseconds>::type,
	       microseconds>::value));
  EXPECT_TRUE(!!(cxx14::is_same<
	       cxx14::common_type<minutes, seconds>::type,
	       seconds>::value));
  EXPECT_TRUE(!!(cxx14::is_same<
	       cxx14::common_type<hours, minutes>::type,
	       minutes>::value));

  // 不同 rep：rep 取公共类型（int + double → double），period 仍取 gcd/lcm
  {
    typedef cxx14::chrono::duration<int, cxx14::centi> __centi_int;
    typedef cxx14::chrono::duration<double, cxx14::milli> __milli_double;
    typedef cxx14::common_type<__centi_int, __milli_double>::type __cm;
    EXPECT_TRUE(!!(cxx14::is_same<__cm, __milli_double>::value));
    typedef cxx14::common_type<__milli_double, __centi_int>::type __cm2;
    EXPECT_TRUE(!!(cxx14::is_same<__cm2, __milli_double>::value));
  }

  // 分子/分母都参与 gcd/约分：ratio<gcd(6,4)=2, lcm(1,1)=1> → ratio<2>
  {
    typedef cxx14::chrono::duration<int, cxx14::ratio<6> > __six;
    typedef cxx14::chrono::duration<int, cxx14::ratio<4> > __four;
    typedef cxx14::chrono::duration<int, cxx14::ratio<2> > __want;
    EXPECT_TRUE(!!(cxx14::is_same<cxx14::common_type<__six, __four>::type,
			   __want>::value));
    // ratio<gcd(3,5)=1, lcm(1,1)=1> → ratio<1>
    typedef cxx14::chrono::duration<int, cxx14::ratio<3> > __three;
    typedef cxx14::chrono::duration<int, cxx14::ratio<5> > __five;
    EXPECT_TRUE(!!(cxx14::is_same<cxx14::common_type<__three, __five>::type,
			   cxx14::chrono::duration<int> >::value));
  }

  // time_point：同 Clock、duration 取公共类型
  {
    typedef cxx14::common_type<
      cxx14::chrono::time_point<TestClock, seconds>,
      cxx14::chrono::time_point<TestClock, milliseconds> >::type __ctp;
    typedef cxx14::chrono::time_point<TestClock, milliseconds> __want;
    EXPECT_TRUE(!!(cxx14::is_same<__ctp, __want>::value));
    EXPECT_TRUE(!!(cxx14::is_same<__ctp::clock, TestClock>::value));
    EXPECT_TRUE(!!(cxx14::is_same<__ctp::duration, milliseconds>::value));
  }
}

// ---------------------------------------------------------------------------
// 4. time_point
// ---------------------------------------------------------------------------
TEST(ChronoRatio, time_point)
{
  using cxx14::chrono::milliseconds;
  using cxx14::chrono::seconds;

  typedef cxx14::chrono::time_point<TestClock, milliseconds> TP;
  EXPECT_TRUE((!TestClock::is_steady));   // 自定义 Clock 的 is_steady 可被使用
  TP tp(milliseconds(1000));
  EXPECT_TRUE((tp.time_since_epoch().count() == 1000));
  EXPECT_TRUE((TP().time_since_epoch().count() == 0));
  TP tp2 = tp + milliseconds(500);
  EXPECT_TRUE((tp2.time_since_epoch().count() == 1500));
  EXPECT_TRUE(((tp2 - tp).count() == 500));
  TP tp3 = tp;
  tp3 += milliseconds(1);
  tp3 -= milliseconds(1);
  EXPECT_TRUE((tp3 == tp));
  EXPECT_TRUE((tp2 > tp));
  EXPECT_TRUE((tp2 != tp));
  EXPECT_TRUE((tp <= tp2));
  EXPECT_TRUE((tp >= tp));
  EXPECT_TRUE(((milliseconds(500) + tp).time_since_epoch().count() == 1500));
  EXPECT_TRUE(((tp2 - milliseconds(500)).time_since_epoch().count() == 1000));
  // 跨 duration 精度的 time_point 算术：秒与毫秒混合
  EXPECT_TRUE(((tp + seconds(2)).time_since_epoch().count() == 3000));
  // time_point_cast
  EXPECT_TRUE((cxx14::chrono::time_point_cast<seconds>(tp2)
	       .time_since_epoch().count() == 1));
  // 转换构造（C++14：duration 可隐式转换时 time_point 同向可隐式转换）
  {
    typedef cxx14::chrono::time_point<TestClock, seconds> TPS;
    typedef cxx14::chrono::time_point<TestClock, milliseconds> TPM2;
    TPS tps(seconds(2));
    TPM2 tpm(tps);
    EXPECT_TRUE((tpm.time_since_epoch().count() == 2000));
    TPM2 tpm2 = tps;
    EXPECT_TRUE((tpm2 == tpm));
  }
  // min/max
  EXPECT_TRUE((TP::max() > TP::min()));
  EXPECT_TRUE((TP::min().time_since_epoch().count()
	       == cxx14::chrono::duration_values<milliseconds::rep>::min()));
}

// ---------------------------------------------------------------------------
// 5. clocks
// ---------------------------------------------------------------------------
TEST(ChronoRatio, clocks)
{
  using cxx14::chrono::duration_cast;
  using cxx14::chrono::high_resolution_clock;
  using cxx14::chrono::milliseconds;
  using cxx14::chrono::nanoseconds;
  using cxx14::chrono::seconds;
  using cxx14::chrono::system_clock;

  // steady_clock 的提供前提（C 类诚实降级，见头注释"已知边界"）：
  // 只有具备单调时钟源的平台（Windows QPC / POSIX CLOCK_MONOTONIC）才提供；
  // 本 TU 的默认构建（Linux CI = POSIX + syscall/clock_gettime）必须提供。
#if CXX14_CHRONO_HAS_STEADY_CLOCK
  EXPECT_TRUE((CXX14_CHRONO_HAS_STEADY_CLOCK == 1));
#else
  EXPECT_TRUE((CXX14_CHRONO_HAS_STEADY_CLOCK == 0));
#endif

  // 类型面
  EXPECT_TRUE(!!(cxx14::is_same<system_clock::duration, nanoseconds>::value));
  EXPECT_TRUE(!!(cxx14::is_same<high_resolution_clock, system_clock>::value));
  EXPECT_TRUE((!system_clock::is_steady));

  // system_clock::now() 是墙钟：应能映射到 2020 年之后的时间
  system_clock::time_point wall = system_clock::now();
  std::time_t now_tt = system_clock::to_time_t(wall);
  EXPECT_TRUE((now_tt > 1577836800));	// 2020-01-01T00:00:00Z
  EXPECT_TRUE((wall.time_since_epoch().count() > 0));

  // to_time_t/from_time_t 往返（秒级截断，允许 1 秒误差）
  system_clock::time_point back = system_clock::from_time_t(now_tt);
  cxx14::intmax_t delta = as_int(duration_cast<seconds>(back - wall).count());
  EXPECT_TRUE((delta >= -1 && delta <= 1));

#if CXX14_CHRONO_HAS_STEADY_CLOCK
  using cxx14::chrono::steady_clock;

  EXPECT_TRUE(!!(cxx14::is_same<steady_clock::duration, nanoseconds>::value));
  EXPECT_TRUE(!!(steady_clock::is_steady));

  // steady_clock 单调性：多采样（CLOCK_MONOTONIC / QPC 均不倒退）
  steady_clock::time_point prev = steady_clock::now();
  bool monotonic = true;
  bool non_negative_delta = true;
  for (int i = 0; i < 2000; ++i)
    {
      steady_clock::time_point cur = steady_clock::now();
      if (cur < prev)
	monotonic = false;
      if (duration_cast<nanoseconds>(cur - prev) < nanoseconds(0))
	non_negative_delta = false;
      prev = cur;
    }
  EXPECT_TRUE((monotonic));
  EXPECT_TRUE((non_negative_delta));

  // steady_clock 与 system_clock 都能参与 duration_cast/算术
  milliseconds span = duration_cast<milliseconds>(steady_clock::now()
						  - steady_clock::now());
  EXPECT_TRUE((span.count() <= 0));
  EXPECT_TRUE((steady_clock::now() >= steady_clock::time_point()));
#else
  std::printf("info: steady_clock 不可用（无单调时钟源平台，C 类诚实降级）\n");
#endif
}

// ---------------------------------------------------------------------------
// 6. 与真实 std::chrono / std::ratio 的 C++14 差分
//    （仅 C++14 模式编译：el6 `/usr/local/bin/g++-9 -std=c++14`）
// ---------------------------------------------------------------------------
#if defined(CXX14_CHRONO_HAVE_STD_DIFF)

// 换算表：同一 tick 值分别构造成 cxx14 / std duration，duration_cast 到同一
// 目标单位后比较 count。6 种标准 duration x 6 种目标 = 36 组。
#define CXX14_DIFF_CAST(FROM, TO, VAL)                                         \
  do                                                                           \
    {                                                                          \
      cxx14::chrono::FROM __cf((VAL));                                         \
      std::chrono::FROM __sf((VAL));                                           \
      EXPECT_TRUE((cxx14::chrono::duration_cast<cxx14::chrono::TO>(__cf).count()\
		   == std::chrono::duration_cast<std::chrono::TO>(__sf).count()));\
    }                                                                          \
  while (0)

#define CXX14_DIFF_ROW(FROM, VAL)                                              \
  CXX14_DIFF_CAST(FROM, nanoseconds, VAL);                                     \
  CXX14_DIFF_CAST(FROM, microseconds, VAL);                                    \
  CXX14_DIFF_CAST(FROM, milliseconds, VAL);                                    \
  CXX14_DIFF_CAST(FROM, seconds, VAL);                                         \
  CXX14_DIFF_CAST(FROM, minutes, VAL);                                         \
  CXX14_DIFF_CAST(FROM, hours, VAL)

// ratio_add/subtract 边界实例的 num/den 差分：cxx14 与 std 各有一套 ratio 类型，
// 分别实例化后比较 num/den。只比较可在两个库中同时成功实例化的实例
// （必须 overflow 的实例见负向测试）。
#define CXX14_RATIO_ADD_DIFF(A, SA, B, SB)                                     \
  do                                                                           \
    {                                                                          \
      EXPECT_TRUE((cxx14::ratio_add<A, B>::num                                \
		   == std::ratio_add<SA, SB>::num));                           \
      EXPECT_TRUE((cxx14::ratio_add<A, B>::den                                \
		   == std::ratio_add<SA, SB>::den));                           \
    }                                                                          \
  while (0)

#define CXX14_RATIO_SUB_DIFF(A, SA, B, SB)                                     \
  do                                                                           \
    {                                                                          \
      EXPECT_TRUE((cxx14::ratio_subtract<A, B>::num                           \
		   == std::ratio_subtract<SA, SB>::num));                      \
      EXPECT_TRUE((cxx14::ratio_subtract<A, B>::den                           \
		   == std::ratio_subtract<SA, SB>::den));                      \
    }                                                                          \
  while (0)

void
run_std_diff()
{
  // 36 组换算表（正值）
  CXX14_DIFF_ROW(nanoseconds, 123456789);
  CXX14_DIFF_ROW(microseconds, 123456789);
  CXX14_DIFF_ROW(milliseconds, 1234567);
  CXX14_DIFF_ROW(seconds, 1234);
  CXX14_DIFF_ROW(minutes, 1234);
  CXX14_DIFF_ROW(hours, 1234);

  // 负值/截断方向差分（向零取整）
  CXX14_DIFF_CAST(seconds, milliseconds, -1500);
  CXX14_DIFF_CAST(seconds, minutes, -90);
  CXX14_DIFF_CAST(milliseconds, seconds, -1500);
  CXX14_DIFF_CAST(nanoseconds, microseconds, -1999);
  CXX14_DIFF_CAST(microseconds, milliseconds, -1999);

  // 浮点 rep 差分
  EXPECT_TRUE((cxx14::chrono::duration_cast<cxx14::chrono::seconds>(
		cxx14::chrono::duration<double, cxx14::milli>(1500.0)).count()
	       == std::chrono::duration_cast<std::chrono::seconds>(
		  std::chrono::duration<double, std::milli>(1500.0)).count()));
  EXPECT_TRUE((cxx14::chrono::duration_cast<cxx14::chrono::duration<double> >(
		  cxx14::chrono::milliseconds(2500)).count()
	       == std::chrono::duration_cast<std::chrono::duration<double> >(
		  std::chrono::milliseconds(2500)).count()));

  // 混合 duration 算术差分（公共类型周期/表示类型）
  EXPECT_TRUE(((cxx14::chrono::seconds(1) + cxx14::chrono::milliseconds(500))
	       .count()
	       == (std::chrono::seconds(1) + std::chrono::milliseconds(500))
	       .count()));
  EXPECT_TRUE(((cxx14::chrono::minutes(2) - cxx14::chrono::seconds(30))
	       .count()
	       == (std::chrono::minutes(2) - std::chrono::seconds(30)).count()));
  EXPECT_TRUE(((cxx14::chrono::hours(1) / cxx14::chrono::minutes(7))
	       == (std::chrono::hours(1) / std::chrono::minutes(7))));
  EXPECT_TRUE(((cxx14::chrono::milliseconds(1500)
		% cxx14::chrono::seconds(1)).count()
	       == (std::chrono::milliseconds(1500)
		   % std::chrono::seconds(1)).count()));

  // ratio_* 差分（含负数与约分）
  EXPECT_TRUE((cxx14::ratio_add<cxx14::ratio<1, 3>, cxx14::ratio<1, 6> >::num
	       == std::ratio_add<std::ratio<1, 3>, std::ratio<1, 6> >::num));
  EXPECT_TRUE((cxx14::ratio_add<cxx14::ratio<1, 3>, cxx14::ratio<1, 6> >::den
	       == std::ratio_add<std::ratio<1, 3>, std::ratio<1, 6> >::den));
  EXPECT_TRUE((cxx14::ratio_subtract<cxx14::ratio<1, 2>,
				     cxx14::ratio<1, 3> >::num
	       == std::ratio_subtract<std::ratio<1, 2>,
				      std::ratio<1, 3> >::num));
  EXPECT_TRUE((cxx14::ratio_subtract<cxx14::ratio<1, 2>,
				     cxx14::ratio<1, 3> >::den
	       == std::ratio_subtract<std::ratio<1, 2>,
				      std::ratio<1, 3> >::den));
  EXPECT_TRUE((cxx14::ratio_multiply<cxx14::ratio<-2, 3>,
				     cxx14::ratio<3, 4> >::num
	       == std::ratio_multiply<std::ratio<-2, 3>,
				      std::ratio<3, 4> >::num));
  EXPECT_TRUE((cxx14::ratio_divide<cxx14::ratio<1, 1000>,
				   cxx14::ratio<1, 1000000> >::num
	       == std::ratio_divide<std::ratio<1, 1000>,
				    std::ratio<1, 1000000> >::num));
  EXPECT_TRUE(((cxx14::ratio_less<cxx14::ratio<-3, 2>,
				  cxx14::ratio<-1, 2> >::value)
	       == (std::ratio_less<std::ratio<-3, 2>,
				    std::ratio<-1, 2> >::value)));

  // ratio_add/subtract 大整数路径边界差分：中间量超宽、最终可表示 → 两库同值。
  {
    typedef cxx14::ratio<k_intmax, 1> __max1;
    typedef cxx14::ratio<-k_intmax, 2> __neg_half;
    typedef cxx14::ratio<k_intmax, 2> __half;
    typedef cxx14::ratio<k_intmax, 3> __third;
    typedef cxx14::ratio<k_intmax, 5> __fifth;
    typedef cxx14::ratio<k_intmax, 6> __sixth;
    typedef cxx14::ratio<k_intmax, 7> __seventh;
    typedef cxx14::ratio<k_intmax, 10> __tenth;
    typedef std::ratio<k_intmax, 1> __s_max1;
    typedef std::ratio<-k_intmax, 2> __s_neg_half;
    typedef std::ratio<k_intmax, 2> __s_half;
    typedef std::ratio<k_intmax, 3> __s_third;
    typedef std::ratio<k_intmax, 5> __s_fifth;
    typedef std::ratio<k_intmax, 6> __s_sixth;
    typedef std::ratio<k_intmax, 7> __s_seventh;
    typedef std::ratio<k_intmax, 10> __s_tenth;

    CXX14_RATIO_ADD_DIFF(__max1, __s_max1, __neg_half, __s_neg_half);  // max/2
    CXX14_RATIO_ADD_DIFF(__half, __s_half, __half, __s_half);	       // max/1
    CXX14_RATIO_ADD_DIFF(__third, __s_third, __sixth, __s_sixth);      // max/2
    CXX14_RATIO_ADD_DIFF(__neg_half, __s_neg_half,
			 __neg_half, __s_neg_half);		       // -max/1
    typedef cxx14::ratio<0> __zero;
    typedef std::ratio<0> __s_zero;
    CXX14_RATIO_ADD_DIFF(__zero, __s_zero, __half, __s_half);	       // max/2
    CXX14_RATIO_SUB_DIFF(__fifth, __s_fifth, __tenth, __s_tenth);      // max/10
    CXX14_RATIO_SUB_DIFF(__half, __s_half, __third, __s_third);	       // max/6
    CXX14_RATIO_SUB_DIFF(__seventh, __s_seventh,
			 __seventh, __s_seventh);		       // 0/1
  }

  // common_type 语义差分（跨库类型不同，比较"语义等价"的 trait 值）：
  // duration 公共类型 = 目标 duration、rep/period 与 std 的公共类型一致。
  EXPECT_TRUE((cxx14::is_same<
		cxx14::common_type<cxx14::chrono::seconds,
				   cxx14::chrono::milliseconds>::type,
		cxx14::chrono::milliseconds>::value
	       == std::is_same<
		std::common_type<std::chrono::seconds,
				 std::chrono::milliseconds>::type,
		std::chrono::milliseconds>::value));
  EXPECT_TRUE((sizeof(cxx14::common_type<cxx14::chrono::seconds,
				    cxx14::chrono::microseconds>::type)
	       == sizeof(std::common_type<std::chrono::seconds,
					  std::chrono::microseconds>::type)));
  EXPECT_TRUE((cxx14::is_same<
		cxx14::common_type<
		  cxx14::chrono::duration<int, cxx14::centi>,
		  cxx14::chrono::duration<double, cxx14::milli> >::type,
		cxx14::chrono::duration<double, cxx14::milli> >::value
	       == std::is_same<
		std::common_type<
		  std::chrono::duration<int, std::centi>,
		  std::chrono::duration<double, std::milli> >::type,
		std::chrono::duration<double, std::milli> >::value));

  // common_type 分子 gcd 路径差分（duration<int,ratio<6>> & <ratio<4>> → <ratio<2>>）
  {
    typedef cxx14::common_type<
      cxx14::chrono::duration<int, cxx14::ratio<6> >,
      cxx14::chrono::duration<int, cxx14::ratio<4> > >::type __cm;
    typedef std::common_type<
      std::chrono::duration<int, std::ratio<6> >,
      std::chrono::duration<int, std::ratio<4> > >::type __sm;
    EXPECT_TRUE((cxx14::is_same<__cm,
			   cxx14::chrono::duration<int, cxx14::ratio<2> > >::value
	   == std::is_same<__sm,
			   std::chrono::duration<int, std::ratio<2> > >::value));
  }

  // time_point_cast 差分
  {
    typedef cxx14::chrono::time_point<TestClock,
				      cxx14::chrono::milliseconds> __cxx_tp;
    typedef std::chrono::time_point<std::chrono::steady_clock,
				    std::chrono::milliseconds> __std_tp;
    __cxx_tp __ct(cxx14::chrono::milliseconds(1500));
    __std_tp __st(std::chrono::milliseconds(1500));
    EXPECT_TRUE((cxx14::chrono::time_point_cast<cxx14::chrono::seconds>(__ct)
		 .time_since_epoch().count()
		 == std::chrono::time_point_cast<std::chrono::seconds>(__st)
		 .time_since_epoch().count()));
    EXPECT_TRUE((cxx14::chrono::time_point_cast<cxx14::chrono::milliseconds>(__ct)
		 .time_since_epoch().count()
		 == std::chrono::time_point_cast<std::chrono::milliseconds>(__st)
		 .time_since_epoch().count()));
  }

  // 时钟差分：is_steady 一致 + 双方墙钟时间戳一致（<= 2 秒）
  EXPECT_TRUE((std::chrono::system_clock::is_steady
	       == cxx14::chrono::system_clock::is_steady));
#if CXX14_CHRONO_HAS_STEADY_CLOCK
  EXPECT_TRUE((std::chrono::steady_clock::is_steady
	       == cxx14::chrono::steady_clock::is_steady));
#endif
  std::time_t __cxx_now = cxx14::chrono::system_clock::to_time_t(
      cxx14::chrono::system_clock::now());
  std::time_t __std_now = std::chrono::system_clock::to_time_t(
      std::chrono::system_clock::now());
  long __diff = long(__cxx_now) - long(__std_now);
  EXPECT_TRUE((__diff >= -2 && __diff <= 2));

  // max/min 语义差分（numeric_limits/lowest 等价物）
  EXPECT_TRUE((cxx14::chrono::seconds::max().count()
	       == std::chrono::seconds::max().count()));
  EXPECT_TRUE((cxx14::chrono::seconds::min().count()
	       == std::chrono::seconds::min().count()));
}

#endif // CXX14_CHRONO_HAVE_STD_DIFF

} // namespace


TEST(ChronoRatio, std_diff_cxx14)
{
  // C++14 差分用例：仅当本 TU 以 C++14 编译器模式重编时启用（见文件头注释）。
  // C++98 口径下 std::chrono/std::ratio 差分目标不存在，这里显式跳过，不冒充覆盖。
#if defined(CXX14_CHRONO_HAVE_STD_DIFF)
  run_std_diff();
#else
  SUCCEED() << "C++98 build: std::chrono/std::ratio diff requires a C++14 build";
#endif
}
