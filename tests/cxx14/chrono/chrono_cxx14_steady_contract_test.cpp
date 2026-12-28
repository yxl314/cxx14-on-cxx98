// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/chrono/chrono.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <gtest/gtest.h>

#include <chrono>
#include <type_traits>

namespace
{

namespace ch = cxx14::chrono;
namespace sch = ::std::chrono;

typedef ch::steady_clock clock_type;
typedef sch::steady_clock std_clock_type;

}

TEST(ChronoSteadyContract, DefaultSteadyClockAvailableAndMonotonic)
{
  EXPECT_TRUE(clock_type::is_steady);
  EXPECT_EQ((bool)(clock_type::is_steady), (bool)(std_clock_type::is_steady));

EXPECT_EQ(clock_type::period::num, std_clock_type::period::num);
  EXPECT_EQ(clock_type::period::den, std_clock_type::period::den);
bool nondecreasing = true;
  clock_type::time_point previous = clock_type::now();
  for (int i = 0; i < 100; ++i)
    {
      const clock_type::time_point current = clock_type::now();
      if (!(current >= previous))
        {
          nondecreasing = false;
          break;
        }
      previous = current;
    }
  EXPECT_TRUE(nondecreasing);

  const clock_type::time_point a = clock_type::now();
  const clock_type::time_point b = a + ch::milliseconds(5);
  EXPECT_TRUE(b == a + ch::milliseconds(5));
  EXPECT_TRUE(b >= a);
  EXPECT_EQ(5000000, ch::duration_cast<ch::nanoseconds>(b - a).count());
  EXPECT_EQ(0, ch::duration_cast<ch::seconds>(a - a).count());
  const ch::milliseconds ms = ch::duration_cast<ch::milliseconds>(b - a);
  EXPECT_EQ(5, ms.count());

  const std_clock_type::time_point sa = std_clock_type::now();
  const std_clock_type::time_point sb = sa + sch::milliseconds(5);
  EXPECT_TRUE(sb == sa + sch::milliseconds(5));
  EXPECT_TRUE(sb >= sa);
  EXPECT_EQ(5000000,
            sch::duration_cast<sch::nanoseconds>(sb - sa).count());
  EXPECT_EQ(0, sch::duration_cast<sch::seconds>(sa - sa).count());
  EXPECT_EQ(5, sch::duration_cast<sch::milliseconds>(sb - sa).count());

}

namespace
{

const bool *steady_flag_address()
{
  return &clock_type::is_steady;
}

}

TEST(ChronoSteadyContract, SteadyFlagIsOdrUsable)
{
  const bool *flag = steady_flag_address();
  EXPECT_TRUE(*flag);
  EXPECT_TRUE(flag == &clock_type::is_steady);
}
