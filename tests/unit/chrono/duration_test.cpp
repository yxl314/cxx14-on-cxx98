// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// chrono/duration 单元测试：契约 docs/test-contract/chrono.md 的 A/B 行 #10–#18、#20–#25、#51。
//
// 只包含公开聚合头 <cxx14/chrono/chrono.hpp> 与 <cxx14/type_traits/type_traits.hpp>。
// 窄 rep 的公共类型不做整型提升（历史回归面）；`%=(rep)` 对浮点 rep 的拒绝属编译期
// 错误（负向用例面），这里只测 B 边界可用的整型侧。
// 模板实参含逗号的比较写成带外层括号的 EXPECT_TRUE，避免宏实参被逗号分割。

#include <gtest/gtest.h>

#include <cxx14/chrono/chrono.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <limits>

namespace
{

using cxx14::chrono::duration;
using cxx14::chrono::duration_values;
using cxx14::chrono::hours;
using cxx14::chrono::microseconds;
using cxx14::chrono::milliseconds;
using cxx14::chrono::minutes;
using cxx14::chrono::nanoseconds;
using cxx14::chrono::seconds;

// 取 duration 对象实际类型的 sizeof（模板实参推导给出精确类型，不做转换）。
template <typename Rep, typename Period>
unsigned duration_sizeof(const duration<Rep, Period> &)
{
  return static_cast<unsigned>(sizeof(duration<Rep, Period>));
}

} // namespace

// CONTRACT: chrono:10 —— duration<Rep,Period> 的 rep/period 类型别名精确
TEST(ChronoDuration, RepPeriodTypes)
{
  EXPECT_TRUE((cxx14::is_same<duration<int, cxx14::milli>::rep, int>::value));
  EXPECT_TRUE((cxx14::is_same<duration<int, cxx14::milli>::period,
                              cxx14::milli>::value));
  EXPECT_TRUE((cxx14::is_same<duration<long>::period, cxx14::ratio<1> >::value));
  EXPECT_TRUE((cxx14::is_same<duration<cxx14::int64_t, cxx14::ratio<1, 1000> >,
                              milliseconds>::value));
  EXPECT_TRUE((cxx14::is_same<duration<double, cxx14::ratio<2, 3> >::period,
                              cxx14::ratio<2, 3> >::value));
  EXPECT_TRUE((cxx14::intmax_t(2) == cxx14::ratio<2, 3>::num));
  EXPECT_TRUE((cxx14::intmax_t(3) == cxx14::ratio<2, 3>::den));
}

// CONTRACT: chrono:11 —— 默认构造（B：本库对 rep 做零初始化，而非值不确定）
TEST(ChronoDuration, DefaultConstructZeroInitializes)
{
  const duration<int> integer_default;
  const duration<double> floating_default;
  const duration<long, cxx14::milli> milli_default;
  const duration<unsigned> unsigned_default;

  EXPECT_EQ(0, integer_default.count());
  EXPECT_EQ(0.0, floating_default.count());
  EXPECT_EQ(0, static_cast<int>(milli_default.count()));
  EXPECT_EQ(0u, unsigned_default.count());
}

// CONTRACT: chrono:12 —— explicit duration(const Rep2&)：可转换且非有损浮点→整型才参与
TEST(ChronoDuration, ExplicitRepConstruction)
{
  const duration<int> integer_duration(42);
  EXPECT_EQ(42, integer_duration.count());

  const duration<int, cxx14::milli> milli_duration(5);
  EXPECT_EQ(5, milli_duration.count());

  // 目标 rep 是浮点：整型实参可显式构造。
  const duration<double> floating_duration(3);
  EXPECT_EQ(3.0, floating_duration.count());

  // 窄整型实参可显式构造（不丢值）。
  const duration<int> from_short(static_cast<short>(7));
  EXPECT_EQ(7, from_short.count());

  // explicit：不存在 rep → duration 的隐式转换。
  EXPECT_FALSE((cxx14::is_convertible<int, duration<int> >::value));
  EXPECT_FALSE((cxx14::is_convertible<double, duration<int> >::value));
}

