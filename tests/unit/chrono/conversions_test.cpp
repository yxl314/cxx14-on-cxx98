// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// chrono 单元测试：1.1.4 属性族「explicit / safe-bool / 隐式转换 / move-only」。
//
// 覆盖目标（只 include 公开模块聚合头，黑盒、纯 C++98）：
//   * explicit：rep 构造与 time_point(duration) 构造显式；转换构造/转换赋值隐式；
//     拷贝初始化（`seconds s = 1;` 等）不可用（is_convertible / is_constructible）；
//   * 隐式转换方向矩阵：duration 安全方向（秒→毫秒、int→long、int→double、
//     浮点→浮点、ratio 倍数方向）、time_point 安全方向（秒→毫秒→纳秒、
//     整型→浮点 duration）、有损方向与跨时钟方向拒绝；
//   * safe-bool：chrono 类型没有 bool / 整型 / 浮点隐式转换，无 `!`/`if`/`&&`
//     可用性（无转换运算符）；
//   * move-only：duration/time_point/ratio 均可拷贝（非 move-only）、拷贝赋值、
//     平凡可拷贝；C++14 模式的 std::move 语义（经拷贝构造/赋值绑定）与
//     `cxx14::move` tag 载体边界见报告（不在此断言编译失败）；
//   * 赋值/函数实参/返回值/三元条件/const 引用绑定中的隐式转换边界。
//
// 本文件不锁定既有 B 边界（`cxx14::move` 对无 tag 入口的拷贝型类型返回
// tag<T>、C++14 模式隐式 move 成员形态），登记见 docs/验证/1.1.4/chrono.md。

#include <gtest/gtest.h>

#include "support/cxx14_trait_exact.hpp"

#include <cxx14/chrono/chrono.hpp>
#include <cxx14/type_traits/type_traits.hpp>

namespace
{

using cxx14::chrono::duration;
using cxx14::chrono::duration_cast;
using cxx14::chrono::hours;
using cxx14::chrono::microseconds;
using cxx14::chrono::milliseconds;
using cxx14::chrono::minutes;
using cxx14::chrono::nanoseconds;
using cxx14::chrono::seconds;
using cxx14::chrono::time_point;
using cxx14::chrono::time_point_cast;

struct test_clock
{
  typedef nanoseconds duration;
};

struct clock_a
{
  typedef seconds duration;
};

struct clock_b
{
  typedef seconds duration;
};

typedef time_point<test_clock> tp_ns;
typedef time_point<test_clock, milliseconds> tp_ms;
typedef time_point<test_clock, seconds> tp_s;
typedef time_point<test_clock, duration<double> > tp_double;
typedef time_point<clock_a> tp_a;
typedef time_point<clock_b> tp_b;

milliseconds accept_seconds(seconds value)
{
  return value;
}

cxx14::int64_t count_milliseconds(milliseconds value)
{
  return value.count();
}

} // namespace

// explicit：rep 构造与 time_point(duration) 构造显式；拷贝初始化被拒。
TEST(ChronoConv, ExplicitRepConstruction)
{
  const seconds direct(1);
  const duration<double> floating(2);
  const duration<double> floating_from_double(2.5);
  EXPECT_EQ(1, direct.count());
  EXPECT_EQ(2.0, floating.count());
  EXPECT_EQ(2.5, floating_from_double.count());

  CXX14_EXPECT_TRAIT_TRUE((cxx14::is_constructible<seconds, int>::value));
  CXX14_EXPECT_TRAIT_TRUE((cxx14::is_constructible<duration<double>, int>::value));
  CXX14_EXPECT_TRAIT_TRUE((cxx14::is_constructible<duration<double>, double>::value));
  CXX14_EXPECT_TRAIT_TRUE((cxx14::is_constructible<seconds, short>::value));

  EXPECT_FALSE((cxx14::is_convertible<int, seconds>::value));
  EXPECT_FALSE((cxx14::is_convertible<double, seconds>::value));
  EXPECT_FALSE((cxx14::is_convertible<short, seconds>::value));
  EXPECT_FALSE((cxx14::is_convertible<int, duration<double> >::value));
  EXPECT_FALSE((cxx14::is_convertible<double, duration<double> >::value));

  /* 浮点 rep → 整型 rep 的 rep 构造被拒（有损方向） */
  EXPECT_FALSE((cxx14::is_constructible<seconds, double>::value));
  EXPECT_FALSE((cxx14::is_constructible<duration<int>, double>::value));
  EXPECT_FALSE((cxx14::is_constructible<duration<int>, float>::value));
}

