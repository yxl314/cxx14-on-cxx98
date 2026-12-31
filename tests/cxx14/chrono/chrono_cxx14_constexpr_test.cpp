// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/chrono/chrono.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <gtest/gtest.h>

#include <chrono>
#include <cstdint>
#include <limits>
#include <type_traits>

namespace
{

namespace ch = cxx14::chrono;
namespace sch = ::std::chrono;

typedef ch::time_point<ch::system_clock, ch::seconds> tp_seconds;
typedef ch::time_point<ch::system_clock, ch::milliseconds> tp_millis;
typedef sch::time_point<sch::system_clock, sch::seconds> std_tp_seconds;

const ch::seconds kZero = ch::seconds::zero();
const ch::seconds kMin = ch::seconds::min();
const ch::seconds kMax = ch::seconds::max();
const ch::milliseconds kMixed = ch::seconds(2) + ch::milliseconds(500);
const tp_seconds kEpoch;
const tp_seconds kThree(ch::seconds(3));
const tp_seconds kFive = kThree + ch::seconds(2);
const bool kSteadyFlag = ch::steady_clock::is_steady;

}

TEST(ChronoConstexpr, DurationConstantEvaluationMatchesStd)
{
  EXPECT_EQ(0, kZero.count());
  EXPECT_EQ(ch::seconds::min().count(), kMin.count());
  EXPECT_EQ(sch::seconds::min().count(), kMin.count());
  EXPECT_EQ(ch::seconds::max().count(), kMax.count());
  EXPECT_EQ(sch::seconds::max().count(), kMax.count());
  EXPECT_EQ(2500, kMixed.count());
  EXPECT_EQ((sch::seconds(2) + sch::milliseconds(500)).count(), 2500);
  EXPECT_EQ(0, (ch::duration_values<cxx14::int64_t>::zero()));
  EXPECT_EQ(INT64_MIN, (ch::duration_values<cxx14::int64_t>::min()));
  EXPECT_EQ(INT64_MAX, (ch::duration_values<cxx14::int64_t>::max()));
  EXPECT_EQ((sch::duration_values<cxx14::int64_t>::min()),
            (ch::duration_values<cxx14::int64_t>::min()));
  EXPECT_EQ((sch::duration_values<double>::min()),
            (ch::duration_values<double>::min()));
  EXPECT_EQ(-2, ch::duration_cast<ch::seconds>(ch::milliseconds(-2500)).count());
  EXPECT_EQ(sch::duration_cast<sch::seconds>(sch::milliseconds(-2500)).count(),
            ch::duration_cast<ch::seconds>(ch::milliseconds(-2500)).count());
}

TEST(ChronoConstexpr, TimePointConstantEvaluationMatchesStd)
{
  EXPECT_EQ(0, kEpoch.time_since_epoch().count());
  EXPECT_EQ(3, kThree.time_since_epoch().count());
  EXPECT_EQ(5, kFive.time_since_epoch().count());
  EXPECT_EQ(5, (sch::time_point<sch::system_clock, sch::seconds>(
                    sch::seconds(3)) + sch::seconds(2))
                   .time_since_epoch()
                   .count());
  EXPECT_EQ(3000, ch::time_point_cast<ch::milliseconds>(kThree)
                      .time_since_epoch()
                      .count());
  EXPECT_EQ((ch::time_point<ch::system_clock, ch::seconds>::min()
                 .time_since_epoch()
                 .count()),
            INT64_MIN);
  EXPECT_EQ((ch::time_point<ch::system_clock, ch::seconds>::max()
                 .time_since_epoch()
                 .count()),
            INT64_MAX);
  EXPECT_TRUE((ch::time_point<ch::system_clock, ch::seconds>::min() <
               ch::time_point<ch::system_clock, ch::seconds>::max()));
}

TEST(ChronoConstexpr, RatioConstantEvaluationMatchesStd)
{
  EXPECT_EQ((::std::ratio<7, -21>::num), (cxx14::ratio<7, -21>::num));
  EXPECT_EQ((::std::ratio<7, -21>::den), (cxx14::ratio<7, -21>::den));
  EXPECT_EQ((::std::ratio_add<::std::ratio<1, 6>, ::std::ratio<1, 3> >::num),
            (cxx14::ratio_add<cxx14::ratio<1, 6>, cxx14::ratio<1, 3> >::num));
  EXPECT_EQ((::std::ratio_add<::std::ratio<1, 6>, ::std::ratio<1, 3> >::den),
            (cxx14::ratio_add<cxx14::ratio<1, 6>, cxx14::ratio<1, 3> >::den));
  EXPECT_EQ((::std::ratio_multiply<::std::ratio<2, 3>, ::std::ratio<3, 4> >::num),
            (cxx14::ratio_multiply<cxx14::ratio<2, 3>, cxx14::ratio<3, 4> >::num));
  EXPECT_EQ((::std::ratio_divide<::std::ratio<2, 3>, ::std::ratio<4, 5> >::den),
            (cxx14::ratio_divide<cxx14::ratio<2, 3>, cxx14::ratio<4, 5> >::den));
  EXPECT_EQ(INT64_MAX, (cxx14::ratio<INT64_MAX, 1>::num));
  EXPECT_EQ(INT64_MAX, (cxx14::ratio<1, INT64_MAX>::den));
}

TEST(ChronoConstexpr, ClockIsSteadyConstexprAndOdrUsable)
{
  EXPECT_TRUE(kSteadyFlag);
  EXPECT_TRUE((bool)(ch::steady_clock::is_steady));
  EXPECT_FALSE((bool)(ch::system_clock::is_steady));
  const bool *steady_addr = &ch::steady_clock::is_steady;
  const bool *system_addr = &ch::system_clock::is_steady;
  EXPECT_TRUE(*steady_addr);
  EXPECT_FALSE(*system_addr);
  EXPECT_EQ(&ch::steady_clock::is_steady, steady_addr);
  EXPECT_EQ(&ch::system_clock::is_steady, system_addr);
}

TEST(ChronoConstexpr, ReturnTypesMatchStd)
{
EXPECT_EQ(sch::duration_cast<sch::seconds>(sch::milliseconds(-1500)).count(),
            ch::duration_cast<ch::seconds>(ch::milliseconds(-1500)).count());
  EXPECT_EQ(-1, ch::duration_cast<ch::seconds>(ch::milliseconds(-1500)).count());
  EXPECT_TRUE(ch::seconds(1) == ch::milliseconds(1000));
  EXPECT_TRUE(sch::seconds(1) == sch::milliseconds(1000));
  tp_seconds default_tp;
  EXPECT_EQ(0, default_tp.time_since_epoch().count());
  EXPECT_TRUE(tp_seconds::min() < default_tp);
  EXPECT_TRUE(default_tp < tp_seconds::max());
}
