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
using cxx14::chrono::milliseconds;
using cxx14::chrono::seconds;
using cxx14::chrono::system_clock;
using cxx14::chrono::time_point;
using cxx14::chrono::time_point_cast;

struct test_clock
{
  typedef milliseconds duration;
};

typedef time_point<test_clock> test_time_point;
typedef time_point<test_clock, seconds> test_time_point_sec;

seconds make_seconds(int value)
{
  return seconds(value);
}

test_time_point make_time_point(int value)
{
  return test_time_point(milliseconds(value));
}

}

TEST(ChronoRef, MemberPointerSignatures)
{
  typedef duration<int> plain_duration;
  typedef test_time_point point;

  plain_duration::rep (plain_duration::*count_pointer)() const =
      &plain_duration::count;
  plain_duration (plain_duration::*unary_plus_pointer)() const =
      &plain_duration::operator+;
  plain_duration (plain_duration::*unary_minus_pointer)() const =
      &plain_duration::operator-;
  plain_duration &(plain_duration::*pre_increment_pointer)() =
      static_cast<plain_duration &(plain_duration::*)()>(
          &plain_duration::operator++);
  plain_duration (plain_duration::*post_increment_pointer)(int) =
      static_cast<plain_duration (plain_duration::*)(int)>(
          &plain_duration::operator++);
  plain_duration &(plain_duration::*pre_decrement_pointer)() =
      static_cast<plain_duration &(plain_duration::*)()>(
          &plain_duration::operator--);
  plain_duration (plain_duration::*post_decrement_pointer)(int) =
      static_cast<plain_duration (plain_duration::*)(int)>(
          &plain_duration::operator--);
  plain_duration &(plain_duration::*plus_assign_pointer)(const plain_duration &) =
      &plain_duration::operator+=;
  plain_duration &(plain_duration::*minus_assign_pointer)(const plain_duration &) =
      &plain_duration::operator-=;
  plain_duration &(plain_duration::*multiply_assign_pointer)(
      const plain_duration::rep &) = &plain_duration::operator*=;
  plain_duration &(plain_duration::*divide_assign_pointer)(
      const plain_duration::rep &) = &plain_duration::operator/=;
  plain_duration &(plain_duration::*mod_assign_pointer)(const plain_duration &) =
      static_cast<plain_duration &(plain_duration::*)(const plain_duration &)>(
          &plain_duration::operator%=);
  plain_duration &(plain_duration::*mod_assign_rep_pointer)(
      const plain_duration::rep &) =
      static_cast<plain_duration &(plain_duration::*)(
          const plain_duration::rep &)>(&plain_duration::operator%=);

  point::duration (point::*since_epoch_pointer)() const =
      &point::time_since_epoch;
  point &(point::*point_plus_assign_pointer)(const point::duration &) =
      &point::operator+=;
  point &(point::*point_minus_assign_pointer)(const point::duration &) =
      &point::operator-=;

  EXPECT_TRUE(count_pointer != 0);
  EXPECT_TRUE(unary_plus_pointer != 0);
  EXPECT_TRUE(unary_minus_pointer != 0);
  EXPECT_TRUE(pre_increment_pointer != 0);
  EXPECT_TRUE(post_increment_pointer != 0);
  EXPECT_TRUE(pre_decrement_pointer != 0);
  EXPECT_TRUE(post_decrement_pointer != 0);
  EXPECT_TRUE(plus_assign_pointer != 0);
  EXPECT_TRUE(minus_assign_pointer != 0);
  EXPECT_TRUE(multiply_assign_pointer != 0);
  EXPECT_TRUE(divide_assign_pointer != 0);
  EXPECT_TRUE(mod_assign_pointer != 0);
  EXPECT_TRUE(mod_assign_rep_pointer != 0);
  EXPECT_TRUE(since_epoch_pointer != 0);
  EXPECT_TRUE(point_plus_assign_pointer != 0);
  EXPECT_TRUE(point_minus_assign_pointer != 0);
}

