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
using cxx14::chrono::microseconds;
using cxx14::chrono::milliseconds;
using cxx14::chrono::nanoseconds;
using cxx14::chrono::seconds;
using cxx14::chrono::time_point;

struct common_type_clock
{
  typedef seconds duration;
};

}

TEST(ChronoCommonType, DurationBinary)
{
  EXPECT_TRUE((cxx14::is_same<cxx14::common_type<seconds,
                                                 milliseconds>::type,
                              milliseconds>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::common_type<milliseconds,
                                                 seconds>::type,
                              milliseconds>::value));

  EXPECT_TRUE((cxx14::is_same<
                 cxx14::common_type<duration<int, cxx14::ratio<1, 3> >,
                                    duration<int, cxx14::ratio<1, 6> > >::type,
                 duration<int, cxx14::ratio<1, 6> > >::value));

  EXPECT_TRUE((cxx14::is_same<
                 cxx14::common_type<duration<int, cxx14::milli>,
                                    duration<double, cxx14::ratio<1> > >::type,
                 duration<double, cxx14::milli> >::value));

  EXPECT_TRUE((cxx14::is_same<cxx14::common_type<duration<short>,
                                                 duration<short> >::type,
                              duration<short> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::common_type<duration<int>,
                                                 duration<cxx14::int64_t> >::type,
                              duration<cxx14::int64_t> >::value));

  EXPECT_TRUE((cxx14::is_same<
                 cxx14::common_type<duration<int, cxx14::ratio<2, 3> >,
                                    duration<int, cxx14::ratio<3, 5> > >::type,
                 duration<int, cxx14::ratio<1, 15> > >::value));
  EXPECT_TRUE((cxx14::is_same<
                 cxx14::common_type<duration<int, cxx14::ratio<2, 3> >,
                                    duration<int, cxx14::ratio<3, 2> > >::type,
                 duration<int, cxx14::ratio<1, 6> > >::value));

  const cxx14::common_type<seconds, milliseconds>::type converted(seconds(1));
  EXPECT_EQ(cxx14::int64_t(1000), converted.count());
}

TEST(ChronoCommonType, TimePointBinary)
{
  EXPECT_TRUE((cxx14::is_same<
                 cxx14::common_type<time_point<common_type_clock, seconds>,
                                    time_point<common_type_clock,
                                               milliseconds> >::type,
                 time_point<common_type_clock, milliseconds> >::value));

  EXPECT_TRUE((cxx14::is_same<
                 cxx14::common_type<
                   time_point<common_type_clock,
                              duration<int, cxx14::milli> >,
                   time_point<common_type_clock,
                              duration<double, cxx14::ratio<1> > > >::type,
                 time_point<common_type_clock,
                            duration<double, cxx14::milli> > >::value));

  const cxx14::common_type<time_point<common_type_clock, seconds>,
                           time_point<common_type_clock, milliseconds> >::type
    converted(time_point<common_type_clock, seconds>(seconds(2)));
  EXPECT_EQ(cxx14::int64_t(2000), converted.time_since_epoch().count());
}

TEST(ChronoCommonType, DurationTernaryToOctal)
{
  EXPECT_TRUE((cxx14::is_same<
                 cxx14::common_type<seconds, milliseconds,
                                    microseconds>::type,
                 microseconds>::value));

  EXPECT_TRUE((cxx14::is_same<
                 cxx14::common_type<seconds, milliseconds, microseconds,
                                    nanoseconds>::type,
                 nanoseconds>::value));
  EXPECT_TRUE((cxx14::is_same<
                 cxx14::common_type<seconds, milliseconds, microseconds,
                                    nanoseconds, milliseconds>::type,
                 nanoseconds>::value));
  EXPECT_TRUE((cxx14::is_same<
                 cxx14::common_type<seconds, milliseconds, microseconds,
                                    nanoseconds, seconds, milliseconds>::type,
                 nanoseconds>::value));
  EXPECT_TRUE((cxx14::is_same<
                 cxx14::common_type<seconds, milliseconds, microseconds,
                                    nanoseconds, seconds, milliseconds,
                                    duration<cxx14::int64_t,
                                             cxx14::deci> >::type,
                 nanoseconds>::value));
  EXPECT_TRUE((cxx14::is_same<
                 cxx14::common_type<seconds, milliseconds, microseconds,
                                    nanoseconds, seconds, milliseconds,
                                    duration<cxx14::int64_t, cxx14::deci>,
                                    duration<cxx14::int64_t,
                                             cxx14::centi> >::type,
                 nanoseconds>::value));

  EXPECT_TRUE((cxx14::is_same<
                 cxx14::common_type<seconds, milliseconds, microseconds>::type,
                 cxx14::common_type<
                   cxx14::common_type<seconds, milliseconds>::type,
                   microseconds>::type>::value));
  EXPECT_TRUE((cxx14::is_same<
                 cxx14::common_type<seconds, milliseconds, microseconds,
                                    nanoseconds>::type,
                 cxx14::common_type<
                   cxx14::common_type<seconds, milliseconds,
                                      microseconds>::type,
                   nanoseconds>::type>::value));

  EXPECT_TRUE((cxx14::is_same<
                 cxx14::common_type<duration<short>, duration<short>,
                                    duration<short> >::type,
                 duration<short> >::value));

  typedef cxx14::common_type<seconds,
                             duration<cxx14::int64_t, cxx14::ratio<1, 3000> >,
                             duration<cxx14::int64_t,
                                      cxx14::ratio<1, 3000> > >::type
    three_way_type;
  const three_way_type three_way(seconds(1000000));
  EXPECT_EQ(cxx14::int64_t(3) * 1000000000, three_way.count());
}

TEST(ChronoCommonType, TimePointTernaryToOctal)
{
  typedef time_point<common_type_clock, seconds> clock_seconds;
  typedef time_point<common_type_clock, milliseconds> clock_millis;
  typedef time_point<common_type_clock, microseconds> clock_micros;
  typedef time_point<common_type_clock, nanoseconds> clock_nanos;
  typedef time_point<common_type_clock,
                     duration<cxx14::int64_t, cxx14::deci> > clock_deci;
  typedef time_point<common_type_clock,
                     duration<cxx14::int64_t, cxx14::centi> > clock_centi;

  EXPECT_TRUE((cxx14::is_same<
                 cxx14::common_type<clock_seconds, clock_millis,
                                    clock_micros>::type,
                 clock_micros>::value));
  EXPECT_TRUE((cxx14::is_same<
                 cxx14::common_type<clock_seconds, clock_millis, clock_micros,
                                    clock_nanos>::type,
                 clock_nanos>::value));
  EXPECT_TRUE((cxx14::is_same<
                 cxx14::common_type<clock_seconds, clock_millis, clock_micros,
                                    clock_nanos, clock_millis>::type,
                 clock_nanos>::value));
  EXPECT_TRUE((cxx14::is_same<
                 cxx14::common_type<clock_seconds, clock_millis, clock_micros,
                                    clock_nanos, clock_seconds,
                                    clock_millis>::type,
                 clock_nanos>::value));
  EXPECT_TRUE((cxx14::is_same<
                 cxx14::common_type<clock_seconds, clock_millis, clock_micros,
                                    clock_nanos, clock_seconds, clock_millis,
                                    clock_deci>::type,
                 clock_nanos>::value));
  EXPECT_TRUE((cxx14::is_same<
                 cxx14::common_type<clock_seconds, clock_millis, clock_micros,
                                    clock_nanos, clock_seconds, clock_millis,
                                    clock_deci, clock_centi>::type,
                 clock_nanos>::value));
}