// CONTRACT: chrono:13 —— 转换构造：无损失方向可隐式转换，有损方向只能 duration_cast
TEST(ChronoDuration, ConversionConstruction)
{
  const duration<int, cxx14::milli> ms(1500);

  // 周期比例精确（秒 → 毫秒）：无损失方向允许隐式转换构造。
  const duration<int, cxx14::milli> from_seconds(seconds(1));
  EXPECT_EQ(1000, from_seconds.count());

  // 有损方向（毫秒 → 秒）只能走 duration_cast，向零截断。
  const duration<int> whole_seconds =
    cxx14::chrono::duration_cast<duration<int> >(ms);
  EXPECT_EQ(1, whole_seconds.count());

  // 目标 rep 是浮点：任意周期都可转换并保留小数。
  const duration<double> fractional_seconds(ms);
  EXPECT_EQ(1.5, fractional_seconds.count());

  // 同周期、不同 rep：允许。
  const duration<cxx14::int64_t> widened(duration<int>(7));
  EXPECT_EQ(7, static_cast<int>(widened.count()));

  // 周期比恰好为整数（2/3 → 1/3）：允许，值按比例放大。
  const duration<int, cxx14::ratio<2, 3> > two_thirds(5);
  const duration<int, cxx14::ratio<1, 3> > thirds(two_thirds);
  EXPECT_EQ(10, thirds.count());

  // 有损方向（秒 ← 毫秒 / double → int rep）不参与隐式转换。
  EXPECT_FALSE((cxx14::is_convertible<duration<int, cxx14::milli>,
                                      duration<int> >::value));
  EXPECT_FALSE((cxx14::is_convertible<duration<double>,
                                      duration<int> >::value));

  // 无损失方向（毫秒 ← 秒）与浮点目标是可隐式转换的。
  EXPECT_TRUE((cxx14::is_convertible<duration<cxx14::int64_t>,
                                     milliseconds>::value));
  EXPECT_TRUE((cxx14::is_convertible<duration<int, cxx14::milli>,
                                     duration<double> >::value));
}

// CONTRACT: chrono:14 —— count() 返回 rep 计数值
TEST(ChronoDuration, CountObserver)
{
  duration<int, cxx14::milli> value(7);
  EXPECT_EQ(7, value.count());
  EXPECT_TRUE((cxx14::is_same<duration<int, cxx14::milli>::rep, int>::value));
  EXPECT_EQ(static_cast<unsigned>(sizeof(int)),
            static_cast<unsigned>(sizeof(value.count())));

  const duration<int, cxx14::milli> const_value(-9);
  EXPECT_EQ(-9, const_value.count());

  const duration<double> floating_value(2.25);
  EXPECT_EQ(2.25, floating_value.count());
}

// CONTRACT: chrono:15 —— 全部成员算术/复合赋值/自增自减/取模；窄 rep 不做整型提升
TEST(ChronoDuration, MemberArithmetic)
{
  duration<int> value(10);

  EXPECT_EQ(10, (+value).count());
  EXPECT_EQ(-10, (-value).count());

  duration<int> incremented = value;
  const duration<int> &prefix_inc_ref = ++incremented;
  EXPECT_EQ(11, incremented.count());
  EXPECT_TRUE((&incremented == &prefix_inc_ref));
  const duration<int> post_inc = incremented++;
  EXPECT_EQ(11, post_inc.count());
  EXPECT_EQ(12, incremented.count());

  const duration<int> &prefix_dec_ref = --incremented;
  EXPECT_EQ(11, incremented.count());
  EXPECT_TRUE((&incremented == &prefix_dec_ref));
  const duration<int> post_dec = incremented--;
  EXPECT_EQ(11, post_dec.count());
  EXPECT_EQ(10, incremented.count());

  value += duration<int>(5);
  EXPECT_EQ(15, value.count());
  value -= duration<int>(3);
  EXPECT_EQ(12, value.count());
  value *= 2;
  EXPECT_EQ(24, value.count());
  value /= 4;
  EXPECT_EQ(6, value.count());
  value %= 4;
  EXPECT_EQ(2, value.count());
  value %= duration<int>(3);
  EXPECT_EQ(2, value.count());

  // 浮点 rep 的其他复合赋值（%=(rep) 对浮点 rep 是编译期拒绝的 B 边界，不在此调用）。
  duration<double> floating(2.5);
  floating += duration<double>(0.5);
  floating -= duration<double>(0.25);
  floating *= 2.0;
  floating /= 5.0;
  EXPECT_EQ(1.1, floating.count());
}

