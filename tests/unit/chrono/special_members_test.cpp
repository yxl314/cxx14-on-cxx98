// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/chrono/chrono.hpp>
#include <cxx14/type_traits/type_traits.hpp>

namespace
{

using cxx14::chrono::duration;
using cxx14::chrono::high_resolution_clock;
using cxx14::chrono::milliseconds;
using cxx14::chrono::seconds;
using cxx14::chrono::steady_clock;
using cxx14::chrono::system_clock;
using cxx14::chrono::time_point;

struct test_clock
{
  typedef milliseconds duration;
};

typedef time_point<test_clock> test_time_point;

}

TEST(ChronoSpecial, CopyAndDestructorSemantics)
{
  seconds source(5);
  seconds copy(source);
  EXPECT_EQ(5, copy.count());

  seconds assigned(0);
  assigned = source;
  EXPECT_EQ(5, assigned.count());

  seconds self(7);
  seconds *self_pointer = &self;
  self = *self_pointer;
  EXPECT_EQ(7, self.count());

  const seconds const_source(9);
  seconds from_const(const_source);
  from_const = const_source;
  EXPECT_EQ(9, from_const.count());

  duration<int> narrow(3);
  duration<long> wide(4);
  narrow = wide;
  EXPECT_EQ(4, narrow.count());

  test_time_point point(milliseconds(1000));
  test_time_point point_copy(point);
  point_copy = point;
  EXPECT_EQ(1000, point_copy.time_since_epoch().count());

  EXPECT_TRUE((cxx14::is_destructible<seconds>::value));
  EXPECT_TRUE((cxx14::is_copy_constructible<seconds>::value));
  EXPECT_TRUE((cxx14::is_copy_assignable<seconds>::value));
  EXPECT_TRUE((cxx14::is_nothrow_copy_constructible<seconds>::value));
  EXPECT_TRUE((cxx14::is_destructible<test_time_point>::value));
}

TEST(ChronoSpecial, DefaultConstructionContract)
{
  duration<int> default_initialized;
  duration<int> value_initialized = duration<int>();
  duration<int> braced = duration<int>();
  duration<double> floating;
  seconds whole_seconds;

  EXPECT_EQ(0, default_initialized.count());
  EXPECT_EQ(0, value_initialized.count());
  EXPECT_EQ(0, braced.count());
  EXPECT_EQ(0.0, floating.count());
  EXPECT_EQ(0, whole_seconds.count());

  test_time_point point;
  EXPECT_EQ(0, point.time_since_epoch().count());

  system_clock clock_value;
  steady_clock steady_value;
  high_resolution_clock hires_value;
  (void)clock_value;
  (void)steady_value;
  (void)hires_value;

  cxx14::ratio<1, 2> ratio_value;
  (void)ratio_value;
}

TEST(ChronoSpecial, TrivialityAndSpecialMemberTraits)
{
  EXPECT_TRUE((cxx14::is_trivially_copyable<duration<int> >::value));
  EXPECT_TRUE((cxx14::is_trivially_copyable<seconds>::value));
  EXPECT_TRUE((cxx14::is_trivially_copyable<test_time_point>::value));
  EXPECT_TRUE((cxx14::is_trivially_copy_constructible<seconds>::value));
  EXPECT_TRUE((cxx14::is_trivially_copy_assignable<seconds>::value));
  EXPECT_TRUE((cxx14::is_trivially_destructible<seconds>::value));
  EXPECT_TRUE((cxx14::is_nothrow_copy_assignable<seconds>::value));

  EXPECT_FALSE((cxx14::is_trivial<seconds>::value));
  EXPECT_FALSE((cxx14::is_nothrow_default_constructible<seconds>::value));

  EXPECT_TRUE((cxx14::is_trivial<cxx14::ratio<1, 2> >::value));
  EXPECT_TRUE((cxx14::is_empty<system_clock>::value));
  EXPECT_TRUE((cxx14::is_empty<steady_clock>::value));
}

TEST(ChronoSpecial, ConstructorArityStrictness)
{
  EXPECT_TRUE((cxx14::is_constructible<milliseconds, seconds>::value));
  EXPECT_TRUE((cxx14::is_constructible<test_time_point,
                                       const test_time_point &>::value));

  EXPECT_FALSE((cxx14::is_constructible<seconds, int, int>::value));
  EXPECT_FALSE((cxx14::is_constructible<seconds, int, void *>::value));
  EXPECT_FALSE((cxx14::is_constructible<seconds, int, int, int>::value));
  EXPECT_FALSE((cxx14::is_constructible<milliseconds, seconds, int>::value));
  EXPECT_FALSE((cxx14::is_constructible<milliseconds, seconds,
                                        void *>::value));
  EXPECT_FALSE((cxx14::is_constructible<test_time_point,
                                        const test_time_point &, int>::value));
  EXPECT_FALSE((cxx14::is_constructible<test_time_point, seconds, int>::value));
}

