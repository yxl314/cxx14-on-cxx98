/* ===========================================================================
 * chrono 模块 · 公开接口签名级一致性探针（v8.3 接口级防逃逸 / task-64）
 *
 * 目的：把 docs/test-contract/chrono.md §1 的每一条 A/B 契约行变成
 * 「可编译的精确签名检查 + 真实调用」。行为正确性由 chrono_test/ratio_test/
 * clock_test/oracle 差分保证；本文件负责行为测试抓不到的那一类缺陷：
 *   - 接口不存在 / 重载缺失            → 编译失败（正是要的 bug 信号）
 *   - 返回类型不符（如承诺 rep 却返回 duration）
 *   - 参数类型 / 引用性 / 常量性不符
 *   - 类模板/别名未提供
 *
 * 门禁：tools/conformance_guard.py 强制每个 A/B 契约行有
 * `// CONFORMANCE-ROW: chrono:<行号>` 标记，且标记块内必须有
 * CXX14_CONFORMANCE_* 宏（空标记不允许）；探针文件禁止条件编译。
 *
 * 契约行覆盖（chrono.md §1）：1–44、51、56。
 * =========================================================================== */

/* #41（用户宏保留）：本宏在 <chrono> 包含前定义，包含后必须仍为 1；
 * 头文件只允许对 push_macro 保护的 `constexpr`/`noexcept` 词汇宏做临时覆盖。 */
#define CXX14_PROBE_USER_MACRO_41 1

#include <cxx14/chrono/chrono.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <ctime>

#include "api_probe/conformance.hpp"

namespace
{

typedef cxx14::ratio<1> R1;
typedef cxx14::ratio<1, 1000> Rmilli;
typedef cxx14::chrono::duration<int> DI;
typedef cxx14::chrono::duration<long> DL;
typedef cxx14::chrono::duration<double> DD;
typedef cxx14::chrono::duration<long, Rmilli> DLM;

typedef cxx14::chrono::system_clock Sys;
typedef cxx14::chrono::steady_clock Steady;
typedef Sys::time_point SysTP;
typedef Steady::time_point SteadyTP;
typedef cxx14::chrono::time_point<Sys, DI> TPI;
typedef cxx14::chrono::time_point<Sys, DL> TPL;
typedef cxx14::chrono::time_point<Sys, cxx14::chrono::milliseconds> TPms;

// 含逗号的模板实参类型先 typedef（宏实参里的逗号会拆分参数）
typedef cxx14::common_type<DI, DI, DI>::type CT3;
typedef cxx14::common_type<DI, DI, DI, DI>::type CT4;
typedef cxx14::common_type<DI, DI, DI, DI, DI>::type CT5;
typedef cxx14::common_type<DI, DI, DI, DI, DI, DI>::type CT6;
typedef cxx14::common_type<DI, DI, DI, DI, DI, DI, DI>::type CT7;
typedef cxx14::common_type<DI, DI, DI, DI, DI, DI, DI, DI>::type CT8;
typedef cxx14::common_type<TPI, TPI, TPI>::type TPT3;
typedef cxx14::common_type<TPI, TPI, TPI, TPI>::type TPT4;
typedef cxx14::common_type<TPI, TPI, TPI, TPI, TPI>::type TPT5;
typedef cxx14::common_type<TPI, TPI, TPI, TPI, TPI, TPI>::type TPT6;
typedef cxx14::common_type<TPI, TPI, TPI, TPI, TPI, TPI, TPI>::type TPT7;
typedef cxx14::common_type<TPI, TPI, TPI, TPI, TPI, TPI, TPI, TPI>::type TPT8;

typedef ::std::time_t ProbeTimeT;

// 宏实参不能含逗号：ratio/ratio_*/common_type 组合先 typedef
typedef cxx14::ratio<1, 2> RHalf;
typedef cxx14::ratio<-4, -8> RNegNeg;
typedef cxx14::ratio<3, 6> R36;
typedef cxx14::ratio<1, 3> R13;
typedef cxx14::ratio<1, 6> R16;
typedef cxx14::ratio<2, 3> R23;
typedef cxx14::ratio<3, 4> R34;
typedef cxx14::ratio<2, 4> RHalfAgain;
typedef cxx14::ratio<1, 1000> RThousand;
typedef cxx14::ratio<1000, 1> RThousandInv;
typedef cxx14::ratio_add<R13, R16> RAdd;
typedef cxx14::ratio_subtract<RHalf, R13> RSub;
typedef cxx14::ratio_multiply<R23, R34> RMul;
typedef cxx14::ratio_divide<RHalf, R34> RDiv;
typedef cxx14::ratio_equal<RHalf, RHalfAgain> REq;
typedef cxx14::ratio_not_equal<RHalf, R13> RNe;
typedef cxx14::ratio_less<R13, RHalf> RLt;
typedef cxx14::ratio_less_equal<RHalf, RHalfAgain> RLe;
typedef cxx14::ratio_greater<RHalf, R13> RGt;
typedef cxx14::ratio_greater_equal<RHalf, RHalfAgain> RGe;
typedef cxx14::chrono::time_point<Sys, cxx14::chrono::nanoseconds> SysTPns;
typedef cxx14::common_type<DI, DL>::type CTMix;
typedef cxx14::common_type<DI, DI>::type CTSame;
typedef cxx14::common_type<DI, DLM>::type CTPer;
typedef cxx14::common_type<TPI, TPms>::type CTPMix;
typedef cxx14::common_type<TPI, TPI>::type CTPSame;
typedef cxx14::common_type<TPI, TPL>::type CTPPer;
typedef cxx14::common_type<DI, DI, DL>::type CT3Mix;
typedef cxx14::common_type<DI, DL, DL>::type CT3Mix2;
typedef cxx14::common_type<TPI, TPI, TPL>::type TPT3Mix;

// 编译期断言辅助：条件必须为真，否则数组维度 -1 编译失败
template<bool _Cond>
struct probe_require
{
  typedef char type;
};

template<>
struct probe_require<false> { };

} // namespace

