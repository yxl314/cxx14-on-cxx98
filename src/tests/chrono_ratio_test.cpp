// src/tests/chrono_ratio_test.cpp
// cxx14/chrono 模块自测 TU：<ratio> + <chrono> 的纯 C++98 实现（GCC 6.4
// libstdc++ C++14 源码改造），GCC 4.4.7 / GCC 9.1.1 下都要零告警编译运行。
//
// 覆盖：
//   1) ratio：约分/符号、num/den/type、SI 前缀别名、比较（含负数）、
//      ratio_add/subtract/multiply/divide 的精确值；
//   2) duration：构造/观察/算术/复合赋值/自增自减/取模、duration_values、
//      treat_as_floating_point、rep/period、隐式与显式转换约束、
//      duration_cast 的截断语义（含负数）；
//   3) time_point：构造、time_since_epoch、算术、比较、time_point_cast、min/max；
//   4) clocks：system_clock（now/to_time_t/from_time_t 往返）、steady_clock
//      单调性多采样、high_resolution_clock 别名、is_steady；
//   5) C++14 差分（仅当本 TU 以 C++14 编译器模式重编时启用）：
//      与真实 std::chrono 的 duration_cast 6x6 换算表、混合算术、
//      time_point_cast、ratio_* 结果逐一比对（见 docs/chrono_ratio_对齐.md，
//      el6 g++-9 -std=c++14 实测入口）。
//
// 编译（el6）：g++ -std=c++98 -O2 -pthread -Wall -Wextra -pedantic
//              -I src/include src/tests/chrono_ratio_test.cpp -o t && ./t
// 差分模式：  /usr/local/bin/g++-9 -std=c++14 ...（同上，含 <chrono> 差分）
//
// 约定：顶层断言统一用 check((表达式), __LINE__) 函数调用（不是宏）——函数调用
// 的实参解析不会像预处理器那样把模板实参里的逗号拆成多参数；差分表格宏内部
// 用 CXX14_CHECK(cond)（其展开体只做 check 调用）。

#include <cxx14/chrono/chrono.hpp>

#include <cstdio>

#if __cplusplus >= 201103L
# include <chrono>
# define CXX14_CHRONO_HAVE_STD_DIFF 1
#endif