// CONTRACT: chrono:15 —— 窄 rep 契约：公共类型 = decay<Rep>（short/unsigned char/bool 不提升）
TEST(ChronoDuration, NarrowRepTypeContract)
{
  const duration<short> short_a(2);
  const duration<short> short_b(3);
  const duration<short> short_sum = short_a + short_b;
  EXPECT_EQ(5, static_cast<int>(short_sum.count()));
  EXPECT_EQ(duration_sizeof(short_a), duration_sizeof(short_a + short_b));
  EXPECT_TRUE((cxx14::is_same<cxx14::common_type<duration<short>,
                                                 duration<short> >::type,
                              duration<short> >::value));

  // unsigned char：200 + 100 = 300，按 unsigned char 回绕为 44（不是 300）。
  const duration<unsigned char> uchar_a(static_cast<unsigned char>(200));
  const duration<unsigned char> uchar_b(static_cast<unsigned char>(100));
  const duration<unsigned char> uchar_sum = uchar_a + uchar_b;
  EXPECT_EQ(44, static_cast<int>(uchar_sum.count()));
  EXPECT_EQ(duration_sizeof(uchar_a), duration_sizeof(uchar_a + uchar_b));

  // bool：true + true 的公共类型仍是 bool，计数为 1（不是 2）。
  const duration<bool> bool_a(true);
  const duration<bool> bool_b(true);
  const duration<bool> bool_sum = bool_a + bool_b;
  EXPECT_TRUE(bool_sum.count());
  EXPECT_EQ(1, static_cast<int>(bool_sum.count()));
  EXPECT_EQ(duration_sizeof(bool_a), duration_sizeof(bool_a + bool_b));

  // 混合 rep 的公共类型按条件表达式规则给出（int + short → int）。
  EXPECT_TRUE((cxx14::is_same<cxx14::common_type<duration<int>,
                                                 duration<short> >::type,
                              duration<int> >::value));
  const duration<int> mixed_sum = duration<int>(2) + duration<short>(3);
  EXPECT_EQ(5, mixed_sum.count());
}

// CONTRACT: chrono:16 —— zero()/min()/max()：整型 min=最低值、浮点 min=-max
TEST(ChronoDuration, SpecialValues)
{
  const int int_max = static_cast<int>(~0u >> 1);
  const int int_min = -int_max - 1;
  const unsigned unsigned_max = static_cast<unsigned>(-1);
  const cxx14::int64_t int64_max =
    static_cast<cxx14::int64_t>(((cxx14::int64_t(1) << 62) - 1) * 2 + 1);

  EXPECT_EQ(0, duration<int>::zero().count());
  EXPECT_EQ(int_max, duration<int>::max().count());
  EXPECT_EQ(int_min, duration<int>::min().count());

  EXPECT_EQ(0u, duration<unsigned>::zero().count());
  EXPECT_EQ(unsigned_max, duration<unsigned>::max().count());
  EXPECT_EQ(0u, duration<unsigned>::min().count());

  // 浮点 min=-max（契约 #16）：只断言符号与量级，精确边界值见 C++14 对拍。
  EXPECT_EQ(0.0, duration<double>::zero().count());
  EXPECT_TRUE(duration<double>::max().count() > 1.0e308);
  EXPECT_EQ(-duration<double>::max().count(),
            duration<double>::min().count());

  EXPECT_TRUE(duration<int>::min() < duration<int>::zero());
  EXPECT_TRUE(duration<int>::zero() < duration<int>::max());

  const duration<cxx14::int64_t, cxx14::milli> wide_max =
    duration<cxx14::int64_t, cxx14::milli>::max();
  EXPECT_EQ(int64_max, static_cast<cxx14::int64_t>(wide_max.count()));
}