// 1. ratio<N, D=1>：num/den/type
TEST(ApiConformanceChrono, Row01_RatioTemplate)
{
  // CONFORMANCE-ROW: chrono:1
  CXX14_CONFORMANCE_TYPE(R36);
  CXX14_CONFORMANCE_SAME(R36::type, RHalf);
  CXX14_CONFORMANCE_SAME(RNegNeg::type, RHalf);
  EXPECT_EQ(R36::num, 1);
  EXPECT_EQ(R36::den, 2);
  EXPECT_EQ(RNegNeg::num, 1);
  EXPECT_EQ(RNegNeg::den, 2);
}

// 2. ratio<N,D>::num/den 的类外定义（ODR：取地址必须链接成功）
TEST(ApiConformanceChrono, Row02_RatioStaticMemberOdr)
{
  // CONFORMANCE-ROW: chrono:2
  CXX14_CONFORMANCE_TYPE(RHalf);
  const cxx14::intmax_t* num = &RHalf::num;
  const cxx14::intmax_t* den = &RHalf::den;
  EXPECT_EQ(*num, 1);
  EXPECT_EQ(*den, 2);
}

// 3. SI 前缀别名 16 个
TEST(ApiConformanceChrono, Row03_SiPrefixAliases)
{
  // CONFORMANCE-ROW: chrono:3
  CXX14_CONFORMANCE_TYPE(cxx14::atto);
  CXX14_CONFORMANCE_TYPE(cxx14::femto);
  CXX14_CONFORMANCE_TYPE(cxx14::pico);
  CXX14_CONFORMANCE_TYPE(cxx14::nano);
  CXX14_CONFORMANCE_TYPE(cxx14::micro);
  CXX14_CONFORMANCE_TYPE(cxx14::milli);
  CXX14_CONFORMANCE_TYPE(cxx14::centi);
  CXX14_CONFORMANCE_TYPE(cxx14::deci);
  CXX14_CONFORMANCE_TYPE(cxx14::deca);
  CXX14_CONFORMANCE_TYPE(cxx14::hecto);
  CXX14_CONFORMANCE_TYPE(cxx14::kilo);
  CXX14_CONFORMANCE_TYPE(cxx14::mega);
  CXX14_CONFORMANCE_TYPE(cxx14::giga);
  CXX14_CONFORMANCE_TYPE(cxx14::tera);
  CXX14_CONFORMANCE_TYPE(cxx14::peta);
  CXX14_CONFORMANCE_TYPE(cxx14::exa);
  CXX14_CONFORMANCE_SAME(cxx14::milli, RThousand);
  CXX14_CONFORMANCE_SAME(cxx14::kilo, RThousandInv);
  EXPECT_EQ(cxx14::atto::num, 1);
  EXPECT_EQ(cxx14::exa::den, 1);
  EXPECT_EQ(cxx14::atto::den, cxx14::exa::num);
  EXPECT_EQ(cxx14::pico::den * cxx14::kilo::num, cxx14::femto::den);
  EXPECT_EQ(cxx14::deca::num, cxx14::deci::den);
}

// 4. ratio_add
TEST(ApiConformanceChrono, Row04_RatioAdd)
{
  // CONFORMANCE-ROW: chrono:4
  CXX14_CONFORMANCE_TYPE(RAdd);
  CXX14_CONFORMANCE_SAME(RAdd::type, RHalf);
  EXPECT_EQ(RAdd::num, 1);
  EXPECT_EQ(RAdd::den, 2);
}

// 5. ratio_subtract
TEST(ApiConformanceChrono, Row05_RatioSubtract)
{
  // CONFORMANCE-ROW: chrono:5
  CXX14_CONFORMANCE_TYPE(RSub);
  CXX14_CONFORMANCE_SAME(RSub::type, R16);
  EXPECT_EQ(RSub::num, 1);
  EXPECT_EQ(RSub::den, 6);
}