// duration 隐式转换：安全方向可用、有损方向被拒（与 C++14 一致）。
TEST(ChronoConv, ImplicitDurationConversions)
{
  const milliseconds from_seconds = seconds(2);
  EXPECT_EQ(2000, from_seconds.count());

  const duration<long> from_int = duration<int>(3);
  EXPECT_EQ(3L, from_int.count());
  const duration<int> from_long = duration<long>(4);
  EXPECT_EQ(4, from_long.count());
  const duration<int> from_long_long = duration<cxx14::int64_t>(5);
  EXPECT_EQ(5, from_long_long.count());
  const duration<short> from_int_narrow = duration<int>(6);
  EXPECT_EQ(6, static_cast<int>(from_int_narrow.count()));

  const duration<double> from_integral = duration<int>(7);
  EXPECT_EQ(7.0, from_integral.count());
  const duration<double> from_seconds_float = seconds(8);
  EXPECT_EQ(8.0, from_seconds_float.count());
  const duration<float> from_double = duration<double>(1.5);
  EXPECT_EQ(1.5f, from_double.count());
  const duration<double> from_float = duration<float>(2.5f);
  EXPECT_EQ(2.5, from_float.count());

  /* ratio 倍数方向：秒 → 半秒（1 秒 = 2 个半秒）安全；反向有损 */
  const duration<int, cxx14::ratio<1, 2> > half_seconds = seconds(1);
  EXPECT_EQ(2, half_seconds.count());
  const seconds from_twice = duration<int, cxx14::ratio<2, 1> >(1);
  EXPECT_EQ(2, from_twice.count());

  EXPECT_TRUE((cxx14::is_convertible<seconds, milliseconds>::value));
  EXPECT_FALSE((cxx14::is_convertible<milliseconds, seconds>::value));
  EXPECT_TRUE((cxx14::is_convertible<duration<int>, duration<long> >::value));
  EXPECT_TRUE((cxx14::is_convertible<duration<long>, duration<int> >::value));
  EXPECT_FALSE((cxx14::is_convertible<duration<double>, duration<long> >::value));
  EXPECT_TRUE((cxx14::is_convertible<duration<long>, duration<double> >::value));
  EXPECT_TRUE((cxx14::is_convertible<duration<float>, duration<double> >::value));
  EXPECT_TRUE((cxx14::is_convertible<duration<double>, duration<float> >::value));
  EXPECT_TRUE((cxx14::is_convertible<seconds, duration<double> >::value));
  EXPECT_FALSE((cxx14::is_convertible<duration<double>, seconds>::value));
  EXPECT_FALSE((cxx14::is_convertible<duration<int, cxx14::ratio<1, 2> >,
                                       seconds>::value));
  EXPECT_TRUE((cxx14::is_convertible<seconds,
                                     duration<int, cxx14::ratio<1, 2> > >::value));
  EXPECT_TRUE((cxx14::is_convertible<duration<int, cxx14::ratio<2, 1> >,
                                     seconds>::value));
  EXPECT_FALSE((cxx14::is_convertible<seconds,
                                      duration<int, cxx14::ratio<2, 1> > >::value));

  /* 显式构造从可转换 duration：秒 → 毫秒（非拷贝初始化） */
  const milliseconds explicit_construct(seconds(9));
  EXPECT_EQ(9000, explicit_construct.count());
  const duration<int> explicit_from_seconds(seconds(10));
  EXPECT_EQ(10, explicit_from_seconds.count());

  /* 比较运算中的隐式公共类型转换 */
  EXPECT_TRUE(seconds(1) == milliseconds(1000));
  EXPECT_TRUE(milliseconds(999) < seconds(1));
  EXPECT_FALSE(seconds(1) > milliseconds(1000));
}

// time_point 隐式转换：同 clock 安全方向可用、跨时钟/有损方向被拒。
TEST(ChronoConv, ImplicitTimePointConversions)
{
  const tp_ms from_s = tp_s(seconds(2));
  EXPECT_EQ(2000, from_s.time_since_epoch().count());

  const tp_ns from_ms = tp_ms(milliseconds(1500));
  EXPECT_EQ(1500000000, from_ms.time_since_epoch().count());

  const tp_ns from_s_to_ns = tp_s(seconds(1));
  EXPECT_EQ(1000000000, from_s_to_ns.time_since_epoch().count());

  const tp_double from_s_to_double = tp_s(seconds(2));
  EXPECT_EQ(2.0, from_s_to_double.time_since_epoch().count());

  /* 显式 time_point(duration) 构造接受可隐式转换的 duration */
  const tp_ns explicit_from_seconds(seconds(1));
  EXPECT_EQ(1000000000, explicit_from_seconds.time_since_epoch().count());
  const tp_ms explicit_from_seconds_ms(seconds(2));
  EXPECT_EQ(2000, explicit_from_seconds_ms.time_since_epoch().count());

  EXPECT_TRUE((cxx14::is_convertible<tp_ms, tp_ns>::value));
  EXPECT_FALSE((cxx14::is_convertible<tp_ns, tp_ms>::value));
  EXPECT_TRUE((cxx14::is_convertible<tp_s, tp_ms>::value));
  EXPECT_FALSE((cxx14::is_convertible<tp_ms, tp_s>::value));
  EXPECT_TRUE((cxx14::is_convertible<tp_s, tp_ns>::value));
  EXPECT_FALSE((cxx14::is_convertible<tp_ns, tp_s>::value));
  EXPECT_TRUE((cxx14::is_convertible<tp_s, tp_double>::value));
  EXPECT_FALSE((cxx14::is_convertible<tp_double, tp_s>::value));
  EXPECT_FALSE((cxx14::is_convertible<tp_a, tp_b>::value));
  EXPECT_FALSE((cxx14::is_convertible<seconds, tp_ns>::value));
  EXPECT_FALSE((cxx14::is_convertible<tp_ns::duration, tp_ns>::value));
  EXPECT_FALSE((cxx14::is_convertible<tp_ns, tp_ns::duration>::value));

  /* time_point 比较中的隐式公共类型转换 */
  EXPECT_TRUE(tp_ns(seconds(1)) == tp_ms(milliseconds(1000)));
  EXPECT_TRUE(tp_ms(milliseconds(999)) < tp_ns(seconds(1)));
}