TEST(ChronoRef, RvalueObserverAndArithmeticCalls)
{
  EXPECT_EQ(1, seconds(1).count());
  EXPECT_EQ(10, (+seconds(10)).count());
  EXPECT_EQ(-10, (-seconds(10)).count());

  EXPECT_EQ(3, (seconds(1) + seconds(2)).count());
  EXPECT_EQ(3, (seconds(5) - seconds(2)).count());
  EXPECT_EQ(4, (seconds(2) * 2).count());
  EXPECT_EQ(4, (2 * seconds(2)).count());
  EXPECT_EQ(2, (seconds(4) / 2).count());
  EXPECT_EQ(2, (seconds(5) / seconds(2)));
  EXPECT_EQ(1, (seconds(5) % seconds(2)).count());

  EXPECT_TRUE(seconds(1) == seconds(1));
  EXPECT_TRUE(seconds(1) != seconds(2));
  EXPECT_TRUE(seconds(1) < seconds(2));
  EXPECT_TRUE(seconds(1) <= seconds(2));
  EXPECT_TRUE(seconds(2) > seconds(1));
  EXPECT_TRUE(seconds(2) >= seconds(1));

  EXPECT_EQ(3, (seconds(1) + seconds(2)).count());
}

TEST(ChronoRef, RvalueCastsAndConversions)
{
  const milliseconds cast = duration_cast<milliseconds>(seconds(2));
  EXPECT_EQ(2000, cast.count());

  const seconds cast_back =
      duration_cast<seconds>(duration_cast<milliseconds>(seconds(2)));
  EXPECT_EQ(2, cast_back.count());

  const milliseconds implicit_from_rvalue = seconds(3);
  EXPECT_EQ(3000, implicit_from_rvalue.count());

  const duration<long> converted(seconds(4));
  EXPECT_EQ(4, converted.count());

  const duration<double> floating = seconds(5);
  EXPECT_EQ(5.0, floating.count());

  const seconds copied(seconds(6));
  EXPECT_EQ(6, copied.count());

  seconds assigned(0);
  assigned = seconds(7);
  EXPECT_EQ(7, assigned.count());

  const seconds &bound = seconds(8);
  EXPECT_EQ(8, bound.count());
}

TEST(ChronoRef, RvalueMutatorCalls)
{
  make_seconds(1) += make_seconds(2);
  ++make_seconds(1);
  make_seconds(1)--;
  make_seconds(1) = make_seconds(2);
  make_seconds(4) *= 2;
  make_seconds(4) /= 2;
  make_seconds(4) %= make_seconds(3);
  make_seconds(4) %= 3;

  make_time_point(1) += milliseconds(2);
  make_time_point(1) -= milliseconds(2);

  seconds value = make_seconds(10);
  value += make_seconds(5);
  EXPECT_EQ(15, value.count());
}

TEST(ChronoRef, RvalueTimePointCalls)
{
  EXPECT_EQ(0, test_time_point().time_since_epoch().count());
  EXPECT_EQ(1, (test_time_point() + milliseconds(1)).time_since_epoch().count());
  EXPECT_EQ(0, (make_time_point(5) - make_time_point(5)).count());
  EXPECT_EQ(-4, (test_time_point() - milliseconds(4)).time_since_epoch().count());
  EXPECT_TRUE(test_time_point() == test_time_point(milliseconds(0)));
  EXPECT_TRUE(test_time_point() < test_time_point(milliseconds(1)));

  const test_time_point_sec cast = time_point_cast<seconds>(make_time_point(2500));
  EXPECT_EQ(2, cast.time_since_epoch().count());

  const test_time_point_sec source(seconds(2));
  const test_time_point widened = source;
  EXPECT_EQ(2000, widened.time_since_epoch().count());

  const test_time_point &bound = test_time_point();
  EXPECT_EQ(0, bound.time_since_epoch().count());
}

TEST(ChronoRef, RvalueClockFunctions)
{
  const cxx14::int64_t whole = system_clock::to_time_t(
      system_clock::from_time_t(1234567890));
  EXPECT_EQ(cxx14::int64_t(1234567890), whole);

  EXPECT_TRUE(system_clock::now().time_since_epoch().count() >= 0);
  EXPECT_TRUE(cxx14::chrono::high_resolution_clock::now()
                  .time_since_epoch()
                  .count() >= 0);

  const cxx14::chrono::steady_clock::time_point steady_sample =
      cxx14::chrono::steady_clock::now();
  const cxx14::chrono::steady_clock::duration elapsed =
      steady_sample - cxx14::chrono::steady_clock::now();
  (void)elapsed;
  EXPECT_TRUE(cxx14::chrono::steady_clock::now().time_since_epoch().count() >= 0);
}

TEST(ChronoRef, StaticConstMemberLvalueBoundaries)
{
  const bool &steady_flag = system_clock::is_steady;
  EXPECT_FALSE(steady_flag);

  const bool *steady_flag_pointer = &system_clock::is_steady;
  EXPECT_TRUE(steady_flag_pointer != 0);

  const cxx14::intmax_t &ratio_num = cxx14::ratio<1, 2>::num;
  EXPECT_EQ(1, ratio_num);

  const cxx14::intmax_t *ratio_num_pointer = &cxx14::ratio<1, 2>::num;
  EXPECT_TRUE(ratio_num_pointer != 0);
  EXPECT_EQ(2, (cxx14::ratio<1, 2>::den));
}