// 6. ratio_multiply
TEST(ApiConformanceChrono, Row06_RatioMultiply)
{
  // CONFORMANCE-ROW: chrono:6
  CXX14_CONFORMANCE_TYPE(RMul);
  CXX14_CONFORMANCE_SAME(RMul::type, RHalf);
  EXPECT_EQ(RMul::num, 1);
  EXPECT_EQ(RMul::den, 2);
}

// 7. ratio_divide
TEST(ApiConformanceChrono, Row07_RatioDivide)
{
  // CONFORMANCE-ROW: chrono:7
  CXX14_CONFORMANCE_TYPE(RDiv);
  CXX14_CONFORMANCE_SAME(RDiv::type, R23);
  EXPECT_EQ(RDiv::num, 2);
  EXPECT_EQ(RDiv::den, 3);
}

// 8. ratio 比较
TEST(ApiConformanceChrono, Row08_RatioComparisons)
{
  // CONFORMANCE-ROW: chrono:8
  CXX14_CONFORMANCE_TYPE(REq);
  CXX14_CONFORMANCE_TYPE(RNe);
  CXX14_CONFORMANCE_TYPE(RLt);
  CXX14_CONFORMANCE_TYPE(RLe);
  CXX14_CONFORMANCE_TYPE(RGt);
  CXX14_CONFORMANCE_TYPE(RGe);
  EXPECT_TRUE(REq::value);
  EXPECT_TRUE(RNe::value);
  EXPECT_TRUE(RLt::value);
  EXPECT_TRUE(RLe::value);
  EXPECT_TRUE(RGt::value);
  EXPECT_TRUE(RGe::value);
}

// 9. intmax_t/uintmax_t/int64_t/uint64_t 公开别名
TEST(ApiConformanceChrono, Row09_IntegerAliases)
{
  // CONFORMANCE-ROW: chrono:9
  CXX14_CONFORMANCE_TYPE(cxx14::intmax_t);
  CXX14_CONFORMANCE_TYPE(cxx14::uintmax_t);
  CXX14_CONFORMANCE_TYPE(cxx14::int64_t);
  CXX14_CONFORMANCE_TYPE(cxx14::uint64_t);
  EXPECT_GE(sizeof(cxx14::intmax_t), 8u);
  EXPECT_GE(sizeof(cxx14::uintmax_t), 8u);
  EXPECT_EQ(sizeof(cxx14::int64_t), 8u);
  EXPECT_EQ(sizeof(cxx14::uint64_t), 8u);
  EXPECT_TRUE(static_cast<cxx14::int64_t>(-1) < 0);
  EXPECT_TRUE(static_cast<cxx14::uint64_t>(0) == 0);
}

// 10. duration<Rep, Period>：rep/period
TEST(ApiConformanceChrono, Row10_DurationTemplate)
{
  // CONFORMANCE-ROW: chrono:10
  CXX14_CONFORMANCE_TYPE(DI);
  CXX14_CONFORMANCE_TYPE(DLM);
  CXX14_CONFORMANCE_SAME(DI::rep, int);
  CXX14_CONFORMANCE_SAME(DI::period, cxx14::ratio<1>);
  CXX14_CONFORMANCE_SAME(DLM::rep, long);
  CXX14_CONFORMANCE_SAME(DLM::period, Rmilli);
  CXX14_CONFORMANCE_SAME(cxx14::chrono::duration<int>, DI);  // Period 默认 ratio<1>
  EXPECT_EQ(sizeof(DI), sizeof(int));
}

// 11. duration() 默认构造（本库 C++98 等价：rep 零初始化）
TEST(ApiConformanceChrono, Row11_DurationDefaultCtor)
{
  // CONFORMANCE-ROW: chrono:11
  CXX14_CONFORMANCE_TYPE(DI);
  DI d;
  EXPECT_EQ(d.count(), 0);
  DLM dm;
  EXPECT_EQ(dm.count(), 0);
}

// 12. explicit duration(const Rep2&)
TEST(ApiConformanceChrono, Row12_DurationExplicitRepCtor)
{
  // CONFORMANCE-ROW: chrono:12
  CXX14_CONFORMANCE_CTOR(DI, (7));
  DI d(7);
  EXPECT_EQ(d.count(), 7);
  CXX14_CONFORMANCE_CTOR(DD, (2.5));
  DD x(2.5);
  EXPECT_EQ(x.count(), 2.5);
}

// 13. 转换构造 duration(const duration<Rep2,Period2>&)
TEST(ApiConformanceChrono, Row13_DurationConvertingCtor)
{
  // CONFORMANCE-ROW: chrono:13
  CXX14_CONFORMANCE_CTOR(DL, (DI(3)));
  DL wide(DI(3));
  EXPECT_EQ(wide.count(), 3);
  DI narrow(DL(4));
  EXPECT_EQ(narrow.count(), 4);
}

