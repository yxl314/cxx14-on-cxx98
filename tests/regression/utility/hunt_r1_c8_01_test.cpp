// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/utility/utility.hpp>

namespace hunt_r1_c8_utility
{

struct adl_value
{
  int value;

  adl_value() : value(0) {}
  explicit adl_value(int v) : value(v) {}
};

int &adl_swap_calls()
{
  static int calls = 0;
  return calls;
}

void swap(adl_value &lhs, adl_value &rhs)
{
  ++adl_swap_calls();
  const int tmp = lhs.value;
  lhs.value = rhs.value;
  rhs.value = tmp;
}

}

TEST(UtilityRegression, HuntR1C801PairMemberSwapCallsAdlCustomSwap)
{
  using hunt_r1_c8_utility::adl_value;
  using hunt_r1_c8_utility::adl_swap_calls;

  cxx14::pair<adl_value, int> a(adl_value(1), 10);
  cxx14::pair<adl_value, int> b(adl_value(2), 20);

  adl_swap_calls() = 0;
  a.swap(b);

  EXPECT_EQ(1, adl_swap_calls());
  EXPECT_EQ(2, a.first.value);
  EXPECT_EQ(1, b.first.value);
  EXPECT_EQ(20, a.second);
  EXPECT_EQ(10, b.second);
}

TEST(UtilityRegression, HuntR1C801PairFreeSwapCallsAdlCustomSwap)
{
  using hunt_r1_c8_utility::adl_value;
  using hunt_r1_c8_utility::adl_swap_calls;

  cxx14::pair<adl_value, int> a(adl_value(3), 30);
  cxx14::pair<adl_value, int> b(adl_value(4), 40);

  adl_swap_calls() = 0;
  cxx14::swap(a, b);
  EXPECT_EQ(1, adl_swap_calls());
  EXPECT_EQ(4, a.first.value);
  EXPECT_EQ(3, b.first.value);
  EXPECT_EQ(40, a.second);
  EXPECT_EQ(30, b.second);

  adl_swap_calls() = 0;
  swap(a, b);
  EXPECT_EQ(1, adl_swap_calls());
  EXPECT_EQ(3, a.first.value);
  EXPECT_EQ(4, b.first.value);
}

TEST(UtilityRegression, HuntR1C801PairBothElementsUseAdlCustomSwap)
{
  using hunt_r1_c8_utility::adl_value;
  using hunt_r1_c8_utility::adl_swap_calls;

  cxx14::pair<adl_value, adl_value> a(adl_value(5), adl_value(6));
  cxx14::pair<adl_value, adl_value> b(adl_value(7), adl_value(8));

  adl_swap_calls() = 0;
  a.swap(b);

  EXPECT_EQ(2, adl_swap_calls());
  EXPECT_EQ(7, a.first.value);
  EXPECT_EQ(5, b.first.value);
  EXPECT_EQ(8, a.second.value);
  EXPECT_EQ(6, b.second.value);
}