// CONTRACT: chrono:17 —— duration_values<Rep>::zero/max/min 与 duration 的特殊值同值
TEST(ChronoDuration, DurationValues)
{
  const int int_max = static_cast<int>(~0u >> 1);
  const int int_min = -int_max - 1;
  const unsigned unsigned_max = static_cast<unsigned>(-1);

  EXPECT_EQ(0, duration_values<int>::zero());
  EXPECT_EQ(int_max, (duration_values<int>::max)());
  EXPECT_EQ(int_min, (duration_values<int>::min)());

  EXPECT_EQ(0u, duration_values<unsigned>::zero());
  EXPECT_EQ(unsigned_max, (duration_values<unsigned>::max)());
  EXPECT_EQ(0u, (duration_values<unsigned>::min)());

  EXPECT_EQ(0.0, duration_values<double>::zero());
  EXPECT_TRUE((duration_values<double>::max)() > 1.0e308);
  EXPECT_EQ(-(duration_values<double>::max)(),
            (duration_values<double>::min)());

  EXPECT_EQ(duration_values<int>::max(), duration<int>::max().count());
  EXPECT_EQ(duration_values<int>::min(), duration<int>::min().count());
}

// CONTRACT: chrono:18 —— treat_as_floating_point<Rep> = is_floating_point<Rep>
TEST(ChronoDuration, TreatAsFloatingPoint)
{
  EXPECT_TRUE(cxx14::chrono::treat_as_floating_point<float>::value);
  EXPECT_TRUE(cxx14::chrono::treat_as_floating_point<double>::value);
  EXPECT_TRUE(cxx14::chrono::treat_as_floating_point<long double>::value);

  EXPECT_FALSE(cxx14::chrono::treat_as_floating_point<int>::value);
  EXPECT_FALSE(cxx14::chrono::treat_as_floating_point<unsigned>::value);
  EXPECT_FALSE(cxx14::chrono::treat_as_floating_point<long>::value);
  EXPECT_FALSE(cxx14::chrono::treat_as_floating_point<cxx14::int64_t>::value);
  EXPECT_FALSE(cxx14::chrono::treat_as_floating_point<short>::value);
  EXPECT_FALSE(cxx14::chrono::treat_as_floating_point<bool>::value);
  EXPECT_FALSE(cxx14::chrono::treat_as_floating_point<char>::value);
}

