// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// chrono/const 单元测试：1.1.1 属性族「const-volatile-mutable」的 const 面。
//
// 覆盖目标（只 include 公开模块聚合头，黑盒）：
//   * const duration / const time_point 对象、const 引用、const 指针上的
//     observer 与全部 const 成员（count() / time_since_epoch()）调用；
//   * const 对象参与算术、比较、duration_cast / time_point_cast、时钟转换、
//     common_type 与隐式转换（C++14 的 const 实参可用性）；
//   * 成员函数「cv + 返回类型 + 非 ref 限定」的精确签名（成员函数指针，
//     类型不符即编译失败：同时锁住 count()/time_since_epoch() 的单 const 重载、
//     返回 by-value、mutator 的返回左值引用）；
//   * 自由函数与时钟函数的 const 引用形参（函数指针精确类型）；
//   * const 对象在 traits 层的可构造/可赋值边界（const 左值不可被赋值）。
//
// 本模块在 C++14 公开面（GCC 6.4 <chrono>/<ratio>）没有 volatile 成员、
// const/non-const 重载对、ref 限定成员或 mutable 成员（对照见
// docs/验证/1.1.1/chrono.md），因此本文件固化的是 const 面本身，防回归。

#include <gtest/gtest.h>

#include "support/cxx14_trait_exact.hpp"

#include <cxx14/chrono/chrono.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <ctime>

namespace
{

using cxx14::chrono::duration;
using cxx14::chrono::duration_cast;
using cxx14::chrono::high_resolution_clock;
using cxx14::chrono::hours;
using cxx14::chrono::microseconds;
using cxx14::chrono::milliseconds;
using cxx14::chrono::minutes;
using cxx14::chrono::nanoseconds;
using cxx14::chrono::seconds;
using cxx14::chrono::steady_clock;
using cxx14::chrono::system_clock;
using cxx14::chrono::time_point;
using cxx14::chrono::time_point_cast;

// 只提供 duration 的最小 Clock（与 time_point_test.cpp 同口径）。
struct test_clock
{
  typedef milliseconds duration;
};

typedef time_point<test_clock> test_time_point;
typedef time_point<test_clock, seconds> test_time_point_sec;

} // namespace

// 1.1.1 const 面：const duration 对象上的 observer（count() 为 const 成员）。
TEST(ChronoConst, DurationObserversOnConstObject)
{
  const duration<int> integer_duration(42);
  const duration<double> floating_duration(2.5);
  const seconds whole_seconds(7);
  const milliseconds milli_duration(1500);

  EXPECT_EQ(42, integer_duration.count());
  EXPECT_EQ(2.5, floating_duration.count());
  EXPECT_EQ(7, whole_seconds.count());
  EXPECT_EQ(1500, milli_duration.count());

  const duration<int> &const_ref = integer_duration;
  EXPECT_EQ(42, const_ref.count());

  const duration<int> *const_ptr = &integer_duration;
  EXPECT_EQ(42, const_ptr->count());
}

// 1.1.1 const 面：const duration 对象参与一元/二元算术与比较（const 形参）。
TEST(ChronoConst, DurationArithmeticOnConstObject)
{
  const seconds lhs(10);
  const seconds rhs(3);

  EXPECT_EQ(13, (lhs + rhs).count());
  EXPECT_EQ(7, (lhs - rhs).count());
  EXPECT_EQ(20, (lhs * 2).count());
  EXPECT_EQ(5, (lhs / 2).count());
  EXPECT_EQ(3, (lhs / rhs));
  EXPECT_EQ(1, (lhs % rhs).count());
  EXPECT_EQ(10, (+lhs).count());
  EXPECT_EQ(-10, (-lhs).count());

  EXPECT_TRUE(lhs != rhs);
  EXPECT_TRUE(lhs == seconds(10));
  EXPECT_TRUE(lhs > rhs);
  EXPECT_TRUE(lhs >= rhs);
  EXPECT_TRUE(rhs < lhs);
  EXPECT_TRUE(rhs <= lhs);

  // 跨周期比较：两侧都是 const 对象。
  const milliseconds ten_thousand(10000);
  EXPECT_TRUE(ten_thousand == lhs);
  EXPECT_TRUE(lhs == ten_thousand);
  EXPECT_TRUE(lhs <= ten_thousand);
}

