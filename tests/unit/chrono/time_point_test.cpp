// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/chrono/chrono.hpp>
#include <cxx14/type_traits/type_traits.hpp>

namespace
{

using cxx14::chrono::duration;
using cxx14::chrono::milliseconds;
using cxx14::chrono::seconds;
using cxx14::chrono::time_point;
using cxx14::chrono::time_point_cast;

struct test_clock
{
  typedef milliseconds duration;
};

struct other_clock
{
  typedef seconds duration;
};

}

TEST(ChronoTimePoint, TypeAliases)
{
  EXPECT_TRUE((cxx14::is_same<time_point<test_clock>::clock,
                              test_clock>::value));
  EXPECT_TRUE((cxx14::is_same<time_point<test_clock>::duration,
                              milliseconds>::value));
  EXPECT_TRUE((cxx14::is_same<time_point<test_clock>::duration,
                              test_clock::duration>::value));
  EXPECT_TRUE((cxx14::is_same<time_point<test_clock>::rep,
                              cxx14::int64_t>::value));
  EXPECT_TRUE((cxx14::is_same<time_point<test_clock>::period,
                              cxx14::milli>::value));

  EXPECT_TRUE((cxx14::is_same<time_point<test_clock, seconds>::duration,
                              seconds>::value));
  EXPECT_TRUE((cxx14::is_same<time_point<test_clock, seconds>::rep,
                              cxx14::int64_t>::value));
  EXPECT_TRUE((cxx14::is_same<time_point<test_clock, seconds>::period,
                              cxx14::ratio<1> >::value));
}

TEST(ChronoTimePoint, ConstructAndObserve)
{
  const time_point<test_clock> epoch;
  EXPECT_EQ(cxx14::int64_t(0), epoch.time_since_epoch().count());

  const time_point<test_clock> from_duration(milliseconds(5));
  EXPECT_EQ(cxx14::int64_t(5), from_duration.time_since_epoch().count());

  EXPECT_FALSE((cxx14::is_convertible<milliseconds,
                                      time_point<test_clock> >::value));
  EXPECT_FALSE((cxx14::is_convertible<cxx14::int64_t,
                                      time_point<test_clock> >::value));

  const time_point<test_clock, seconds> seconds_point(seconds(2));
  const time_point<test_clock> milli_point(seconds_point);
  EXPECT_EQ(cxx14::int64_t(2000), milli_point.time_since_epoch().count());
}

TEST(ChronoTimePoint, ConvertingConstruction)
{
  EXPECT_TRUE((cxx14::is_convertible<time_point<test_clock, seconds>,
                                     time_point<test_clock> >::value));
  EXPECT_FALSE((cxx14::is_convertible<time_point<test_clock>,
                                      time_point<test_clock, seconds> >::value));

  EXPECT_FALSE((cxx14::is_convertible<time_point<other_clock, seconds>,
                                      time_point<test_clock> >::value));
  EXPECT_FALSE((cxx14::is_convertible<time_point<test_clock, seconds>,
                                      time_point<other_clock, seconds> >::value));

  EXPECT_TRUE((cxx14::is_convertible<time_point<test_clock, milliseconds>,
                                     time_point<test_clock,
                                                duration<double> > >::value));
}

TEST(ChronoTimePoint, TimeSinceEpoch)
{
  const time_point<test_clock> point(milliseconds(7));

  const milliseconds &elapsed = point.time_since_epoch();
  EXPECT_EQ(cxx14::int64_t(7), elapsed.count());
  EXPECT_EQ(cxx14::int64_t(7), point.time_since_epoch().count());

  const time_point<test_clock, seconds> seconds_point(seconds(-3));
  const seconds &seconds_elapsed = seconds_point.time_since_epoch();
  EXPECT_EQ(cxx14::int64_t(-3), seconds_elapsed.count());
}

