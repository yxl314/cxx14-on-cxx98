// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/functional/functional.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/tuple/tuple.hpp>
#include <cxx14/utility/utility.hpp>

namespace hunt_r2_e_01
{

TEST(TupleRegression, HuntR2E01PairRefElementsBindAndWriteThrough)
{
  int x = 1;
  int y = 2;
  cxx14::pair<int &, int &> p(x, y);
  cxx14::tuple<int &, int &> t(cxx14::move(p));

  EXPECT_EQ(&x, &cxx14::get<0>(t));
  EXPECT_EQ(&y, &cxx14::get<1>(t));

  cxx14::get<0>(t) = 42;
  cxx14::get<1>(t) = 43;
  EXPECT_EQ(42, x);
  EXPECT_EQ(43, y);
  EXPECT_EQ(&x, &cxx14::get<0>(t));
  EXPECT_EQ(&y, &cxx14::get<1>(t));
}

TEST(TupleRegression, HuntR2E01MakePairRefToTupleRef)
{
  int x = 7;
  int y = 8;
  cxx14::pair<int &, int &> p =
      cxx14::make_pair(cxx14::ref(x), cxx14::ref(y));
  cxx14::tuple<int &, int &> t(cxx14::move(p));

  EXPECT_EQ(&x, &cxx14::get<0>(t));
  EXPECT_EQ(&y, &cxx14::get<1>(t));

  cxx14::get<0>(t) = 70;
  cxx14::get<1>(t) = 80;
  EXPECT_EQ(70, x);
  EXPECT_EQ(80, y);
}

TEST(TupleRegression, HuntR2E01MixedRefAndConstRefElements)
{
  int x = 3;
  int y = 4;

  cxx14::pair<int &, int> p_mixed(x, y);
  cxx14::tuple<int &, int> t_mixed(cxx14::move(p_mixed));
  EXPECT_EQ(&x, &cxx14::get<0>(t_mixed));
  EXPECT_EQ(4, cxx14::get<1>(t_mixed));
  cxx14::get<0>(t_mixed) = 30;
  EXPECT_EQ(30, x);
  EXPECT_EQ(4, y);

  int z = 5;
  cxx14::pair<const int &, int &> p_const(z, x);
  cxx14::tuple<const int &, int &> t_const(cxx14::move(p_const));
  EXPECT_EQ(&z, &cxx14::get<0>(t_const));
  EXPECT_EQ(&x, &cxx14::get<1>(t_const));
  EXPECT_EQ(5, cxx14::get<0>(t_const));
  cxx14::get<1>(t_const) = 31;
  EXPECT_EQ(31, x);
}

TEST(TupleRegression, HuntR2E01PairCopyCtorRefElementsStillWork)
{
  int x = 11;
  int y = 12;
  cxx14::pair<int &, int &> p(x, y);
  cxx14::tuple<int &, int &> t(p);
  EXPECT_EQ(&x, &cxx14::get<0>(t));
  EXPECT_EQ(&y, &cxx14::get<1>(t));
  cxx14::get<1>(t) = 120;
  EXPECT_EQ(120, y);
}

TEST(TupleRegression, HuntR2E01ValuePairTagCtorStillWorks)
{
  cxx14::pair<int, int> p(1, 2);
  cxx14::tuple<int, int> t(cxx14::move(p));
  EXPECT_EQ(1, cxx14::get<0>(t));
  EXPECT_EQ(2, cxx14::get<1>(t));
  cxx14::get<0>(t) = 10;
  EXPECT_EQ(1, p.first);
  EXPECT_EQ(10, cxx14::get<0>(t));
}

}
