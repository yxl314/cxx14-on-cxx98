// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// chrono/duration_cast 单元测试：契约 docs/test-contract/chrono.md 的 A/B 行 #19。
//
// 只包含公开聚合头 <cxx14/chrono/chrono.hpp> 与 <cxx14/type_traits/type_traits.hpp>。
// 换算在公共 rep 上做 count()*CF::num/CF::den，整数除法向零截断；
// 覆盖 __duration_cast_impl 的四路分派（num==1/den==1 的四种组合）。

#include <gtest/gtest.h>

#include <cxx14/chrono/chrono.hpp>
#include <cxx14/type_traits/type_traits.hpp>

namespace
{

using cxx14::chrono::duration;
using cxx14::chrono::hours;
using cxx14::chrono::microseconds;
using cxx14::chrono::milliseconds;
using cxx14::chrono::minutes;
using cxx14::chrono::nanoseconds;
using cxx14::chrono::seconds;

// 源 duration → 目标 duration 的换算，断言目标 count 与精确期望值。
template <typename To, typename From>
void expect_cast(From from, cxx14::intmax_t expected)
{
  const To result = cxx14::chrono::duration_cast<To>(from);
  EXPECT_EQ(expected, cxx14::intmax_t(result.count()));
}

} // namespace

// CONTRACT: chrono:19 —— 6×6 单位换算表（整数 rep，向零截断）
TEST(ChronoDurationCast, ConversionMatrix)
{
  // 源：5 纳秒
  expect_cast<nanoseconds>(nanoseconds(5), 5);
  expect_cast<microseconds>(nanoseconds(5), 0);
  expect_cast<milliseconds>(nanoseconds(5), 0);
  expect_cast<seconds>(nanoseconds(5), 0);
  expect_cast<minutes>(nanoseconds(5), 0);
  expect_cast<hours>(nanoseconds(5), 0);

  // 源：5 微秒
  expect_cast<nanoseconds>(microseconds(5),
                           cxx14::intmax_t(5) * 1000);
  expect_cast<microseconds>(microseconds(5), 5);
  expect_cast<milliseconds>(microseconds(5), 0);
  expect_cast<seconds>(microseconds(5), 0);
  expect_cast<minutes>(microseconds(5), 0);
  expect_cast<hours>(microseconds(5), 0);

  // 源：5 毫秒
  expect_cast<nanoseconds>(milliseconds(5),
                           cxx14::intmax_t(5) * 1000000);
  expect_cast<microseconds>(milliseconds(5),
                            cxx14::intmax_t(5) * 1000);
  expect_cast<milliseconds>(milliseconds(5), 5);
  expect_cast<seconds>(milliseconds(5), 0);
  expect_cast<minutes>(milliseconds(5), 0);
  expect_cast<hours>(milliseconds(5), 0);

  // 源：5 秒
  expect_cast<nanoseconds>(seconds(5),
                           cxx14::intmax_t(5) * 1000000000);
  expect_cast<microseconds>(seconds(5),
                            cxx14::intmax_t(5) * 1000000);
  expect_cast<milliseconds>(seconds(5),
                            cxx14::intmax_t(5) * 1000);
  expect_cast<seconds>(seconds(5), 5);
  expect_cast<minutes>(seconds(5), 0);
  expect_cast<hours>(seconds(5), 0);

  // 源：5 分钟
  expect_cast<nanoseconds>(minutes(5),
                           cxx14::intmax_t(5) * 60 * 1000000000);
  expect_cast<microseconds>(minutes(5),
                            cxx14::intmax_t(5) * 60 * 1000000);
  expect_cast<milliseconds>(minutes(5),
                            cxx14::intmax_t(5) * 60 * 1000);
  expect_cast<seconds>(minutes(5), 300);
  expect_cast<minutes>(minutes(5), 5);
  expect_cast<hours>(minutes(5), 0);

  // 源：5 小时
  expect_cast<nanoseconds>(hours(5),
                           cxx14::intmax_t(5) * 3600 * 1000000000);
  expect_cast<microseconds>(hours(5),
                            cxx14::intmax_t(5) * 3600 * 1000000);
  expect_cast<milliseconds>(hours(5),
                            cxx14::intmax_t(5) * 3600 * 1000);
  expect_cast<seconds>(hours(5), 18000);
  expect_cast<minutes>(hours(5), 300);
  expect_cast<hours>(hours(5), 5);
}