namespace
{

int g_checks = 0;
int g_failures = 0;

// 单条断言：函数调用而非宏——避免模板实参里的逗号被预处理器拆成多参数；
// 诊断行号用 __LINE__（顶层断言直接传，宏内的 CXX14_CHECK 用它自己的宏展开）。
void
check(bool __cond, int __line)
{
  ++g_checks;
  if (!__cond)
    {
      std::printf("FAIL %s:%d\n", __FILE__, __line);
      ++g_failures;
    }
}

#define CXX14_CHECK(cond) check(!!(cond), __LINE__)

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
void
test_ratio()
{
  // 约分与符号（GCC <ratio> 文档示例：ratio<7,-21> 的 num=-1、den=3）
  check(((cxx14::ratio<7, -21>::num == -1)), __LINE__);
  check(((cxx14::ratio<7, -21>::den == 3)), __LINE__);
  check(((cxx14::ratio<4, 8>::num == 1)), __LINE__);
  check(((cxx14::ratio<4, 8>::den == 2)), __LINE__);
  check(((cxx14::ratio<-4, 8>::num == -1)), __LINE__);
  check(((cxx14::ratio<-4, -8>::num == 1)), __LINE__);
  check(((cxx14::ratio<0, 5>::num == 0)), __LINE__);
  check(((cxx14::ratio<0, 5>::den == 1)), __LINE__);
  check(((cxx14::ratio<5>::den == 1)), __LINE__);

  // num/den/type（type 是归一化后的同名 ratio）
  check(((cxx14::is_same<cxx14::ratio<4, 8>::type,
			      cxx14::ratio<1, 2> >::value)), __LINE__);

  // SI 前缀别名（GCC 6.4 <ratio> 的全部 16 个）
  check(((cxx14::atto::num == 1 && cxx14::atto::den == big_1e18())), __LINE__);
  check(((cxx14::femto::den == big_1e15())), __LINE__);
  check(((cxx14::pico::den == big_1e12())), __LINE__);
  check(((cxx14::nano::den == 1000000000)), __LINE__);
  check(((cxx14::micro::den == 1000000)), __LINE__);
  check(((cxx14::milli::den == 1000)), __LINE__);
  check(((cxx14::centi::den == 100)), __LINE__);
  check(((cxx14::deci::den == 10)), __LINE__);
  check(((cxx14::deca::num == 10)), __LINE__);
  check(((cxx14::hecto::num == 100)), __LINE__);
  check(((cxx14::kilo::num == 1000)), __LINE__);
  check(((cxx14::mega::num == 1000000)), __LINE__);
  check(((cxx14::giga::num == 1000000000)), __LINE__);
  check(((cxx14::tera::num == big_1e12())), __LINE__);
  check(((cxx14::peta::num == big_1e15())), __LINE__);
  check(((cxx14::exa::num == big_1e18())), __LINE__);

  // 比较：正数/负数/零/边界量级（负数走 __ratio_less_impl 的符号分派）
  check(((cxx14::ratio_equal<cxx14::ratio<1, 2>,
				  cxx14::ratio<2, 4> >::value)), __LINE__);
  check(((cxx14::ratio_not_equal<cxx14::ratio<1, 2>,
				      cxx14::ratio<1, 3> >::value)), __LINE__);
  check(((cxx14::ratio_less<cxx14::ratio<1, 3>,
				 cxx14::ratio<2, 3> >::value)), __LINE__);
  check(((!cxx14::ratio_less<cxx14::ratio<2, 3>,
				  cxx14::ratio<1, 3> >::value)), __LINE__);
  check(((cxx14::ratio_less<cxx14::ratio<-3, 2>,
				 cxx14::ratio<-1, 2> >::value)), __LINE__);
  check(((cxx14::ratio_less<cxx14::ratio<-3, 2>,
				 cxx14::ratio<1, -1000> >::value)), __LINE__);
  check(((cxx14::ratio_less<cxx14::ratio<k_near_max, 5>,
				 cxx14::ratio<k_intmax, 5> >::value)), __LINE__);
  check(((cxx14::ratio_less_equal<cxx14::ratio<1, 2>,
				       cxx14::ratio<2, 4> >::value)), __LINE__);
  check(((cxx14::ratio_greater<cxx14::ratio<3, 4>,
				    cxx14::ratio<1, 4> >::value)), __LINE__);
  check(((cxx14::ratio_greater_equal<cxx14::ratio<3, 4>,
					  cxx14::ratio<1, 2> >::value)), __LINE__);

  // 四则：精确值与约分（同分母/异分母/负数/SI 量级）
  check(((cxx14::ratio_add<cxx14::ratio<1, 3>,
				cxx14::ratio<1, 6> >::num == 1)), __LINE__);
  check(((cxx14::ratio_add<cxx14::ratio<1, 3>,
				cxx14::ratio<1, 6> >::den == 2)), __LINE__);
  check(((cxx14::ratio_add<cxx14::ratio<1, 1000>,
				cxx14::ratio<1, 1000000> >::num == 1001)), __LINE__);
  check(((cxx14::ratio_add<cxx14::ratio<1, 1000>,
				cxx14::ratio<1, 1000000> >::den == 1000000)), __LINE__);
  check(((cxx14::ratio_add<cxx14::peta, cxx14::giga>::num
	       == big_1e15() + 1000000000)), __LINE__);
  check(((cxx14::ratio_subtract<cxx14::ratio<1, 2>,
				     cxx14::ratio<1, 3> >::num == 1)), __LINE__);
  check(((cxx14::ratio_subtract<cxx14::ratio<1, 2>,
				     cxx14::ratio<1, 3> >::den == 6)), __LINE__);
  check(((cxx14::ratio_subtract<cxx14::ratio<1, 1000>,
				     cxx14::ratio<1, 1> >::num == -999)), __LINE__);
  check(((cxx14::ratio_subtract<cxx14::ratio<1, 1000>,
				     cxx14::ratio<1, 1> >::den == 1000)), __LINE__);
  check(((cxx14::ratio_subtract<cxx14::ratio<1, 2>,
				     cxx14::ratio<1, 2> >::num == 0)), __LINE__);
  check(((cxx14::ratio_subtract<cxx14::ratio<1, 2>,
				     cxx14::ratio<1, 2> >::den == 1)), __LINE__);
  check(((cxx14::ratio_multiply<cxx14::ratio<2, 3>,
				     cxx14::ratio<3, 4> >::num == 1)), __LINE__);
  check(((cxx14::ratio_multiply<cxx14::ratio<2, 3>,
				     cxx14::ratio<3, 4> >::den == 2)), __LINE__);
  check(((cxx14::ratio_multiply<cxx14::ratio<-2, 3>,
				     cxx14::ratio<3, 4> >::num == -1)), __LINE__);
  check(((cxx14::ratio_multiply<cxx14::ratio<1000000000, 1>,
				     cxx14::ratio<1000000, 1> >::num
	       == big_1e15())), __LINE__);
  check(((cxx14::ratio_divide<cxx14::ratio<1, 2>,
				   cxx14::ratio<1, 4> >::num == 2)), __LINE__);
  check(((cxx14::ratio_divide<cxx14::ratio<1, 2>,
				   cxx14::ratio<1, 4> >::den == 1)), __LINE__);
  check(((cxx14::ratio_divide<cxx14::ratio<1, 1000>,
				   cxx14::ratio<1, 1000000> >::num == 1000)), __LINE__);
  check(((cxx14::ratio_divide<cxx14::ratio<1, 1000>,
				   cxx14::ratio<1, 1000000> >::den == 1)), __LINE__);
  // ::type 与 ::num/::den 一致（ratio_* 用同构类模板模拟 alias template）
  check(((cxx14::is_same<cxx14::ratio_add<cxx14::ratio<1, 3>,
				cxx14::ratio<1, 6> >::type,
				cxx14::ratio<1, 2> >::value)), __LINE__);
}

// ---------------------------------------------------------------------------
// 2. duration：构造/观察/算术/转换/特殊值
// ---------------------------------------------------------------------------
void
test_duration()
{
  using cxx14::chrono::hours;
  using cxx14::chrono::microseconds;
  using cxx14::chrono::milliseconds;
  using cxx14::chrono::minutes;
  using cxx14::chrono::nanoseconds;
  using cxx14::chrono::seconds;

  // rep/period 类型面（GCC 6.4 的别名都是 duration<int64_t, ...>）
  check(((sizeof(seconds::rep) == 8)), __LINE__);
  check(((cxx14::is_same<seconds::period, cxx14::ratio<1> >::value)), __LINE__);
  check(((cxx14::is_same<milliseconds::period, cxx14::milli>::value)), __LINE__);
  check(((cxx14::is_same<minutes::period, cxx14::ratio<60> >::value)), __LINE__);
  check(((cxx14::is_same<hours::period, cxx14::ratio<3600> >::value)), __LINE__);
  check(((cxx14::is_same<nanoseconds::rep, cxx14::int64_t>::value)), __LINE__);

  // 构造与 count
  seconds s(3);
  check(((s.count() == 3)), __LINE__);
  check(((seconds().count() == 0)), __LINE__);	// 默认构造零初始化（见文档）
  check(((milliseconds(1500).count() == 1500)), __LINE__);
  check(((cxx14::chrono::duration<double, cxx14::milli>(1.5).count()
	       == 1.5)), __LINE__);

  // 算术
  check(((s + seconds(4)).count() == 7), __LINE__);
  check(((s - seconds(5)).count() == -2), __LINE__);
  check(((s * 3).count() == 9), __LINE__);
  check(((3 * s).count() == 9), __LINE__);
  check(((s / 2).count() == 1), __LINE__);
  check(((-s).count() == -3), __LINE__);
  check(((+s).count() == 3), __LINE__);
  check(((s % seconds(2)).count() == 1), __LINE__);
  check(((s / seconds(2)) == 1), __LINE__);

  // 复合赋值/自增自减
  seconds acc(0);
  acc += seconds(2);
  acc -= seconds(1);
  acc *= 5;
  acc /= 5;
  acc %= seconds(2);
  check(((acc == seconds(1))), __LINE__);
  seconds post = acc++;
  check(((post == seconds(1))), __LINE__);
  check(((acc == seconds(2))), __LINE__);
  check(((--acc) == seconds(1)), __LINE__);

  // 混合单位的公共类型与比较（__duration_common_type 路径）
  check(((milliseconds(1500) + milliseconds(500)) == seconds(2)), __LINE__);
  check(((seconds(1) > milliseconds(999))), __LINE__);
  check(((milliseconds(1500) != seconds(1))), __LINE__);
  check(((minutes(1) == seconds(60))), __LINE__);
  check(((hours(1) == minutes(60))), __LINE__);
  check(((milliseconds(1) + nanoseconds(1000)) == nanoseconds(1001000)), __LINE__);
  check(((seconds(-1) < milliseconds(0))), __LINE__);

  // duration_cast：截断语义（向零取整）
  check(((cxx14::chrono::duration_cast<seconds>(milliseconds(1500))
	       .count() == 1)), __LINE__);
  check(((cxx14::chrono::duration_cast<seconds>(milliseconds(-1500))
	       .count() == -1)), __LINE__);
  check(((cxx14::chrono::duration_cast<milliseconds>(seconds(-1))
	       .count() == -1000)), __LINE__);
  check(((cxx14::chrono::duration_cast<microseconds>(nanoseconds(1999))
	       .count() == 1)), __LINE__);
  check(((cxx14::chrono::duration_cast<nanoseconds>(seconds(2)).count()
	       == as_int(2000000000))), __LINE__);
  check(((cxx14::chrono::duration_cast<hours>(minutes(90)).count() == 1)), __LINE__);
  check(((cxx14::chrono::duration_cast<minutes>(hours(2)).count() == 120)), __LINE__);

  // 浮点 rep 的 duration_cast（C++14 语义：公共 rep 乘除后截断）
  check(((cxx14::chrono::duration_cast<seconds>(
		 cxx14::chrono::duration<double, cxx14::milli>(1500.0)).count()
	       == 1)), __LINE__);
  check(((cxx14::chrono::duration_cast<cxx14::chrono::duration<double> >(
		 milliseconds(2500)).count() == 2.5)), __LINE__);

  // 隐式转换：无精度损失方向允许（秒→毫秒）；有损方向必须显式 duration_cast
  milliseconds from_seconds = seconds(2);
  check(((from_seconds.count() == 2000)), __LINE__);
  cxx14::chrono::duration<double> from_ms = milliseconds(500);
  check(((from_ms.count() == 0.5)), __LINE__);
  seconds back = cxx14::chrono::duration_cast<seconds>(milliseconds(1500));
  check(((back.count() == 1)), __LINE__);

  // duration_values / 特殊值
  check(((seconds::zero().count() == 0)), __LINE__);
  check(((seconds::max().count() == imax())), __LINE__);
  check(((seconds::min().count() == -imax() - 1)), __LINE__);
  check(((cxx14::chrono::duration_values<seconds::rep>::zero() == 0)), __LINE__);
  check(((cxx14::chrono::duration_values<seconds::rep>::max() > 0)), __LINE__);
  check(((cxx14::chrono::duration_values<seconds::rep>::min() < 0)), __LINE__);
  check(((cxx14::chrono::duration_values<
	       cxx14::chrono::duration<double>::rep>::min() < 0)), __LINE__);

  // treat_as_floating_point 是 rep 级 trait
  check(((cxx14::chrono::treat_as_floating_point<double>::value)), __LINE__);
  check(((!cxx14::chrono::treat_as_floating_point<seconds::rep>::value)), __LINE__);
}

// ---------------------------------------------------------------------------
// 3. time_point
// ---------------------------------------------------------------------------
void
test_time_point()
{
  using cxx14::chrono::milliseconds;
  using cxx14::chrono::seconds;

  typedef cxx14::chrono::time_point<TestClock, milliseconds> TP;
  check((!TestClock::is_steady), __LINE__);   // 自定义 Clock 的 is_steady 可被使用
  TP tp(milliseconds(1000));
  check(((tp.time_since_epoch().count() == 1000)), __LINE__);
  check(((TP().time_since_epoch().count() == 0)), __LINE__);
  TP tp2 = tp + milliseconds(500);
  check(((tp2.time_since_epoch().count() == 1500)), __LINE__);
  check((((tp2 - tp).count() == 500)), __LINE__);
  TP tp3 = tp;
  tp3 += milliseconds(1);
  tp3 -= milliseconds(1);
  check(((tp3 == tp)), __LINE__);
  check(((tp2 > tp)), __LINE__);
  check(((tp2 != tp)), __LINE__);
  check(((tp <= tp2)), __LINE__);
  check(((tp >= tp)), __LINE__);
  check((((milliseconds(500) + tp).time_since_epoch().count() == 1500)), __LINE__);
  check((((tp2 - milliseconds(500)).time_since_epoch().count() == 1000)), __LINE__);
  // 跨 duration 精度的 time_point 算术：秒与毫秒混合
  check((((tp + seconds(2)).time_since_epoch().count() == 3000)), __LINE__);
  // time_point_cast
  check(((cxx14::chrono::time_point_cast<seconds>(tp2)
	       .time_since_epoch().count() == 1)), __LINE__);
  // min/max
  check(((TP::max() > TP::min())), __LINE__);
  check(((TP::min().time_since_epoch().count()
	       == cxx14::chrono::duration_values<milliseconds::rep>::min())), __LINE__);
}

// ---------------------------------------------------------------------------
// 4. clocks
// ---------------------------------------------------------------------------
void
test_clocks()
{
  using cxx14::chrono::duration_cast;
  using cxx14::chrono::high_resolution_clock;
  using cxx14::chrono::milliseconds;
  using cxx14::chrono::nanoseconds;
  using cxx14::chrono::seconds;
  using cxx14::chrono::steady_clock;
  using cxx14::chrono::system_clock;

  // 类型面
  check(((cxx14::is_same<system_clock::duration, nanoseconds>::value)), __LINE__);
  check(((cxx14::is_same<steady_clock::duration, nanoseconds>::value)), __LINE__);
  check(((cxx14::is_same<high_resolution_clock, system_clock>::value)), __LINE__);
  check(((steady_clock::is_steady)), __LINE__);
  check(((!system_clock::is_steady)), __LINE__);

  // system_clock::now() 是墙钟：应能映射到 2020 年之后的时间
  system_clock::time_point wall = system_clock::now();
  std::time_t now_tt = system_clock::to_time_t(wall);
  check(((now_tt > 1577836800)), __LINE__);	// 2020-01-01T00:00:00Z
  check(((wall.time_since_epoch().count() > 0)), __LINE__);

  // to_time_t/from_time_t 往返（秒级截断，允许 1 秒误差）
  system_clock::time_point back = system_clock::from_time_t(now_tt);
  cxx14::intmax_t delta = as_int(duration_cast<seconds>(back - wall).count());
  check(((delta >= -1 && delta <= 1)), __LINE__);

  // steady_clock 单调性：多采样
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
  check(((monotonic)), __LINE__);
  check(((non_negative_delta)), __LINE__);

  // steady_clock 与 system_clock 都能参与 duration_cast/算术
  milliseconds span = duration_cast<milliseconds>(steady_clock::now()
						  - steady_clock::now());
  check(((span.count() <= 0)), __LINE__);
  check(((steady_clock::now() >= steady_clock::time_point())), __LINE__);
}

// ---------------------------------------------------------------------------
// 5. 与真实 std::chrono / std::ratio 的 C++14 差分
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
      CXX14_CHECK((cxx14::chrono::duration_cast<cxx14::chrono::TO>(__cf).count()\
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
  check(((cxx14::chrono::duration_cast<cxx14::chrono::seconds>(
		cxx14::chrono::duration<double, cxx14::milli>(1500.0)).count()
	       == std::chrono::duration_cast<std::chrono::seconds>(
		  std::chrono::duration<double, std::milli>(1500.0)).count())), __LINE__);
  check(((cxx14::chrono::duration_cast<cxx14::chrono::duration<double> >(
		cxx14::chrono::milliseconds(2500)).count()
	       == std::chrono::duration_cast<std::chrono::duration<double> >(
		  std::chrono::milliseconds(2500)).count())), __LINE__);

  // 混合 duration 算术差分（公共类型周期/表示类型）
  check((((cxx14::chrono::seconds(1) + cxx14::chrono::milliseconds(500))
	       .count()
	       == (std::chrono::seconds(1) + std::chrono::milliseconds(500))
	       .count())), __LINE__);
  check((((cxx14::chrono::minutes(2) - cxx14::chrono::seconds(30))
	       .count()
	       == (std::chrono::minutes(2) - std::chrono::seconds(30)).count())), __LINE__);
  check(((cxx14::chrono::hours(1) / cxx14::chrono::minutes(7))
	       == (std::chrono::hours(1) / std::chrono::minutes(7))), __LINE__);
  check((((cxx14::chrono::milliseconds(1500)
		% cxx14::chrono::seconds(1)).count()
	       == (std::chrono::milliseconds(1500)
		   % std::chrono::seconds(1)).count())), __LINE__);

  // ratio_* 差分（含负数与约分）
  check(((cxx14::ratio_add<cxx14::ratio<1, 3>, cxx14::ratio<1, 6> >::num
	       == std::ratio_add<std::ratio<1, 3>, std::ratio<1, 6> >::num)), __LINE__);
  check(((cxx14::ratio_add<cxx14::ratio<1, 3>, cxx14::ratio<1, 6> >::den
	       == std::ratio_add<std::ratio<1, 3>, std::ratio<1, 6> >::den)), __LINE__);
  check(((cxx14::ratio_subtract<cxx14::ratio<1, 2>,
				     cxx14::ratio<1, 3> >::num
	       == std::ratio_subtract<std::ratio<1, 2>,
				      std::ratio<1, 3> >::num)), __LINE__);
  check(((cxx14::ratio_subtract<cxx14::ratio<1, 2>,
				     cxx14::ratio<1, 3> >::den
	       == std::ratio_subtract<std::ratio<1, 2>,
				      std::ratio<1, 3> >::den)), __LINE__);
  check(((cxx14::ratio_multiply<cxx14::ratio<-2, 3>,
				     cxx14::ratio<3, 4> >::num
	       == std::ratio_multiply<std::ratio<-2, 3>,
				      std::ratio<3, 4> >::num)), __LINE__);
  check(((cxx14::ratio_divide<cxx14::ratio<1, 1000>,
				   cxx14::ratio<1, 1000000> >::num
	       == std::ratio_divide<std::ratio<1, 1000>,
				    std::ratio<1, 1000000> >::num)), __LINE__);
  check((((cxx14::ratio_less<cxx14::ratio<-3, 2>,
				  cxx14::ratio<-1, 2> >::value)
	       == (std::ratio_less<std::ratio<-3, 2>,
				    std::ratio<-1, 2> >::value))), __LINE__);

  // time_point_cast 差分
  {
    typedef cxx14::chrono::time_point<TestClock,
				      cxx14::chrono::milliseconds> __cxx_tp;
    typedef std::chrono::time_point<std::chrono::steady_clock,
				    std::chrono::milliseconds> __std_tp;
    __cxx_tp __ct(cxx14::chrono::milliseconds(1500));
    __std_tp __st(std::chrono::milliseconds(1500));
    check(((cxx14::chrono::time_point_cast<cxx14::chrono::seconds>(__ct)
		 .time_since_epoch().count()
		 == std::chrono::time_point_cast<std::chrono::seconds>(__st)
		 .time_since_epoch().count())), __LINE__);
  }

  // 时钟差分：is_steady 一致 + 双方墙钟时间戳一致（<= 2 秒）
  check(((std::chrono::steady_clock::is_steady
	       == cxx14::chrono::steady_clock::is_steady)), __LINE__);
  check(((std::chrono::system_clock::is_steady
	       == cxx14::chrono::system_clock::is_steady)), __LINE__);
  std::time_t __cxx_now = cxx14::chrono::system_clock::to_time_t(
      cxx14::chrono::system_clock::now());
  std::time_t __std_now = std::chrono::system_clock::to_time_t(
      std::chrono::system_clock::now());
  long __diff = long(__cxx_now) - long(__std_now);
  check(((__diff >= -2 && __diff <= 2)), __LINE__);

  // max/min 语义差分（numeric_limits/lowest 等价物）
  check(((cxx14::chrono::seconds::max().count()
	       == std::chrono::seconds::max().count())), __LINE__);
  check(((cxx14::chrono::seconds::min().count()
	       == std::chrono::seconds::min().count())), __LINE__);
}

#endif // CXX14_CHRONO_HAVE_STD_DIFF

} // namespace

int
main()
{
  std::printf("== cxx14 chrono_ratio_test (C++98) ==\n");
  std::printf("info: __cplusplus=%ld\n", (long)__cplusplus);

  test_ratio();
  test_duration();
  test_time_point();
  test_clocks();

#if defined(CXX14_CHRONO_HAVE_STD_DIFF)
  std::printf("info: std::chrono/std::ratio C++14 diff enabled\n");
  run_std_diff();
#else
  std::printf("info: C++98 mode (std::chrono diff needs C++14 build)\n");
#endif

  std::printf("== %d checks, %d failures ==\n", g_checks, g_failures);
  return g_failures == 0 ? 0 : 1;
}
