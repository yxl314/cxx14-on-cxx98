// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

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

struct test_clock
{
  typedef milliseconds duration;
};

typedef time_point<test_clock> test_time_point;
typedef time_point<test_clock, seconds> test_time_point_sec;

}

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

  const milliseconds ten_thousand(10000);
  EXPECT_TRUE(ten_thousand == lhs);
  EXPECT_TRUE(lhs == ten_thousand);
  EXPECT_TRUE(lhs <= ten_thousand);
}

TEST(ChronoConst, DurationConversionsFromConstObject)
{
  const seconds source(2);
  const milliseconds wide_source(2500);

  const milliseconds from_source = source;
  EXPECT_EQ(2000, from_source.count());

  const milliseconds cast = duration_cast<milliseconds>(source);
  EXPECT_EQ(2000, cast.count());
  const seconds cast_back = duration_cast<seconds>(wide_source);
  EXPECT_EQ(2, cast_back.count());

  const seconds copy(source);
  EXPECT_EQ(2, copy.count());

  seconds assigned(0);
  assigned = source;
  EXPECT_EQ(2, assigned.count());

  const duration<cxx14::int64_t> widened = source;
  EXPECT_EQ(2, widened.count());
  const duration<double> floating = source;
  EXPECT_EQ(2.0, floating.count());
}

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
  const test_time_point widened = second_source;
  EXPECT_EQ(2000, widened.time_since_epoch().count());
}

TEST(ChronoConst, ClockConversionAcceptsConstTimePoint)
{
  const system_clock::time_point fixed = system_clock::from_time_t(1234567890);
  const cxx14::int64_t via_ref = system_clock::to_time_t(fixed);
  EXPECT_EQ(cxx14::int64_t(1234567890), via_ref);

  const system_clock::time_point &const_ref = fixed;
  EXPECT_EQ(via_ref, system_clock::to_time_t(const_ref));

  const high_resolution_clock::time_point sample = high_resolution_clock::now();
  const high_resolution_clock::time_point &sample_ref = sample;
  EXPECT_TRUE(sample_ref.time_since_epoch().count() >= 0);

  const steady_clock::time_point steady_sample = steady_clock::now();
  const steady_clock::duration steady_elapsed = steady_sample - steady_sample;
  EXPECT_EQ(0, steady_elapsed.count());
}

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

TEST(ChronoConst, ConstObjectTraitMatrix)
{
  EXPECT_TRUE((cxx14::is_constructible<seconds, const seconds &>::value));
  EXPECT_TRUE((cxx14::is_assignable<seconds &, const seconds &>::value));
  EXPECT_FALSE((cxx14::is_assignable<const seconds &, const seconds &>::value));
  EXPECT_TRUE((cxx14::is_copy_constructible<const seconds>::value));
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
}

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