TEST(ChronoSpecial, ExplicitConstructionBoundaries)
{
  EXPECT_FALSE((cxx14::is_convertible<int, seconds>::value));
  EXPECT_FALSE((cxx14::is_convertible<double, seconds>::value));
  EXPECT_FALSE((cxx14::is_convertible<seconds, test_time_point>::value));

  EXPECT_TRUE((cxx14::is_convertible<const seconds &, milliseconds>::value));
  EXPECT_FALSE((cxx14::is_convertible<const duration<double> &,
                                      duration<long> >::value));
  EXPECT_FALSE((cxx14::is_convertible<const milliseconds &, seconds>::value));
}

TEST(ChronoSpecial, SpecialMemberSignatures)
{
  seconds &(seconds::*assign_pointer)(const seconds &) = &seconds::operator=;
  duration<int> &(duration<int>::*narrow_assign_pointer)(
      const duration<int> &) = &duration<int>::operator=;
  test_time_point &(test_time_point::*point_assign_pointer)(
      const test_time_point &) = &test_time_point::operator=;

  EXPECT_TRUE(assign_pointer != 0);
  EXPECT_TRUE(narrow_assign_pointer != 0);
  EXPECT_TRUE(point_assign_pointer != 0);

  seconds lhs(1);
  seconds rhs(2);
  (lhs.*assign_pointer)(rhs);
  EXPECT_EQ(2, lhs.count());
}

TEST(ChronoSpecial, ClockSpecialMembers)
{
  EXPECT_TRUE((cxx14::is_empty<system_clock>::value));
  EXPECT_TRUE((cxx14::is_empty<high_resolution_clock>::value));
  EXPECT_EQ(1u, static_cast<unsigned>(sizeof(system_clock)));
  EXPECT_EQ(1u, static_cast<unsigned>(sizeof(steady_clock)));
  EXPECT_TRUE((cxx14::is_copy_constructible<system_clock>::value));
  EXPECT_TRUE((cxx14::is_copy_assignable<system_clock>::value));
  EXPECT_FALSE((cxx14::is_polymorphic<system_clock>::value));
  EXPECT_FALSE((cxx14::is_polymorphic<steady_clock>::value));

  const bool *steady_flag = &system_clock::is_steady;
  EXPECT_TRUE(steady_flag != 0);
  EXPECT_FALSE(system_clock::is_steady);
  EXPECT_TRUE(steady_clock::is_steady);
  EXPECT_TRUE((cxx14::is_same<high_resolution_clock, system_clock>::value));
}

TEST(ChronoSpecial, RatioSpecialMembers)
{
  cxx14::ratio<1, 2> value;
  cxx14::ratio<1, 2> copy(value);
  cxx14::ratio<1, 2> assigned;
  assigned = copy;

  const cxx14::intmax_t &num = cxx14::ratio<1, 2>::num;
  const cxx14::intmax_t &den = cxx14::ratio<1, 2>::den;
  const cxx14::intmax_t *num_pointer = &cxx14::ratio<1, 2>::num;
  EXPECT_EQ(1, num);
  EXPECT_EQ(2, den);
  EXPECT_TRUE(num_pointer != 0);

  EXPECT_TRUE((cxx14::is_empty<cxx14::ratio<1, 2> >::value));
  EXPECT_TRUE((cxx14::is_trivial<cxx14::ratio<1, 2> >::value));
  EXPECT_TRUE((cxx14::is_trivially_copyable<cxx14::ratio<1, 2> >::value));
  EXPECT_EQ(1u, static_cast<unsigned>(sizeof(cxx14::ratio<1, 2>)));

  cxx14::ratio_add<cxx14::ratio<1, 2>, cxx14::ratio<1, 3> > sum;
  (void)sum;
  EXPECT_TRUE((
      cxx14::is_same<cxx14::ratio_add<cxx14::ratio<1, 2>,
                                      cxx14::ratio<1, 3> >::type,
                     cxx14::ratio<5, 6> >::value));
}

TEST(ChronoSpecial, DerivationAndAggregateBoundaries)
{
  struct derived_duration : seconds
  {
    derived_duration() : seconds(2) { }
  };
  struct derived_clock : system_clock
  {
  };

  derived_duration value;
  derived_duration copy(value);
  copy = value;
  EXPECT_EQ(2, copy.count());

  derived_clock clock_copy;
  derived_clock clock_assigned;
  clock_assigned = clock_copy;
  (void)clock_assigned;
}

TEST(ChronoSpecial, PrivateStateEncapsulation)
{
  EXPECT_EQ(sizeof(int), sizeof(duration<int>));
  EXPECT_EQ(sizeof(double), sizeof(duration<double>));
  EXPECT_EQ(sizeof(seconds::rep), sizeof(seconds));
  EXPECT_EQ(sizeof(test_time_point), sizeof(test_time_point::duration));
}