TEST(ChronoTimePoint, MemberArithmetic)
{
  time_point<test_clock> point(milliseconds(100));

  time_point<test_clock> &after_add = (point += milliseconds(50));
  EXPECT_TRUE((&point == &after_add));
  EXPECT_EQ(cxx14::int64_t(150), point.time_since_epoch().count());

  time_point<test_clock> &after_sub = (point -= milliseconds(30));
  EXPECT_TRUE((&point == &after_sub));
  EXPECT_EQ(cxx14::int64_t(120), point.time_since_epoch().count());

  point -= milliseconds(120);
  EXPECT_EQ(cxx14::int64_t(0), point.time_since_epoch().count());
}

TEST(ChronoTimePoint, SpecialValues)
{
  const time_point<test_clock> lowest = time_point<test_clock>::min();
  const time_point<test_clock> highest = time_point<test_clock>::max();

  EXPECT_EQ(milliseconds::min().count(), lowest.time_since_epoch().count());
  EXPECT_EQ(milliseconds::max().count(), highest.time_since_epoch().count());

  EXPECT_TRUE(lowest < highest);
  EXPECT_TRUE(lowest != highest);
  EXPECT_TRUE(lowest <= highest);
  EXPECT_FALSE(highest < lowest);
  EXPECT_TRUE(highest >= lowest);
}

TEST(ChronoTimePoint, Cast)
{
  const time_point<test_clock, seconds> seconds_point(seconds(2));
  const time_point<test_clock> milli_point =
    time_point_cast<milliseconds>(seconds_point);
  EXPECT_EQ(cxx14::int64_t(2000), milli_point.time_since_epoch().count());

  const time_point<test_clock, seconds> truncated =
    time_point_cast<seconds>(time_point<test_clock>(milliseconds(-1500)));
  EXPECT_EQ(cxx14::int64_t(-1), truncated.time_since_epoch().count());

  typedef duration<double> double_seconds;
  const time_point<test_clock, double_seconds> floating =
    time_point_cast<double_seconds>(
      time_point<test_clock>(milliseconds(1500)));
  EXPECT_EQ(1.5, floating.time_since_epoch().count());

  const time_point<test_clock> identity =
    time_point_cast<milliseconds>(time_point<test_clock>(milliseconds(42)));
  EXPECT_EQ(cxx14::int64_t(42), identity.time_since_epoch().count());
}

TEST(ChronoTimePoint, FreeArithmetic)
{
  const time_point<test_clock, seconds> point(seconds(2));

  const time_point<test_clock> after_add = point + milliseconds(500);
  EXPECT_EQ(cxx14::int64_t(2500), after_add.time_since_epoch().count());

  const time_point<test_clock> add_commuted = milliseconds(500) + point;
  EXPECT_EQ(cxx14::int64_t(2500), add_commuted.time_since_epoch().count());

  const time_point<test_clock> after_sub = point - milliseconds(500);
  EXPECT_EQ(cxx14::int64_t(1500), after_sub.time_since_epoch().count());

  const milliseconds difference =
    time_point<test_clock, seconds>(seconds(3)) -
    time_point<test_clock>(milliseconds(500));
  EXPECT_EQ(cxx14::int64_t(2500), difference.count());

  const milliseconds same_duration_difference =
    time_point<test_clock>(milliseconds(900)) -
    time_point<test_clock>(milliseconds(400));
  EXPECT_EQ(cxx14::int64_t(500), same_duration_difference.count());
}

TEST(ChronoTimePoint, Comparisons)
{
  const time_point<test_clock, seconds> one_second(seconds(1));
  const time_point<test_clock> thousand_millis(milliseconds(1000));
  const time_point<test_clock> later(milliseconds(1500));

  EXPECT_TRUE(one_second == thousand_millis);
  EXPECT_FALSE(one_second != thousand_millis);
  EXPECT_FALSE(one_second == later);
  EXPECT_TRUE(one_second != later);

  EXPECT_TRUE(one_second < later);
  EXPECT_FALSE(later < one_second);
  EXPECT_TRUE(one_second <= thousand_millis);
  EXPECT_TRUE(later > one_second);
  EXPECT_TRUE(later >= thousand_millis);
  EXPECT_FALSE(one_second > thousand_millis);

  EXPECT_TRUE(one_second > time_point<test_clock>());
  EXPECT_FALSE(one_second < time_point<test_clock>());
}