// 14. count()
TEST(ApiConformanceChrono, Row14_DurationCount)
{
  // CONFORMANCE-ROW: chrono:14
  CXX14_CONFORMANCE_MEMBER(DI, int, count, () const);
  CXX14_CONFORMANCE_MEMBER(DL, long, count, () const);
  DI d(42);
  EXPECT_EQ(d.count(), 42);
}

// 15. duration 成员算术：+ - ++ -- ++(int) --(int) += -= *= /= %=
TEST(ApiConformanceChrono, Row15_DurationMemberArithmetic)
{
  // CONFORMANCE-ROW: chrono:15
  CXX14_CONFORMANCE_MEMBER(DI, DI, operator+, () const);
  CXX14_CONFORMANCE_MEMBER(DI, DI, operator-, () const);
  CXX14_CONFORMANCE_MEMBER(DI, DI&, operator++, ());
  CXX14_CONFORMANCE_MEMBER(DI, DI, operator++, (int));
  CXX14_CONFORMANCE_MEMBER(DI, DI&, operator--, ());
  CXX14_CONFORMANCE_MEMBER(DI, DI, operator--, (int));
  CXX14_CONFORMANCE_MEMBER(DI, DI&, operator+=, (const DI&));
  CXX14_CONFORMANCE_MEMBER(DI, DI&, operator-=, (const DI&));
  CXX14_CONFORMANCE_MEMBER(DI, DI&, operator*=, (const int&));
  CXX14_CONFORMANCE_MEMBER(DI, DI&, operator/=, (const int&));
  CXX14_CONFORMANCE_MEMBER(DI, DI&, operator%=, (const int&));
  CXX14_CONFORMANCE_MEMBER(DI, DI&, operator%=, (const DI&));
  DI d(5);
  DI pos = +d;
  DI neg = -d;
  ++d;
  d++;
  --d;
  d--;
  d += DI(2);
  d -= DI(1);
  d *= 2;
  d /= 2;
  d %= DI(3);
  d %= 2;
  EXPECT_EQ(pos.count(), 5);
  EXPECT_EQ(neg.count(), -5);
  EXPECT_GE(d.count(), 0);
}

// 16. duration::zero()/min()/max()
TEST(ApiConformanceChrono, Row16_DurationSpecialValues)
{
  // CONFORMANCE-ROW: chrono:16
  CXX14_CONFORMANCE_FUNC(DI, cxx14::chrono::duration<int>::zero, ());
  CXX14_CONFORMANCE_FUNC(DI, cxx14::chrono::duration<int>::min, ());
  CXX14_CONFORMANCE_FUNC(DI, cxx14::chrono::duration<int>::max, ());
  EXPECT_EQ(DI::zero().count(), 0);
  EXPECT_TRUE(DI::min().count() < DI::max().count());
}

// 17. duration_values<Rep>::zero/max/min
TEST(ApiConformanceChrono, Row17_DurationValues)
{
  // CONFORMANCE-ROW: chrono:17
  CXX14_CONFORMANCE_FUNC(int, cxx14::chrono::duration_values<int>::zero, ());
  CXX14_CONFORMANCE_FUNC(int, cxx14::chrono::duration_values<int>::max, ());
  CXX14_CONFORMANCE_FUNC(int, cxx14::chrono::duration_values<int>::min, ());
  EXPECT_EQ(cxx14::chrono::duration_values<int>::zero(), 0);
  EXPECT_TRUE(cxx14::chrono::duration_values<int>::min()
              < cxx14::chrono::duration_values<int>::max());
}

// 18. treat_as_floating_point<Rep>
TEST(ApiConformanceChrono, Row18_TreatAsFloatingPoint)
{
  // CONFORMANCE-ROW: chrono:18
  CXX14_CONFORMANCE_TYPE(cxx14::chrono::treat_as_floating_point<double>);
  CXX14_CONFORMANCE_TYPE(cxx14::chrono::treat_as_floating_point<int>);
  EXPECT_TRUE(cxx14::chrono::treat_as_floating_point<double>::value);
  EXPECT_FALSE(cxx14::chrono::treat_as_floating_point<int>::value);
}

// 19. duration_cast<ToDur>(d)
TEST(ApiConformanceChrono, Row19_DurationCast)
{
  // CONFORMANCE-ROW: chrono:19
  CXX14_CONFORMANCE_FUNC_T(DL, cxx14::chrono::duration_cast, <DL>, (const DI&));
  DL out = cxx14::chrono::duration_cast<DL>(DI(3));
  EXPECT_EQ(out.count(), 3);
}

