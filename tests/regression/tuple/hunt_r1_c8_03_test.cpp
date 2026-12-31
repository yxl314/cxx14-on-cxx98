// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/move/move.hpp>
#include <cxx14/tuple/tuple.hpp>

namespace hunt_r1_c8_tuple_c803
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

TEST(TupleRegression, HuntR1C803SwapOnlyElementIsSwappable)
{
  using hunt_r1_c8_tuple_c803::custom_swap_calls;
  using hunt_r1_c8_tuple_c803::swap_only;

  swap_only x(1);
  swap_only y(2);
  cxx14::tag<swap_only> tx(x);
  cxx14::tag<swap_only> ty(y);
  cxx14::tuple<swap_only> a(tx);
  cxx14::tuple<swap_only> b(ty);

  custom_swap_calls() = 0;
  a.swap(b);

  EXPECT_EQ(1, custom_swap_calls());
  EXPECT_EQ(2, cxx14::get<0>(a).value);
  EXPECT_EQ(1, cxx14::get<0>(b).value);

  custom_swap_calls() = 0;
  cxx14::swap(a, b);
  EXPECT_EQ(1, custom_swap_calls());
  EXPECT_EQ(1, cxx14::get<0>(a).value);
  EXPECT_EQ(2, cxx14::get<0>(b).value);
}

TEST(TupleRegression, HuntR1C803SwapOnlyElementWithBuiltinElement)
{
  using hunt_r1_c8_tuple_c803::custom_swap_calls;
  using hunt_r1_c8_tuple_c803::swap_only;

  swap_only p(3);
  swap_only q(4);
  cxx14::tag<swap_only> tp(p);
  cxx14::tag<swap_only> tq(q);
  cxx14::tuple<swap_only, int> a(tp, 10);
  cxx14::tuple<swap_only, int> b(tq, 20);

  custom_swap_calls() = 0;
  a.swap(b);

  EXPECT_EQ(1, custom_swap_calls());
  EXPECT_EQ(4, cxx14::get<0>(a).value);
  EXPECT_EQ(3, cxx14::get<0>(b).value);
  EXPECT_EQ(20, cxx14::get<1>(a));
  EXPECT_EQ(10, cxx14::get<1>(b));
}