// 1.1.1 const 面：const duration 实参进入 duration_cast / 隐式安全转换 / 拷贝。
TEST(ChronoConst, DurationConversionsFromConstObject)
{
  const seconds source(2);
  const milliseconds wide_source(2500);

  const milliseconds from_source = source; // 安全方向隐式转换
  EXPECT_EQ(2000, from_source.count());

  const milliseconds cast = duration_cast<milliseconds>(source);
  EXPECT_EQ(2000, cast.count());
  const seconds cast_back = duration_cast<seconds>(wide_source);
  EXPECT_EQ(2, cast_back.count());

  const seconds copy(source);
  EXPECT_EQ(2, copy.count());

  seconds assigned(0);
  assigned = source; // 从 const 左值拷贝赋值（const 形参）
  EXPECT_EQ(2, assigned.count());

  const duration<cxx14::int64_t> widened = source;
  EXPECT_EQ(2, widened.count());
  const duration<double> floating = source;
  EXPECT_EQ(2.0, floating.count());
}

// 1.1.1 const 面：const time_point 对象上的 observer（time_since_epoch() const）。
TEST(ChronoConst, TimePointObserversOnConstObject)
{
  const test_time_point epoch;
  EXPECT_EQ(0, epoch.time_since_epoch().count());

  const test_time_point value(milliseconds(1234));
  EXPECT_EQ(1234, value.time_since_epoch().count());

  const test_time_point &const_ref = value;
  EXPECT_EQ(1234, const_ref.time_since_epoch().count());

  const test_time_point *const_ptr = &value;
  EXPECT_EQ(1234, const_ptr->time_since_epoch().count());

  const test_time_point minimum = (test_time_point::min)();
  const test_time_point maximum = (test_time_point::max)();
  EXPECT_TRUE(minimum < value);
  EXPECT_TRUE(value < maximum);
}

// 1.1.1 const 面：const time_point 参与加减、比较、cast 与安全转换构造。
TEST(ChronoConst, TimePointArithmeticOnConstObject)
{
  const test_time_point lhs(milliseconds(5000));
  const test_time_point rhs(milliseconds(2000));

  const test_time_point sum = lhs + milliseconds(500);
  EXPECT_EQ(5500, sum.time_since_epoch().count());

  const test_time_point sum_reversed = milliseconds(500) + lhs;
  EXPECT_EQ(5500, sum_reversed.time_since_epoch().count());

  const test_time_point difference = lhs - milliseconds(500);
  EXPECT_EQ(4500, difference.time_since_epoch().count());

  const milliseconds point_distance = lhs - rhs;
  EXPECT_EQ(3000, point_distance.count());

  EXPECT_TRUE(lhs != rhs);
  EXPECT_TRUE(lhs == test_time_point(milliseconds(5000)));
  EXPECT_TRUE(lhs > rhs);
  EXPECT_TRUE(lhs >= rhs);
  EXPECT_TRUE(rhs < lhs);
  EXPECT_TRUE(rhs <= lhs);

  const test_time_point_sec cast = time_point_cast<seconds>(lhs);
  EXPECT_EQ(5, cast.time_since_epoch().count());

  const test_time_point_sec second_source(seconds(2));
  const test_time_point widened = second_source; // 安全方向隐式转换
  EXPECT_EQ(2000, widened.time_since_epoch().count());
}