// 20. 单位别名
TEST(ApiConformanceChrono, Row20_DurationUnitAliases)
{
  // CONFORMANCE-ROW: chrono:20
  CXX14_CONFORMANCE_TYPE(cxx14::chrono::nanoseconds);
  CXX14_CONFORMANCE_TYPE(cxx14::chrono::microseconds);
  CXX14_CONFORMANCE_TYPE(cxx14::chrono::milliseconds);
  CXX14_CONFORMANCE_TYPE(cxx14::chrono::seconds);
  CXX14_CONFORMANCE_TYPE(cxx14::chrono::minutes);
  CXX14_CONFORMANCE_TYPE(cxx14::chrono::hours);
  CXX14_CONFORMANCE_SAME(cxx14::chrono::seconds::period, cxx14::ratio<1>);
  CXX14_CONFORMANCE_SAME(cxx14::chrono::milliseconds::period, cxx14::milli);
  EXPECT_EQ(cxx14::chrono::minutes(1).count(), 1);
  EXPECT_EQ(cxx14::chrono::hours(1).count(), 1);
}

// 21. 自由 operator+/-（duration,duration）
TEST(ApiConformanceChrono, Row21_DurationFreeAddSub)
{
  // CONFORMANCE-ROW: chrono:21
  CXX14_CONFORMANCE_FUNC(DI, cxx14::chrono::operator+, (const DI&, const DI&));
  CXX14_CONFORMANCE_FUNC(DI, cxx14::chrono::operator-, (const DI&, const DI&));
  DI sum = DI(3) + DI(4);
  DI diff = DI(7) - DI(5);
  EXPECT_EQ(sum.count(), 7);
  EXPECT_EQ(diff.count(), 2);
}

// 22. 自由 operator*（duration×rep、rep×duration）
TEST(ApiConformanceChrono, Row22_DurationFreeMul)
{
  // CONFORMANCE-ROW: chrono:22
  CXX14_CONFORMANCE_FUNC(DI, cxx14::chrono::operator*, (const DI&, const int&));
  CXX14_CONFORMANCE_FUNC(DI, cxx14::chrono::operator*, (const int&, const DI&));
  DI a = DI(3) * 4;
  DI b = 5 * DI(2);
  EXPECT_EQ(a.count(), 12);
  EXPECT_EQ(b.count(), 10);
}

// 23. 自由 operator/（duration/rep、duration/duration → rep）
TEST(ApiConformanceChrono, Row23_DurationFreeDiv)
{
  // CONFORMANCE-ROW: chrono:23
  CXX14_CONFORMANCE_FUNC(DI, cxx14::chrono::operator/, (const DI&, const int&));
  CXX14_CONFORMANCE_FUNC(int, cxx14::chrono::operator/, (const DI&, const DI&));
  DI q = DI(8) / 2;
  int ratio_value = DI(7) / DI(2);
  EXPECT_EQ(q.count(), 4);
  EXPECT_EQ(ratio_value, 3);
}

// 24. 自由 operator%：duration%rep → duration；duration%duration → rep（[time.duration.arithmetic]）
TEST(ApiConformanceChrono, Row24_DurationFreeMod)
{
  // CONFORMANCE-ROW: chrono:24
  CXX14_CONFORMANCE_FUNC(DI, cxx14::chrono::operator%, (const DI&, const int&));
  CXX14_CONFORMANCE_FUNC(DI, cxx14::chrono::operator%, (const DI&, const DI&));
  DI m = DI(8) % 3;
  DI r = DI(8) % DI(3);
  EXPECT_EQ(m.count(), 2);
  EXPECT_EQ(r.count(), 2);
}

// 25. duration 比较
TEST(ApiConformanceChrono, Row25_DurationComparisons)
{
  // CONFORMANCE-ROW: chrono:25
  CXX14_CONFORMANCE_FUNC(bool, cxx14::chrono::operator==, (const DI&, const DI&));
  CXX14_CONFORMANCE_FUNC(bool, cxx14::chrono::operator!=, (const DI&, const DI&));
  CXX14_CONFORMANCE_FUNC(bool, cxx14::chrono::operator<, (const DI&, const DI&));
  CXX14_CONFORMANCE_FUNC(bool, cxx14::chrono::operator<=, (const DI&, const DI&));
  CXX14_CONFORMANCE_FUNC(bool, cxx14::chrono::operator>, (const DI&, const DI&));
  CXX14_CONFORMANCE_FUNC(bool, cxx14::chrono::operator>=, (const DI&, const DI&));
  EXPECT_TRUE(DI(1) == DI(1));
  EXPECT_TRUE(DI(1) != DI(2));
  EXPECT_TRUE(DI(1) < DI(2));
  EXPECT_TRUE(DI(1) <= DI(1));
  EXPECT_TRUE(DI(2) > DI(1));
  EXPECT_TRUE(DI(2) >= DI(2));
}

// 26. time_point<Clock,Dur>：clock/duration/rep/period
TEST(ApiConformanceChrono, Row26_TimePointTemplate)
{
  // CONFORMANCE-ROW: chrono:26
  CXX14_CONFORMANCE_TYPE(TPI);
  CXX14_CONFORMANCE_SAME(TPI::clock, Sys);
  CXX14_CONFORMANCE_SAME(TPI::duration, DI);
  CXX14_CONFORMANCE_SAME(TPI::rep, int);
  CXX14_CONFORMANCE_SAME(TPI::period, cxx14::ratio<1>);
  CXX14_CONFORMANCE_SAME(cxx14::chrono::time_point<Sys>, SysTP);  // Dur 默认 Clock::duration
  EXPECT_EQ(sizeof(TPI), sizeof(DI));
}