// CONTRACT: chrono:20 —— 6 个标准单位别名的 rep/period 精确
TEST(ChronoDuration, StandardAliases)
{
  EXPECT_TRUE((cxx14::is_same<nanoseconds,
                              duration<cxx14::int64_t, cxx14::nano> >::value));
  EXPECT_TRUE((cxx14::is_same<microseconds,
                              duration<cxx14::int64_t, cxx14::micro> >::value));
  EXPECT_TRUE((cxx14::is_same<milliseconds,
                              duration<cxx14::int64_t, cxx14::milli> >::value));
  EXPECT_TRUE((cxx14::is_same<seconds,
                              duration<cxx14::int64_t> >::value));
  EXPECT_TRUE((cxx14::is_same<minutes,
                              duration<cxx14::int64_t, cxx14::ratio<60> > >::value));
  EXPECT_TRUE((cxx14::is_same<hours,
                              duration<cxx14::int64_t,
                                       cxx14::ratio<3600> > >::value));

  EXPECT_EQ(static_cast<unsigned>(8),
            static_cast<unsigned>(sizeof(nanoseconds::rep)));
  EXPECT_EQ(static_cast<unsigned>(8),
            static_cast<unsigned>(sizeof(microseconds::rep)));
  EXPECT_EQ(static_cast<unsigned>(8),
            static_cast<unsigned>(sizeof(milliseconds::rep)));
  EXPECT_EQ(static_cast<unsigned>(8),
            static_cast<unsigned>(sizeof(seconds::rep)));
  EXPECT_EQ(static_cast<unsigned>(8),
            static_cast<unsigned>(sizeof(minutes::rep)));
  EXPECT_EQ(static_cast<unsigned>(8),
            static_cast<unsigned>(sizeof(hours::rep)));

  EXPECT_EQ(cxx14::intmax_t(1), nanoseconds::period::num);
  EXPECT_EQ(cxx14::intmax_t(1000000000), nanoseconds::period::den);
  EXPECT_EQ(cxx14::intmax_t(1), microseconds::period::num);
  EXPECT_EQ(cxx14::intmax_t(1000000), microseconds::period::den);
  EXPECT_EQ(cxx14::intmax_t(1), milliseconds::period::num);
  EXPECT_EQ(cxx14::intmax_t(1000), milliseconds::period::den);
  EXPECT_EQ(cxx14::intmax_t(1), seconds::period::num);
  EXPECT_EQ(cxx14::intmax_t(1), seconds::period::den);
  EXPECT_EQ(cxx14::intmax_t(60), minutes::period::num);
  EXPECT_EQ(cxx14::intmax_t(1), minutes::period::den);
  EXPECT_EQ(cxx14::intmax_t(3600), hours::period::num);
  EXPECT_EQ(cxx14::intmax_t(1), hours::period::den);
}

// CONTRACT: chrono:21 —— 自由 operator+/-：结果 = 公共类型且精度不丢
TEST(ChronoDuration, FreeAddSubtract)
{
  const milliseconds sum = seconds(1) + milliseconds(500);
  EXPECT_EQ(1500, static_cast<int>(sum.count()));

  const milliseconds difference = seconds(1) - milliseconds(500);
  EXPECT_EQ(500, static_cast<int>(difference.count()));

  const duration<double> mixed =
    duration<int>(3) + duration<double>(4.5);
  EXPECT_EQ(7.5, mixed.count());

  // 同类型：结果类型仍是自身且为精确值。
  const duration<int> same = duration<int>(7) + duration<int>(8);
  EXPECT_EQ(15, same.count());
  const duration<int> negative_result = duration<int>(7) - duration<int>(8);
  EXPECT_EQ(-1, negative_result.count());

  // 窄 rep 的公共类型不做整型提升。
  EXPECT_EQ(duration_sizeof(duration<short>()),
            duration_sizeof(duration<short>(2) + duration<short>(3)));
}

// CONTRACT: chrono:22 —— 自由 operator*：duration×rep、rep×duration（period 不变）
TEST(ChronoDuration, FreeMultiply)
{
  const milliseconds scaled = milliseconds(1500) * 2;
  EXPECT_EQ(3000, static_cast<int>(scaled.count()));

  const milliseconds scaled_left = 3 * milliseconds(1500);
  EXPECT_EQ(4500, static_cast<int>(scaled_left.count()));

  const duration<double> floating = seconds(2) * 2.5;
  EXPECT_EQ(5.0, floating.count());

  // rep 是窄整型：公共 rep 按条件表达式规则给出。
  const duration<int> from_uchar = duration<unsigned char>(
    static_cast<unsigned char>(200)) * 3;
  EXPECT_EQ(600, from_uchar.count());
}