TEST(ChronoRef, LvalueCallsUnchanged)
{
  seconds value(10);
  EXPECT_EQ(10, value.count());
  EXPECT_EQ(10, (+value).count());
  EXPECT_EQ(-10, (-value).count());

  value += seconds(1);
  EXPECT_EQ(11, value.count());
  value -= seconds(1);
  EXPECT_EQ(10, value.count());
  value *= 2;
  EXPECT_EQ(20, value.count());
  value /= 2;
  EXPECT_EQ(10, value.count());
  value %= seconds(3);
  EXPECT_EQ(1, value.count());

  EXPECT_EQ(2, (++value).count());
  EXPECT_EQ(2, (value++).count());
  EXPECT_EQ(3, value.count());
  EXPECT_EQ(2, (--value).count());
  EXPECT_EQ(2, (value--).count());
  EXPECT_EQ(1, value.count());

  test_time_point point(milliseconds(1000));
  point += milliseconds(500);
  EXPECT_EQ(1500, point.time_since_epoch().count());
  point -= milliseconds(500);
  EXPECT_EQ(1000, point.time_since_epoch().count());
  EXPECT_EQ(1000, point.time_since_epoch().count());
}

TEST(ChronoRef, RvalueTraitMatrix)
{
  EXPECT_TRUE((cxx14::is_move_constructible<seconds>::value));
  EXPECT_TRUE((cxx14::is_nothrow_move_constructible<seconds>::value));
  EXPECT_TRUE((cxx14::is_move_assignable<seconds>::value));
  EXPECT_TRUE((cxx14::is_nothrow_move_assignable<seconds>::value));
  EXPECT_TRUE((cxx14::is_copy_constructible<seconds>::value));
  EXPECT_TRUE((cxx14::is_nothrow_copy_constructible<seconds>::value));
  EXPECT_TRUE((cxx14::is_assignable<seconds &, const seconds &>::value));
  EXPECT_TRUE((cxx14::is_assignable<seconds &, seconds>::value));
  EXPECT_FALSE((cxx14::is_assignable<const seconds &, seconds>::value));
  EXPECT_TRUE((cxx14::is_constructible<seconds, const seconds &>::value));
  EXPECT_TRUE((cxx14::is_convertible<const seconds &, milliseconds>::value));
  EXPECT_FALSE((cxx14::is_convertible<milliseconds, seconds>::value));

  EXPECT_TRUE((cxx14::is_move_constructible<test_time_point>::value));
  EXPECT_TRUE((cxx14::is_move_assignable<test_time_point>::value));
  EXPECT_TRUE((cxx14::is_assignable<test_time_point &,
                                    const test_time_point &>::value));
  EXPECT_TRUE((cxx14::is_convertible<const test_time_point_sec &,
                                     test_time_point>::value));
  EXPECT_FALSE((cxx14::is_convertible<const test_time_point &,
                                      test_time_point_sec>::value));
}

TEST(ChronoRef, FreeFunctionConstReferenceParameters)
{
  seconds (*add_pointer)(const seconds &, const seconds &) =
      &cxx14::chrono::operator+;
  seconds (*subtract_pointer)(const seconds &, const seconds &) =
      &cxx14::chrono::operator-;
  bool (*equal_pointer)(const seconds &, const milliseconds &) =
      &cxx14::chrono::operator==;
  bool (*less_pointer)(const seconds &, const milliseconds &) =
      &cxx14::chrono::operator<;
  seconds (*multiply_pointer)(const seconds &, const seconds::rep &) =
      &cxx14::chrono::operator*;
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
  EXPECT_TRUE(equal_pointer != 0);
  EXPECT_TRUE(less_pointer != 0);
  EXPECT_TRUE(multiply_pointer != 0);
  EXPECT_TRUE(cast_pointer != 0);
  EXPECT_TRUE(point_cast_pointer != 0);
  EXPECT_TRUE(to_time_t_pointer != 0);
  EXPECT_TRUE(from_time_t_pointer != 0);
  EXPECT_TRUE(now_pointer != 0);

  EXPECT_EQ(7, add_pointer(seconds(3), seconds(4)).count());
  EXPECT_EQ(7, cast_pointer(milliseconds(7500)).count());
}