// 27. time_point() / explicit time_point(const duration&)
TEST(ApiConformanceChrono, Row27_TimePointCtor)
{
  // CONFORMANCE-ROW: chrono:27
  CXX14_CONFORMANCE_CTOR(TPI, (DI(5)));
  TPI def;
  EXPECT_EQ(def.time_since_epoch().count(), 0);
  TPI t(DI(5));
  EXPECT_EQ(t.time_since_epoch().count(), 5);
}

// 28. 转换构造 time_point(const time_point<Clock,Dur2>&)
TEST(ApiConformanceChrono, Row28_TimePointConvertCtor)
{
  // CONFORMANCE-ROW: chrono:28
  CXX14_CONFORMANCE_CTOR(TPL, (TPI(DI(6))));
  TPL wide(TPI(DI(6)));
  EXPECT_EQ(wide.time_since_epoch().count(), 6);
}

// 29. time_since_epoch()
TEST(ApiConformanceChrono, Row29_TimePointTimeSinceEpoch)
{
  // CONFORMANCE-ROW: chrono:29
  CXX14_CONFORMANCE_MEMBER(TPI, DI, time_since_epoch, () const);
  TPI t(DI(9));
  EXPECT_EQ(t.time_since_epoch().count(), 9);
}

// 30. time_point operator+=/-=(duration)
TEST(ApiConformanceChrono, Row30_TimePointCompoundAssign)
{
  // CONFORMANCE-ROW: chrono:30
  CXX14_CONFORMANCE_MEMBER(TPI, TPI&, operator+=, (const DI&));
  CXX14_CONFORMANCE_MEMBER(TPI, TPI&, operator-=, (const DI&));
  TPI t(DI(5));
  t += DI(2);
  t -= DI(1);
  EXPECT_EQ(t.time_since_epoch().count(), 6);
}

// 31. time_point::min()/max()
TEST(ApiConformanceChrono, Row31_TimePointSpecialValues)
{
  // CONFORMANCE-ROW: chrono:31
  CXX14_CONFORMANCE_FUNC(TPI, TPI::min, ());
  CXX14_CONFORMANCE_FUNC(TPI, TPI::max, ());
  EXPECT_TRUE(TPI::min().time_since_epoch().count()
              < TPI::max().time_since_epoch().count());
}

// 32. time_point_cast<ToDur>(tp)
TEST(ApiConformanceChrono, Row32_TimePointCast)
{
  // CONFORMANCE-ROW: chrono:32
  CXX14_CONFORMANCE_FUNC_T(TPI, cxx14::chrono::time_point_cast, <DI>, (const TPms&));
  /* 1500ms → 1s（duration_cast 向零截断） */
  TPI out = cxx14::chrono::time_point_cast<DI>(TPms(cxx14::chrono::milliseconds(1500)));
  EXPECT_EQ(out.time_since_epoch().count(), 1);
}

// 33. 自由 time_point 算术
TEST(ApiConformanceChrono, Row33_TimePointFreeArithmetic)
{
  // CONFORMANCE-ROW: chrono:33
  CXX14_CONFORMANCE_FUNC(TPI, cxx14::chrono::operator+, (const TPI&, const DI&));
  CXX14_CONFORMANCE_FUNC(TPI, cxx14::chrono::operator+, (const DI&, const TPI&));
  CXX14_CONFORMANCE_FUNC(TPI, cxx14::chrono::operator-, (const TPI&, const DI&));
  CXX14_CONFORMANCE_FUNC(DI, cxx14::chrono::operator-, (const TPI&, const TPI&));
  TPI t(DI(10));
  TPI a = t + DI(2);
  TPI b = DI(3) + t;
  TPI c = t - DI(4);
  DI d = b - c;
  EXPECT_EQ(a.time_since_epoch().count(), 12);
  EXPECT_EQ(d.count(), 7);
}

// 34. time_point 比较
TEST(ApiConformanceChrono, Row34_TimePointComparisons)
{
  // CONFORMANCE-ROW: chrono:34
  CXX14_CONFORMANCE_FUNC(bool, cxx14::chrono::operator==, (const TPI&, const TPI&));
  CXX14_CONFORMANCE_FUNC(bool, cxx14::chrono::operator!=, (const TPI&, const TPI&));
  CXX14_CONFORMANCE_FUNC(bool, cxx14::chrono::operator<, (const TPI&, const TPI&));
  CXX14_CONFORMANCE_FUNC(bool, cxx14::chrono::operator<=, (const TPI&, const TPI&));
  CXX14_CONFORMANCE_FUNC(bool, cxx14::chrono::operator>, (const TPI&, const TPI&));
  CXX14_CONFORMANCE_FUNC(bool, cxx14::chrono::operator>=, (const TPI&, const TPI&));
  EXPECT_TRUE(TPI(DI(1)) == TPI(DI(1)));
  EXPECT_TRUE(TPI(DI(1)) != TPI(DI(2)));
  EXPECT_TRUE(TPI(DI(1)) < TPI(DI(2)));
  EXPECT_TRUE(TPI(DI(1)) <= TPI(DI(1)));
  EXPECT_TRUE(TPI(DI(2)) > TPI(DI(1)));
  EXPECT_TRUE(TPI(DI(2)) >= TPI(DI(2)));
}