// explicit 的 time_point 边界与构造/转换能力 traits。
TEST(ChronoConv, ExplicitTimePointBoundaries)
{
  CXX14_EXPECT_TRAIT_TRUE((cxx14::is_constructible<tp_ns, seconds>::value));
  CXX14_EXPECT_TRAIT_TRUE((cxx14::is_constructible<tp_ns, const tp_ns::duration &>::value));
  EXPECT_TRUE((cxx14::is_constructible<tp_ms, const tp_s &>::value));
  EXPECT_TRUE((cxx14::is_constructible<tp_ns, const tp_ms &>::value));
  EXPECT_FALSE((cxx14::is_constructible<tp_s, const tp_ms &>::value));
  EXPECT_FALSE((cxx14::is_constructible<tp_ms, const tp_ns &>::value));
  EXPECT_FALSE((cxx14::is_constructible<tp_ns, const tp_s &, int>::value));

  /* time_point 与 duration 之间没有隐式转换，也没有转换运算符 */
  EXPECT_FALSE((cxx14::is_constructible<tp_ns, int>::value));
  EXPECT_FALSE((cxx14::is_convertible<int, tp_ns>::value));
}

// safe-bool：无 bool / 整型 / 浮点隐式转换，无转换运算符。
TEST(ChronoConv, NoBoolOrArithmeticConversions)
{
  EXPECT_FALSE((cxx14::is_convertible<seconds, bool>::value));
  EXPECT_FALSE((cxx14::is_convertible<seconds, int>::value));
  EXPECT_FALSE((cxx14::is_convertible<seconds, cxx14::int64_t>::value));
  EXPECT_FALSE((cxx14::is_convertible<seconds, double>::value));
  EXPECT_FALSE((cxx14::is_convertible<duration<int>, bool>::value));
  EXPECT_FALSE((cxx14::is_convertible<duration<double>, int>::value));
  EXPECT_FALSE((cxx14::is_convertible<tp_ns, bool>::value));
  EXPECT_FALSE((cxx14::is_convertible<tp_ns, int>::value));
  EXPECT_FALSE((cxx14::is_convertible<cxx14::ratio<1, 2>, int>::value));
  EXPECT_FALSE((cxx14::is_convertible<cxx14::ratio<1, 2>, bool>::value));

  EXPECT_FALSE((cxx14::is_constructible<bool, seconds>::value));
  EXPECT_FALSE((cxx14::is_constructible<int, seconds>::value));
  EXPECT_FALSE((cxx14::is_constructible<seconds::rep, seconds>::value));
  EXPECT_FALSE((cxx14::is_constructible<double, duration<double> >::value));
  EXPECT_FALSE((cxx14::is_convertible<seconds, seconds::rep>::value));
  EXPECT_FALSE((cxx14::is_convertible<tp_ns, tp_ns::duration>::value));
}

// 赋值中的隐式转换边界（安全方向可赋值，有损方向不可）。
TEST(ChronoConv, AssignmentConversionBoundaries)
{
  milliseconds target(0);
  target = seconds(2);
  EXPECT_EQ(2000, target.count());

  tp_ms point_target(milliseconds(0));
  point_target = tp_s(seconds(3));
  EXPECT_EQ(3000, point_target.time_since_epoch().count());

  EXPECT_TRUE((cxx14::is_assignable<milliseconds &, const seconds &>::value));
  EXPECT_FALSE((cxx14::is_assignable<seconds &, const milliseconds &>::value));
  EXPECT_FALSE((cxx14::is_assignable<seconds &, int>::value));
  EXPECT_TRUE((cxx14::is_assignable<tp_ms &, const tp_s &>::value));
  EXPECT_FALSE((cxx14::is_assignable<tp_s &, const tp_ms &>::value));
  EXPECT_FALSE((cxx14::is_assignable<tp_ns &, const seconds &>::value));
}