// 1.1.1 const 面：const time_point 进入时钟转换（to_time_t 取 const 引用）。
TEST(ChronoConst, ClockConversionAcceptsConstTimePoint)
{
  const system_clock::time_point fixed =
      system_clock::from_time_t(static_cast<std::time_t>(1234567890));
  const std::time_t via_ref = system_clock::to_time_t(fixed);
  EXPECT_EQ(static_cast<std::time_t>(1234567890), via_ref);

  const system_clock::time_point &const_ref = fixed;
  EXPECT_EQ(via_ref, system_clock::to_time_t(const_ref));

  // 时钟 now() 的结果可绑定到 const 对象/const 引用（不比较绝对时刻）。
  const high_resolution_clock::time_point sample = high_resolution_clock::now();
  const high_resolution_clock::time_point &sample_ref = sample;
  EXPECT_TRUE(sample_ref.time_since_epoch().count() >= 0);

#if defined(CXX14_CHRONO_HAS_STEADY_CLOCK) && CXX14_CHRONO_HAS_STEADY_CLOCK
  const steady_clock::time_point steady_sample = steady_clock::now();
  const steady_clock::duration steady_elapsed = steady_sample - steady_sample;
  EXPECT_EQ(0, steady_elapsed.count());
#endif
}

// 1.1.1 const 面：成员函数的 cv 限定 / 返回类型 / 无 ref 限定 精确签名。
// 成员函数指针类型不匹配即编译失败，因此本测试同时锁住：
//   * count()/time_since_epoch() 是「唯一 const 重载」且按值返回 rep/duration；
//   * 一元 +/- 为 const；复合赋值/自增为 mutator，返回左值引用；
//   * 成员函数不是 `&`/`&&` ref 限定（C++14 的 std::chrono 也不带限定）。
TEST(ChronoConst, MemberFunctionCvAndReturnTypes)
{
  typedef duration<int> plain_duration;
  typedef test_time_point point;

  plain_duration::rep (plain_duration::*count_pointer)() const =
      &plain_duration::count;
  plain_duration (plain_duration::*unary_plus_pointer)() const =
      &plain_duration::operator+;
  plain_duration (plain_duration::*unary_minus_pointer)() const =
      &plain_duration::operator-;
  plain_duration &(plain_duration::*plus_assign_pointer)(const plain_duration &) =
      &plain_duration::operator+=;
  plain_duration &(plain_duration::*minus_assign_pointer)(const plain_duration &) =
      &plain_duration::operator-=;
  plain_duration &(plain_duration::*multiply_assign_pointer)(
      const plain_duration::rep &) = &plain_duration::operator*=;
  plain_duration &(plain_duration::*divide_assign_pointer)(
      const plain_duration::rep &) = &plain_duration::operator/=;
  plain_duration &(plain_duration::*pre_increment_pointer)() =
      static_cast<plain_duration &(plain_duration::*)()>(
          &plain_duration::operator++);
  plain_duration (plain_duration::*post_increment_pointer)(int) =
      static_cast<plain_duration (plain_duration::*)(int)>(
          &plain_duration::operator++);

  point::duration (point::*since_epoch_pointer)() const =
      &point::time_since_epoch;
  point &(point::*point_plus_assign_pointer)(const point::duration &) =
      &point::operator+=;
  point &(point::*point_minus_assign_pointer)(const point::duration &) =
      &point::operator-=;

  EXPECT_TRUE(count_pointer != 0);
  EXPECT_TRUE(unary_plus_pointer != 0);
  EXPECT_TRUE(unary_minus_pointer != 0);
  EXPECT_TRUE(plus_assign_pointer != 0);
  EXPECT_TRUE(minus_assign_pointer != 0);
  EXPECT_TRUE(multiply_assign_pointer != 0);
  EXPECT_TRUE(divide_assign_pointer != 0);
  EXPECT_TRUE(pre_increment_pointer != 0);
  EXPECT_TRUE(post_increment_pointer != 0);
  EXPECT_TRUE(since_epoch_pointer != 0);
  EXPECT_TRUE(point_plus_assign_pointer != 0);
  EXPECT_TRUE(point_minus_assign_pointer != 0);
}

