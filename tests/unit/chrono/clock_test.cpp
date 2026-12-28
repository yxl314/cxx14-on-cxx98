// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/chrono/chrono.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include "unit/chrono/support_chrono_shared.hpp"

namespace
{

using cxx14::chrono::duration_cast;
using cxx14::chrono::high_resolution_clock;
using cxx14::chrono::milliseconds;
using cxx14::chrono::nanoseconds;
using cxx14::chrono::seconds;
using cxx14::chrono::system_clock;
using cxx14::chrono::time_point;

}

TEST(ChronoClock, SystemClockTypeAndTimeConversion)
{
  EXPECT_TRUE((cxx14::is_same<system_clock::duration, nanoseconds>::value));
  EXPECT_TRUE((cxx14::is_same<system_clock::rep, cxx14::int64_t>::value));
  EXPECT_TRUE((cxx14::is_same<system_clock::period, cxx14::nano>::value));
  EXPECT_TRUE((cxx14::is_same<system_clock::time_point,
                              time_point<system_clock, nanoseconds> >::value));
  EXPECT_FALSE(system_clock::is_steady);

  const system_clock::time_point sample = system_clock::now();
  EXPECT_TRUE(sample >= system_clock::time_point());

  const system_clock::time_point epoch;
  EXPECT_EQ(0, system_clock::to_time_t(epoch));
  EXPECT_TRUE(system_clock::from_time_t(0) == epoch);
  EXPECT_EQ(1,
            system_clock::to_time_t(
              system_clock::time_point(milliseconds(1999))));
  EXPECT_EQ(-1,
            system_clock::to_time_t(
              system_clock::time_point(milliseconds(-1500))));

  const cxx14::int64_t whole_second = 1234567890;
  EXPECT_EQ(whole_second,
            system_clock::to_time_t(system_clock::from_time_t(whole_second)));

  const system_clock::time_point back =
    system_clock::from_time_t(system_clock::to_time_t(sample));
  const nanoseconds drift = sample - back;
  EXPECT_TRUE(drift.count() >= -1000000000);
  EXPECT_TRUE(drift.count() <= 1000000000);
}

TEST(ChronoClock, HighResolutionClock)
{
  EXPECT_TRUE((cxx14::is_same<high_resolution_clock, system_clock>::value));
  EXPECT_TRUE((cxx14::is_same<high_resolution_clock::duration,
                              system_clock::duration>::value));
  EXPECT_FALSE(high_resolution_clock::is_steady);

  const high_resolution_clock::time_point sample = high_resolution_clock::now();
  EXPECT_TRUE(sample >= high_resolution_clock::time_point());
}

TEST(ChronoClock, SteadyFlagIsOdrUsable)
{
  const bool *flag = &system_clock::is_steady;
  EXPECT_FALSE(*flag);

  const bool &flag_reference = system_clock::is_steady;
  EXPECT_FALSE(flag_reference);

  EXPECT_EQ(1u, static_cast<unsigned>(sizeof(system_clock)));
  EXPECT_TRUE((cxx14::is_empty<system_clock>::value));

  EXPECT_TRUE((flag == cxx14_test_chrono::system_clock_steady_address()));
  EXPECT_EQ(system_clock::is_steady,
            cxx14_test_chrono::system_clock_steady_value());
}

TEST(ChronoClock, PrecisionAndEpochBoundaries)
{
  EXPECT_EQ(static_cast<unsigned>(8),
            static_cast<unsigned>(sizeof(system_clock::rep)));
  EXPECT_EQ(cxx14::intmax_t(1), system_clock::period::num);
  EXPECT_EQ(cxx14::intmax_t(1000000000), system_clock::period::den);
  EXPECT_TRUE((cxx14::is_same<high_resolution_clock::duration,
                              nanoseconds>::value));

  const system_clock::time_point sample = system_clock::now();
  const cxx14::int64_t via_api = system_clock::to_time_t(sample);
  const cxx14::int64_t via_cast = static_cast<cxx14::int64_t>(
    duration_cast<seconds>(sample.time_since_epoch()).count());
  EXPECT_EQ(via_cast, via_api);

  EXPECT_TRUE(sample >= system_clock::time_point());
  const system_clock::time_point round_trip =
    system_clock::from_time_t(system_clock::to_time_t(sample));
  EXPECT_TRUE(round_trip <= sample + seconds(1));
}

TEST(ChronoClock, SteadyClockMonotonicAndOdr)
{
  EXPECT_TRUE((cxx14::is_same<cxx14::chrono::steady_clock::duration,
                              nanoseconds>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::chrono::steady_clock::rep,
                              cxx14::int64_t>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::chrono::steady_clock::period,
                              cxx14::nano>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::chrono::steady_clock::time_point,
                              time_point<cxx14::chrono::steady_clock,
                                         nanoseconds> >::value));
  EXPECT_TRUE(cxx14::chrono::steady_clock::is_steady);

  bool nondecreasing = true;
  cxx14::chrono::steady_clock::time_point previous =
    cxx14::chrono::steady_clock::now();
  for (int i = 0; i < 100; ++i)
    {
      const cxx14::chrono::steady_clock::time_point current =
        cxx14::chrono::steady_clock::now();
      if (!(current >= previous))
        {
          nondecreasing = false;
          break;
        }
      previous = current;
    }
  EXPECT_TRUE(nondecreasing);

  const bool *flag = &cxx14::chrono::steady_clock::is_steady;
  EXPECT_TRUE(*flag);
  EXPECT_TRUE((flag == cxx14_test_chrono::steady_clock_steady_address()));
  EXPECT_TRUE(cxx14_test_chrono::steady_clock_steady_value());
  EXPECT_EQ(1u, static_cast<unsigned>(sizeof(cxx14::chrono::steady_clock)));
  EXPECT_TRUE((cxx14::is_empty<cxx14::chrono::steady_clock>::value));

  const cxx14::chrono::steady_clock::time_point a =
    cxx14::chrono::steady_clock::now();
  const nanoseconds zero = a - a;
  EXPECT_EQ(cxx14::int64_t(0), zero.count());
}