// 35. system_clock
TEST(ApiConformanceChrono, Row35_SystemClock)
{
  // CONFORMANCE-ROW: chrono:35
  CXX14_CONFORMANCE_TYPE(Sys);
  CXX14_CONFORMANCE_SAME(Sys::duration, cxx14::chrono::nanoseconds);
  CXX14_CONFORMANCE_SAME(Sys::rep, cxx14::int64_t);
  CXX14_CONFORMANCE_SAME(Sys::period, cxx14::nano);
  CXX14_CONFORMANCE_SAME(Sys::time_point, SysTPns);
  CXX14_CONFORMANCE_FUNC(SysTP, Sys::now, ());
  CXX14_CONFORMANCE_FUNC(ProbeTimeT, Sys::to_time_t, (const SysTP&));
  CXX14_CONFORMANCE_FUNC(SysTP, Sys::from_time_t, (ProbeTimeT));
  EXPECT_FALSE(Sys::is_steady);
  SysTP now = Sys::now();
  ProbeTimeT tt = Sys::to_time_t(now);
  SysTP back = Sys::from_time_t(tt);
  ProbeTimeT back_tt = Sys::to_time_t(back);
  ProbeTimeT delta = back_tt >= tt ? back_tt - tt : tt - back_tt;
  EXPECT_LE(delta, static_cast<ProbeTimeT>(1));
}

// 36. steady_clock（条件提供；本库在单调时钟平台提供并断言 is_steady==true）
TEST(ApiConformanceChrono, Row36_SteadyClock)
{
  // CONFORMANCE-ROW: chrono:36
  CXX14_CONFORMANCE_TYPE(Steady);
  CXX14_CONFORMANCE_SAME(Steady::duration, cxx14::chrono::nanoseconds);
  CXX14_CONFORMANCE_FUNC(SteadyTP, Steady::now, ());
  EXPECT_TRUE(Steady::is_steady);
  SteadyTP t1 = Steady::now();
  SteadyTP t2 = Steady::now();
  EXPECT_TRUE(t1.time_since_epoch().count() <= t2.time_since_epoch().count());
}

// 37. high_resolution_clock
TEST(ApiConformanceChrono, Row37_HighResolutionClock)
{
  // CONFORMANCE-ROW: chrono:37
  CXX14_CONFORMANCE_SAME(cxx14::chrono::high_resolution_clock, Sys);
  CXX14_CONFORMANCE_TYPE(cxx14::chrono::high_resolution_clock);
  CXX14_CONFORMANCE_FUNC(cxx14::chrono::high_resolution_clock::time_point,
                         cxx14::chrono::high_resolution_clock::now, ());
  cxx14::chrono::high_resolution_clock::time_point t =
      cxx14::chrono::high_resolution_clock::now();
  (void)t;
}

// 38. is_steady 的 ODR 定义（取址类型 const bool*）
TEST(ApiConformanceChrono, Row38_ClockSteadyFlagOdr)
{
  // CONFORMANCE-ROW: chrono:38
  CXX14_CONFORMANCE_TYPE(Sys);
  const bool* sys_steady = &Sys::is_steady;
  const bool* steady_steady = &Steady::is_steady;
  EXPECT_FALSE(*sys_steady);
  EXPECT_TRUE(*steady_steady);
}

// 39. CXX14_CHRONO_HAS_STEADY_CLOCK 公开特性宏
TEST(ApiConformanceChrono, Row39_SteadyClockMacro)
{
  // CONFORMANCE-ROW: chrono:39
  CXX14_CONFORMANCE_TYPE(Sys);
  CXX14_CONFORMANCE_TYPE(Steady);
  typedef probe_require<(CXX14_CHRONO_HAS_STEADY_CLOCK == 0
                         || CXX14_CHRONO_HAS_STEADY_CLOCK == 1)>::type check_t;
  (void)sizeof(check_t);
  EXPECT_TRUE(CXX14_CHRONO_HAS_STEADY_CLOCK == 0 || CXX14_CHRONO_HAS_STEADY_CLOCK == 1);
}

