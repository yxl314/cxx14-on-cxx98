// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/move/move.hpp>
#include <cxx14/utility/utility.hpp>

namespace hunt_r1_c8_utility_c803
{

class swap_only
{
public:
  int value;

  explicit swap_only(int v = 0) : value(v) {}

  swap_only(const cxx14::tag<swap_only> &marker) : value(marker.get().value)
  {
    marker.get().value = -1;
  }

  swap_only(const swap_only &);
  swap_only &operator=(const swap_only &);

};

int &custom_swap_calls()
{
  static int calls = 0;
  return calls;
}

void swap(swap_only &lhs, swap_only &rhs)
{
  ++custom_swap_calls();
  const int tmp = lhs.value;
  lhs.value = rhs.value;
  rhs.value = tmp;
}

}

TEST(UtilityRegression, HuntR1C803PairSwapOnlyElementIsSwappable)
{
  using hunt_r1_c8_utility_c803::custom_swap_calls;
  using hunt_r1_c8_utility_c803::swap_only;

  swap_only x(1);
  swap_only y(2);
  cxx14::tag<swap_only> tx(x);
  cxx14::tag<swap_only> ty(y);
  cxx14::pair<swap_only, int> a(tx, 10);
  cxx14::pair<swap_only, int> b(ty, 20);

  custom_swap_calls() = 0;
  a.swap(b);

  EXPECT_EQ(1, custom_swap_calls());
  EXPECT_EQ(2, a.first.value);
  EXPECT_EQ(1, b.first.value);
  EXPECT_EQ(20, a.second);
  EXPECT_EQ(10, b.second);

  custom_swap_calls() = 0;
  cxx14::swap(a, b);
  EXPECT_EQ(1, custom_swap_calls());
  EXPECT_EQ(1, a.first.value);
  EXPECT_EQ(2, b.first.value);
}

TEST(UtilityRegression, HuntR1C803PairSwapOnlyInBothElements)
{
  using hunt_r1_c8_utility_c803::custom_swap_calls;
  using hunt_r1_c8_utility_c803::swap_only;

  swap_only p(3);
  swap_only q(4);
  swap_only r(5);
  swap_only s(6);
  cxx14::tag<swap_only> tp(p);
  cxx14::tag<swap_only> tq(q);
  cxx14::tag<swap_only> tr(r);
  cxx14::tag<swap_only> ts(s);
  cxx14::pair<swap_only, swap_only> a(tp, tq);
  cxx14::pair<swap_only, swap_only> b(tr, ts);

  custom_swap_calls() = 0;
  a.swap(b);

  EXPECT_EQ(2, custom_swap_calls());
  EXPECT_EQ(5, a.first.value);
  EXPECT_EQ(6, a.second.value);
  EXPECT_EQ(3, b.first.value);
  EXPECT_EQ(4, b.second.value);
}