// CONTRACT: chrono:23 —— 自由 operator/：duration/rep 保 period，duration/duration 返公共 rep 比值
TEST(ChronoDuration, FreeDivide)
{
  const milliseconds divided_by_rep = milliseconds(1500) / 2;
  EXPECT_EQ(750, static_cast<int>(divided_by_rep.count()));

  const duration<double> floating = seconds(1) / 4.0;
  EXPECT_EQ(0.25, floating.count());

  // duration / duration：公共 rep 上的整数比值（向零截断）。
  EXPECT_TRUE((cxx14::int64_t(2) == seconds(10) / seconds(4)));
  EXPECT_TRUE((cxx14::int64_t(3) == seconds(10) / milliseconds(3000)));

  // 公共 rep 为 double 时保留小数。
  EXPECT_EQ(2.5, duration<double>(5.0) / duration<int>(2));
}

// CONTRACT: chrono:24 —— 自由 operator%：duration%rep 与 duration%duration
TEST(ChronoDuration, FreeModulo)
{
  const duration<cxx14::int64_t> mod_rep = seconds(10) % 3;
  EXPECT_TRUE((cxx14::int64_t(1) == mod_rep.count()));

  const milliseconds mod_duration = milliseconds(1500) % seconds(1);
  EXPECT_EQ(500, static_cast<int>(mod_duration.count()));

  const duration<int> negative = duration<int>(-7) % duration<int>(3);
  EXPECT_EQ(-1, negative.count());
}

// CONTRACT: chrono:25 —— 比较：转公共类型后比较，跨单位语义正确
TEST(ChronoDuration, Comparisons)
{
  EXPECT_TRUE(seconds(1) == milliseconds(1000));
  EXPECT_FALSE(seconds(1) != milliseconds(1000));
  EXPECT_FALSE(seconds(1) == milliseconds(999));
  EXPECT_TRUE(seconds(1) != milliseconds(999));

  EXPECT_TRUE(seconds(1) < milliseconds(1001));
  EXPECT_FALSE(seconds(1) < milliseconds(1000));
  EXPECT_TRUE(seconds(1) <= milliseconds(1000));
  EXPECT_TRUE(seconds(2) > milliseconds(1500));
  EXPECT_TRUE(seconds(2) >= milliseconds(2000));
  EXPECT_FALSE(seconds(2) > milliseconds(2000));

  // 负值与跨 rep 比较。
  EXPECT_TRUE(seconds(-1) < seconds(0));
  EXPECT_TRUE(duration<int>(-1) < duration<int>(0));
  EXPECT_TRUE(duration<int>(1) == duration<cxx14::int64_t>(1));
  EXPECT_TRUE(duration<double>(1.5) > seconds(1));

  // 窄 rep 的公共类型同样是 decay<Rep>。
  EXPECT_TRUE(duration<short>(2) == duration<short>(2));
  EXPECT_TRUE(duration<short>(2) < duration<short>(3));
  EXPECT_FALSE(duration<bool>(true) < duration<bool>(false));
}

// CONTRACT: chrono:51 —— B 边界：%=(rep) 对整型 rep 可用；浮点 rep 的该重载是编译期拒绝（负向用例面）
TEST(ChronoDuration, ModAssignRepBoundary)
{
  duration<int> value(10);
  value %= 3;
  EXPECT_EQ(1, value.count());
  value %= duration<int>(1);
  EXPECT_EQ(0, value.count());

  // 整型 rep 的 %=(rep) 接受可转换为 rep 的实参；显式转换避免
  // double→int 窄化告警。
  duration<int> converted(10);
  double operand = 3.7;
  converted %= static_cast<int>(operand);
  EXPECT_EQ(1, converted.count());

  // 浮点 rep 的 duration 仍支持其他复合赋值；%=(rep) 的调用是硬错误，
  // 拒绝行为由负向用例锁定（不在运行时调用）。
  duration<double> floating(2.5);
  floating *= 2.0;
  floating /= 5.0;
  EXPECT_EQ(1.0, floating.count());

  EXPECT_EQ(duration_sizeof(duration<double>()), duration_sizeof(floating));
}