// 1.1.1 const 面：自由运算符 / cast / 时钟函数的 const 引用形参精确签名。
// 函数指针类型含形参 cv，类型不匹配即编译失败。
TEST(ChronoConst, FreeAndClockFunctionConstParameters)
{
  seconds (*add_pointer)(const seconds &, const seconds &) =
      &cxx14::chrono::operator+;
  seconds (*subtract_pointer)(const seconds &, const seconds &) =
      &cxx14::chrono::operator-;
  seconds (*multiply_pointer)(const seconds &, const seconds::rep &) =
      &cxx14::chrono::operator*;
  seconds (*divide_pointer)(const seconds &, const seconds::rep &) =
      &cxx14::chrono::operator/;
  bool (*equal_pointer)(const seconds &, const milliseconds &) =
      &cxx14::chrono::operator==;
  bool (*less_pointer)(const seconds &, const milliseconds &) =
      &cxx14::chrono::operator<;
  seconds (*cast_pointer)(const milliseconds &) =
      &cxx14::chrono::duration_cast<seconds>;
  test_time_point (*point_cast_pointer)(const test_time_point &) =
      &cxx14::chrono::time_point_cast<milliseconds>;
  std::time_t (*to_time_t_pointer)(const system_clock::time_point &) =
      &system_clock::to_time_t;
  system_clock::time_point (*from_time_t_pointer)(std::time_t) =
      &system_clock::from_time_t;
  system_clock::time_point (*now_pointer)() = &system_clock::now;

  EXPECT_TRUE(add_pointer != 0);
  EXPECT_TRUE(subtract_pointer != 0);
  EXPECT_TRUE(multiply_pointer != 0);
  EXPECT_TRUE(divide_pointer != 0);
  EXPECT_TRUE(equal_pointer != 0);
  EXPECT_TRUE(less_pointer != 0);
  EXPECT_TRUE(cast_pointer != 0);
  EXPECT_TRUE(point_cast_pointer != 0);
  EXPECT_TRUE(to_time_t_pointer != 0);
  EXPECT_TRUE(from_time_t_pointer != 0);
  EXPECT_TRUE(now_pointer != 0);
  EXPECT_EQ(seconds(12).count(), add_pointer(seconds(5), seconds(7)).count());
  EXPECT_EQ(7, cast_pointer(milliseconds(7500)).count());
}

// 1.1.1 const 面：const 对象在 traits 层的构造/赋值边界。
TEST(ChronoConst, ConstObjectTraitMatrix)
{
  EXPECT_TRUE((cxx14::is_constructible<seconds, const seconds &>::value));
  EXPECT_TRUE((cxx14::is_assignable<seconds &, const seconds &>::value));
  EXPECT_FALSE((cxx14::is_assignable<const seconds &, const seconds &>::value));
  EXPECT_TRUE((cxx14::is_copy_constructible<const seconds>::value));
  CXX14_EXPECT_TRAIT_TRUE((cxx14::is_default_constructible<const seconds>::value));
  EXPECT_TRUE((cxx14::is_convertible<const seconds &, milliseconds>::value));
  EXPECT_TRUE((cxx14::is_nothrow_copy_constructible<seconds>::value));
  EXPECT_TRUE((cxx14::is_nothrow_copy_assignable<seconds>::value));

  EXPECT_TRUE(
      (cxx14::is_constructible<test_time_point, const test_time_point &>::value));
  EXPECT_TRUE(
      (cxx14::is_assignable<test_time_point &, const test_time_point &>::value));
  EXPECT_FALSE((cxx14::is_assignable<const test_time_point &,
                                     const test_time_point &>::value));
  EXPECT_TRUE((cxx14::is_copy_constructible<const test_time_point>::value));
  CXX14_EXPECT_TRAIT_TRUE((cxx14::is_default_constructible<const test_time_point>::value));
}

// 1.1.1 const 面：const 对象作为 common_type 的转换源（公共类型接受 const）。
TEST(ChronoConst, CommonTypeAcceptsConstObject)
{
  const seconds source(3);
  cxx14::common_type<seconds, milliseconds>::type as_milli = source;
  EXPECT_EQ(3000, as_milli.count());

  const milliseconds milli_source(2500);
  cxx14::common_type<seconds, milliseconds>::type from_milli = milli_source;
  EXPECT_EQ(2500, from_milli.count());

  typedef cxx14::common_type<hours, minutes, seconds>::type three_way_type;
  const hours hour_source(1);
  three_way_type three_way = hour_source;
  EXPECT_EQ(3600, three_way.count());
}