// CONTRACT: chrono:19 —— 整数除法向零截断（负值方向与不足一单位的正差值）
TEST(ChronoDurationCast, TruncationTowardZero)
{
  expect_cast<seconds>(milliseconds(-1500), -1);
  expect_cast<seconds>(milliseconds(1500), 1);
  expect_cast<microseconds>(nanoseconds(1999), 1);
  expect_cast<microseconds>(nanoseconds(-1999), -1);
  expect_cast<milliseconds>(microseconds(999), 0);
  expect_cast<milliseconds>(microseconds(-1500), -1);
  expect_cast<seconds>(milliseconds(1999), 1);
  expect_cast<minutes>(seconds(59), 0);
  expect_cast<minutes>(seconds(60), 1);
  expect_cast<hours>(minutes(59), 0);
  expect_cast<hours>(minutes(60), 1);
  expect_cast<nanoseconds>(seconds(1), cxx14::intmax_t(1000000000));
  expect_cast<seconds>(nanoseconds(-1000000000), -1);
}

// CONTRACT: chrono:19 —— 浮点 rep：源/目标为浮点时保留小数，转回整型时向零截断
TEST(ChronoDurationCast, FloatingRep)
{
  expect_cast<milliseconds>(duration<double>(1.5), 1500);
  expect_cast<seconds>(duration<double>(-1.5), -1);
  expect_cast<seconds>(duration<double>(0.5), 0);

  const duration<double> from_milli =
    cxx14::chrono::duration_cast<duration<double> >(milliseconds(1500));
  EXPECT_EQ(1.5, from_milli.count());

  // 0.5 秒 → 1/3 秒单位：0.5 * 3 = 1.5 → 整型目标截断为 1。
  typedef duration<int, cxx14::ratio<1, 3> > thirds_duration;
  const thirds_duration thirds =
    cxx14::chrono::duration_cast<thirds_duration>(duration<double>(0.5));
  EXPECT_EQ(1, thirds.count());
}

// CONTRACT: chrono:19 —— 结果类型精确（ToDur），四路分派均被实例化
TEST(ChronoDurationCast, ResultTypeAndDispatchBranches)
{
  // num==1 && den==1：同周期直接改名。
  const seconds same_period = cxx14::chrono::duration_cast<seconds>(seconds(7));
  EXPECT_EQ(cxx14::int64_t(7), same_period.count());
  const milliseconds same_milli =
    cxx14::chrono::duration_cast<milliseconds>(milliseconds(7));
  EXPECT_EQ(cxx14::int64_t(7), same_milli.count());

  // num==1 && den!=1：只除。
  const seconds from_milli = cxx14::chrono::duration_cast<seconds>(
    milliseconds(2500));
  EXPECT_EQ(cxx14::int64_t(2), from_milli.count());

  // num!=1 && den==1：只乘。
  const milliseconds from_seconds = cxx14::chrono::duration_cast<milliseconds>(
    seconds(2));
  EXPECT_EQ(cxx14::int64_t(2000), from_seconds.count());

  // num!=1 && den!=1：乘除都做（6/4 = 3/2）。
  typedef duration<int, cxx14::ratio<4> > four_duration;
  typedef duration<int, cxx14::ratio<6> > six_duration;
  const four_duration from_ratio_six =
    cxx14::chrono::duration_cast<four_duration>(six_duration(2));
  EXPECT_EQ(3, from_ratio_six.count());
  const six_duration from_ratio_four =
    cxx14::chrono::duration_cast<six_duration>(four_duration(3));
  EXPECT_EQ(2, from_ratio_four.count());

  // 目标 rep 与源 rep 不同：公共 rep 上换算后转回目标 rep。
  const duration<int> int_seconds = cxx14::chrono::duration_cast<duration<int> >(
    milliseconds(1500));
  EXPECT_EQ(1, int_seconds.count());
}