// 函数实参 / 返回值 / 三元条件 / const 引用绑定中的隐式转换。
TEST(ChronoConv, FunctionAndTernaryBoundaries)
{
  EXPECT_EQ(2000, accept_seconds(seconds(2)).count());
  EXPECT_EQ(1500, count_milliseconds(seconds(1) + milliseconds(500)));

  const milliseconds ternary = (true ? seconds(1) : milliseconds(2));
  EXPECT_EQ(1000, ternary.count());

  const milliseconds &bound = seconds(3);
  EXPECT_EQ(3000, bound.count());

  const tp_ms &bound_point = tp_s(seconds(4));
  EXPECT_EQ(4000, bound_point.time_since_epoch().count());
}

// 可拷贝性（非 move-only）：duration/time_point/ratio 均可拷贝、可赋值、
// 平凡可拷贝；拷贝语义与 C++14 一致（C++98 目标档移动即拷贝）。
TEST(ChronoConv, CopyableNotMoveOnly)
{
  const seconds source(5);
  seconds copy(source);
  seconds assigned(0);
  assigned = source;
  EXPECT_EQ(5, copy.count());
  EXPECT_EQ(5, assigned.count());

  const tp_ns point_source(milliseconds(1000));
  tp_ns point_copy(point_source);
  tp_ns point_assigned;
  point_assigned = point_source;
  EXPECT_EQ(1000000000, point_copy.time_since_epoch().count());
  EXPECT_EQ(1000000000, point_assigned.time_since_epoch().count());

  const cxx14::ratio<1, 2> ratio_source = cxx14::ratio<1, 2>();
  cxx14::ratio<1, 2> ratio_copy(ratio_source);
  cxx14::ratio<1, 2> ratio_assigned;
  ratio_assigned = ratio_copy;
  (void)ratio_assigned;

  EXPECT_TRUE((cxx14::is_copy_constructible<seconds>::value));
  EXPECT_TRUE((cxx14::is_copy_assignable<seconds>::value));
  EXPECT_TRUE((cxx14::is_move_constructible<seconds>::value));
  EXPECT_TRUE((cxx14::is_move_assignable<seconds>::value));
  EXPECT_TRUE((cxx14::is_nothrow_copy_constructible<seconds>::value));
  EXPECT_TRUE((cxx14::is_trivially_copyable<seconds>::value));
  EXPECT_TRUE((cxx14::is_copy_constructible<tp_ns>::value));
  EXPECT_TRUE((cxx14::is_copy_assignable<tp_ns>::value));
  EXPECT_TRUE((cxx14::is_copy_constructible<cxx14::ratio<1, 2> >::value));
  EXPECT_TRUE((cxx14::is_copy_assignable<cxx14::ratio<1, 2> >::value));
}

// 时间单位与时钟类型别名下的转换边界回归（小时/分钟/微秒/纳秒）。
TEST(ChronoConv, UnitAliasConversionRegression)
{
  const minutes from_hours = hours(1);
  EXPECT_EQ(60, from_hours.count());
  const seconds from_minutes = minutes(2);
  EXPECT_EQ(120, from_minutes.count());
  const milliseconds from_seconds = seconds(1);
  EXPECT_EQ(1000, from_seconds.count());
  const microseconds from_milli = milliseconds(1);
  EXPECT_EQ(1000, from_milli.count());
  const nanoseconds from_micro = microseconds(1);
  EXPECT_EQ(1000, from_micro.count());

  EXPECT_TRUE((cxx14::is_convertible<hours, minutes>::value));
  EXPECT_TRUE((cxx14::is_convertible<minutes, seconds>::value));
  EXPECT_TRUE((cxx14::is_convertible<seconds, milliseconds>::value));
  EXPECT_TRUE((cxx14::is_convertible<milliseconds, microseconds>::value));
  EXPECT_TRUE((cxx14::is_convertible<microseconds, nanoseconds>::value));
  EXPECT_FALSE((cxx14::is_convertible<nanoseconds, microseconds>::value));
  EXPECT_FALSE((cxx14::is_convertible<minutes, hours>::value));

  /* duration_cast / time_point_cast 结果作为对应类型可隐式使用 */
  const seconds cast_seconds = duration_cast<seconds>(milliseconds(1500));
  EXPECT_EQ(1, cast_seconds.count());
  const tp_ms cast_point = time_point_cast<milliseconds>(tp_ns(seconds(2)));
  EXPECT_EQ(2000, cast_point.time_since_epoch().count());
}
