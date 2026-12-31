// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <string>

#include <cxx14/container/container.hpp>
#include <cxx14/tuple/tuple.hpp>
#include <cxx14/utility/utility.hpp>

namespace hunt_ex_n1
{
int adl_calls = 0;

struct AdlOnly
{
  int value;

  explicit AdlOnly(int v = 0) : value(v) {}

  AdlOnly(const cxx14::tag<AdlOnly> &marker) : value(marker.get().value)
  {
    marker.get().value = -1;
  }

  AdlOnly(const AdlOnly &);
  AdlOnly &operator=(const AdlOnly &);
};

void swap(AdlOnly &lhs, AdlOnly &rhs)
{
  ++adl_calls;
  const int tmp = lhs.value;
  lhs.value = rhs.value;
  rhs.value = tmp;
}
}

TEST(UtilityRegression, HuntExN1PairSwapWithCxx14IteratorElement)
{
  typedef cxx14::vector<int>::iterator iterator;

  cxx14::vector<int> left;
  cxx14::vector<int> right;
  left.push_back(1);
  right.push_back(2);

  iterator left_begin = left.begin();
  iterator right_begin = right.begin();

  cxx14::pair<iterator, long> a(left_begin, 10);
  cxx14::pair<iterator, long> b(right_begin, 20);

  a.swap(b);
  EXPECT_TRUE(a.first == right_begin);
  EXPECT_TRUE(b.first == left_begin);
  EXPECT_EQ(20, a.second);
  EXPECT_EQ(10, b.second);

  cxx14::swap(a, b);
  EXPECT_TRUE(a.first == left_begin);
  EXPECT_TRUE(b.first == right_begin);
  EXPECT_EQ(10, a.second);
  EXPECT_EQ(20, b.second);
}

TEST(UtilityRegression, HuntExN1TupleSwapWithCxx14IteratorElement)
{
  typedef cxx14::vector<int>::iterator iterator;

  cxx14::vector<int> values;
  values.push_back(0);
  iterator begin = values.begin();
  iterator end = values.end();

  cxx14::tuple<iterator> a(begin);
  cxx14::tuple<iterator> b(end);

  a.swap(b);
  EXPECT_TRUE(cxx14::get<0>(a) == end);
  EXPECT_TRUE(cxx14::get<0>(b) == begin);

  cxx14::swap(a, b);
  EXPECT_TRUE(cxx14::get<0>(a) == begin);
  EXPECT_TRUE(cxx14::get<0>(b) == end);
}

TEST(UtilityRegression, HuntExN1HostStdAndNestedElementsUnaffected)
{
  cxx14::pair<std::string, int> a(std::string("left"), 1);
  cxx14::pair<std::string, int> b(std::string("right"), 2);
  a.swap(b);
  EXPECT_EQ("right", a.first);
  EXPECT_EQ("left", b.first);
  EXPECT_EQ(2, a.second);
  EXPECT_EQ(1, b.second);

  cxx14::pair<cxx14::pair<int, int>, long> nested_a(
      cxx14::pair<int, int>(1, 2), 3);
  cxx14::pair<cxx14::pair<int, int>, long> nested_b(
      cxx14::pair<int, int>(4, 5), 6);
  nested_a.swap(nested_b);
  EXPECT_EQ(4, nested_a.first.first);
  EXPECT_EQ(2, nested_b.first.second);
  EXPECT_EQ(3, nested_b.second);
}

TEST(UtilityRegression, HuntExN1CustomAdlSwapStillInvoked)
{
  hunt_ex_n1::AdlOnly x(1);
  hunt_ex_n1::AdlOnly y(2);
  cxx14::tag<hunt_ex_n1::AdlOnly> tx(x);
  cxx14::tag<hunt_ex_n1::AdlOnly> ty(y);

  cxx14::pair<hunt_ex_n1::AdlOnly, int> a(tx, 10);
  cxx14::pair<hunt_ex_n1::AdlOnly, int> b(ty, 20);

  hunt_ex_n1::adl_calls = 0;
  a.swap(b);
  EXPECT_EQ(1, hunt_ex_n1::adl_calls);
  EXPECT_EQ(2, a.first.value);
  EXPECT_EQ(1, b.first.value);

  hunt_ex_n1::adl_calls = 0;
  cxx14::swap(a, b);
  EXPECT_EQ(1, hunt_ex_n1::adl_calls);
  EXPECT_EQ(1, a.first.value);
  EXPECT_EQ(2, b.first.value);
}