// 40. POSIX 文档化钩子 CXX14_DETAIL_POSIX_CLOCK_FORCE_GETTIMEOFDAY
TEST(ApiConformanceChrono, Row40_PosixHookCapability)
{
  // CONFORMANCE-ROW: chrono:40
  CXX14_CONFORMANCE_TYPE(Sys);
  typedef probe_require<(CXX14_CHRONO_HAS_MONOTONIC_CLOCK == 0
                         || CXX14_CHRONO_HAS_MONOTONIC_CLOCK == 1)>::type check_t;
  (void)sizeof(check_t);
  EXPECT_TRUE(CXX14_CHRONO_HAS_MONOTONIC_CLOCK == 0
              || CXX14_CHRONO_HAS_MONOTONIC_CLOCK == 1);
}

// 41. 用户宏保留（push_macro/pop_macro）
TEST(ApiConformanceChrono, Row41_UserMacroPreserved)
{
  // CONFORMANCE-ROW: chrono:41
  CXX14_CONFORMANCE_TYPE(Sys);
  typedef probe_require<(CXX14_PROBE_USER_MACRO_41 == 1)>::type check_t;
  (void)sizeof(check_t);
  EXPECT_EQ(CXX14_PROBE_USER_MACRO_41, 1);
}

// 42. common_type<duration,duration>（2 元）
TEST(ApiConformanceChrono, Row42_CommonTypeDuration)
{
  // CONFORMANCE-ROW: chrono:42
  CXX14_CONFORMANCE_SAME(CTMix, DL);
  CXX14_CONFORMANCE_SAME(CTSame, DI);
  CXX14_CONFORMANCE_SAME(CTPer, DLM);  // 混合 period/rep 的 2 元递归
}

// 43. common_type<time_point,time_point>（2 元）
TEST(ApiConformanceChrono, Row43_CommonTypeTimePoint)
{
  // CONFORMANCE-ROW: chrono:43
  CXX14_CONFORMANCE_SAME(CTPMix, TPms);
  CXX14_CONFORMANCE_SAME(CTPSame, TPI);
  CXX14_CONFORMANCE_SAME(CTPPer, TPL);
}

// 44. common_type 3~8 元（全 duration / 全 time_point）
TEST(ApiConformanceChrono, Row44_CommonTypeVariadic)
{
  // CONFORMANCE-ROW: chrono:44
  CXX14_CONFORMANCE_SAME(CT3, DI);
  CXX14_CONFORMANCE_SAME(CT4, DI);
  CXX14_CONFORMANCE_SAME(CT5, DI);
  CXX14_CONFORMANCE_SAME(CT6, DI);
  CXX14_CONFORMANCE_SAME(CT7, DI);
  CXX14_CONFORMANCE_SAME(CT8, DI);
  CXX14_CONFORMANCE_SAME(TPT3, TPI);
  CXX14_CONFORMANCE_SAME(TPT4, TPI);
  CXX14_CONFORMANCE_SAME(TPT5, TPI);
  CXX14_CONFORMANCE_SAME(TPT6, TPI);
  CXX14_CONFORMANCE_SAME(TPT7, TPI);
  CXX14_CONFORMANCE_SAME(TPT8, TPI);
  CXX14_CONFORMANCE_SAME(CT3Mix, DL);
  CXX14_CONFORMANCE_SAME(CT3Mix2, DL);
  CXX14_CONFORMANCE_SAME(TPT3Mix, TPL);
}

// 51. duration<Rep>::operator%=(rep) 对浮点 rep（B：普通成员，硬错误登记）
TEST(ApiConformanceChrono, Row51_DurationModAssignFloatRep)
{
  // CONFORMANCE-ROW: chrono:51
  /* 浮点 rep 形态（duration<double>::operator%=(const double&)）在标准 C++14 是
   * SFINAE 软失败、本库是普通成员（调用时函数体硬错误，契约 #51 B 类登记）。
   * 成员指针取址会 ODR-use 并实例化函数体 → 这里只能锁整型 rep 形态；
   * 浮点 rep 的「调用即硬错误」由 tests/negative/chrono/neg_duration_mod_float_rep.cpp 锁定。 */
  CXX14_CONFORMANCE_MEMBER(DI, DI&, operator%=, (const int&));
  DI d(8);
  d %= 3;
  EXPECT_EQ(d.count(), 2);
}

// 56. 时钟源/精度/epoch/now 绝对值/high_resolution_clock 具体别名（B）
TEST(ApiConformanceChrono, Row56_ClockSourceAndPrecision)
{
  // CONFORMANCE-ROW: chrono:56
  CXX14_CONFORMANCE_TYPE(Sys);
  CXX14_CONFORMANCE_SAME(cxx14::chrono::high_resolution_clock, Sys);
  CXX14_CONFORMANCE_FUNC(SysTP, Sys::now, ());
  SysTP t1 = Sys::now();
  SysTP t2 = Sys::now();
  EXPECT_TRUE(t2.time_since_epoch().count() >= t1.time_since_epoch().count());
  EXPECT_EQ(sizeof(SysTP), sizeof(cxx14::int64_t));
}
