// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include "unit/algorithm/support_algorithm_fixtures.hpp"

namespace
{

struct add_one
{
  int operator()(int lhs, int rhs) const { return lhs + rhs + 1; }
};

struct multiply
{
  int operator()(int lhs, int rhs) const { return lhs * rhs; }
};

struct subtract
{
  int operator()(int lhs, int rhs) const { return lhs - rhs; }
};

}

TEST(AlgorithmNumeric, AccumulateFoldsLeftToRight)
{
  int values[] = { 1, 2, 3, 4 };
  cxx14::vector<int> sequence(values, values + 4);

  EXPECT_EQ(10, cxx14::accumulate(sequence.begin(), sequence.end(), 0));
  EXPECT_EQ(20, cxx14::accumulate(sequence.begin(), sequence.end(), 10));
  EXPECT_EQ(7, cxx14::accumulate(sequence.begin(), sequence.begin(), 7));

  int single_values[] = { 5 };
  EXPECT_EQ(12, cxx14::accumulate(single_values, single_values + 1, 7));

  EXPECT_EQ(14, cxx14::accumulate(sequence.begin(), sequence.end(), 0,
                                  add_one()));
  EXPECT_EQ(7, cxx14::accumulate(sequence.begin(), sequence.begin(), 7,
                                 add_one()));
}

TEST(AlgorithmNumeric, InnerProductAndCustomOperations)
{
  int lhs_values[] = { 1, 2, 3 };
  cxx14::vector<int> lhs(lhs_values, lhs_values + 3);
  int rhs_values[] = { 4, 5, 6 };
  cxx14::vector<int> rhs(rhs_values, rhs_values + 3);

  EXPECT_EQ(32, cxx14::inner_product(lhs.begin(), lhs.end(), rhs.begin(), 0));
  EXPECT_EQ(42, cxx14::inner_product(lhs.begin(), lhs.end(), rhs.begin(), 10));
  EXPECT_EQ(7, cxx14::inner_product(lhs.begin(), lhs.begin(), rhs.begin(), 7));

  EXPECT_EQ(-32, cxx14::inner_product(lhs.begin(), lhs.end(), rhs.begin(), 0,
                                      subtract(), multiply()));
  EXPECT_EQ(7, cxx14::inner_product(lhs.begin(), lhs.begin(), rhs.begin(), 7,
                                    subtract(), multiply()));
}

TEST(AlgorithmNumeric, PartialSumPrefixesAndCustomOperation)
{
  int values[] = { 1, 2, 3, 4 };
  cxx14::vector<int> sequence(values, values + 4);

  int target[4] = { 0, 0, 0, 0 };
  int* tail = cxx14::partial_sum(sequence.begin(), sequence.end(), target);
  EXPECT_EQ(target + 4, tail);
  EXPECT_EQ(1, target[0]);
  EXPECT_EQ(3, target[1]);
  EXPECT_EQ(6, target[2]);
  EXPECT_EQ(10, target[3]);

  int untouched[4] = { 0, 0, 0, 0 };
  EXPECT_EQ(untouched, cxx14::partial_sum(sequence.begin(), sequence.begin(),
                                          untouched));
  EXPECT_EQ(0, untouched[0]);

  int single_target[1] = { 0 };
  EXPECT_EQ(single_target + 1, cxx14::partial_sum(sequence.begin(),
                                                  sequence.begin() + 1,
                                                  single_target));
  EXPECT_EQ(1, single_target[0]);

  int product_target[4] = { 0, 0, 0, 0 };
  EXPECT_EQ(product_target + 4,
            cxx14::partial_sum(sequence.begin(), sequence.end(),
                               product_target, multiply()));
  EXPECT_EQ(1, product_target[0]);
  EXPECT_EQ(24, product_target[3]);
}

TEST(AlgorithmNumeric, AdjacentDifferenceKeepsFirstElement)
{
  int values[] = { 1, 4, 9, 16 };
  cxx14::vector<int> sequence(values, values + 4);

  int target[4] = { 0, 0, 0, 0 };
  int* tail = cxx14::adjacent_difference(sequence.begin(), sequence.end(),
                                         target);
  EXPECT_EQ(target + 4, tail);
  EXPECT_EQ(1, target[0]);
  EXPECT_EQ(3, target[1]);
  EXPECT_EQ(5, target[2]);
  EXPECT_EQ(7, target[3]);

  int untouched[4] = { 0, 0, 0, 0 };
  EXPECT_EQ(untouched, cxx14::adjacent_difference(sequence.begin(),
                                                  sequence.begin(),
                                                  untouched));
  int single_target[1] = { 0 };
  EXPECT_EQ(single_target + 1,
            cxx14::adjacent_difference(sequence.begin(), sequence.begin() + 1,
                                       single_target));
  EXPECT_EQ(1, single_target[0]);

  int sum_target[4] = { 0, 0, 0, 0 };
  EXPECT_EQ(sum_target + 4,
            cxx14::adjacent_difference(sequence.begin(), sequence.end(),
                                       sum_target, add_one()));
  EXPECT_EQ(1, sum_target[0]);
  EXPECT_EQ(4 + 1 + 1, sum_target[1]);
}

TEST(AlgorithmNumeric, IotaIncrementsFromValue)
{
  int target[4] = { 0, 0, 0, 0 };
  cxx14::iota(target, target + 4, 7);
  EXPECT_EQ(7, target[0]);
  EXPECT_EQ(8, target[1]);
  EXPECT_EQ(9, target[2]);
  EXPECT_EQ(10, target[3]);

  int untouched[2] = { 5, 5 };
  cxx14::iota(untouched, untouched, 100);
  EXPECT_EQ(5, untouched[0]);

  cxx14::vector<int> sequence;
  for (int i = 0; i < 3; ++i) sequence.push_back(-1);
  cxx14::iota(sequence.begin(), sequence.end(), -2);
  EXPECT_EQ(-2, sequence[0]);
  EXPECT_EQ(0, sequence[2]);
}

TEST(AlgorithmNumeric, EmptyCustomOperationVersions)
{
  int values[] = { 1, 2, 3 };
  int target[3] = { 0, 0, 0 };
  EXPECT_EQ(target, cxx14::partial_sum(values, values, target, multiply()));
  EXPECT_EQ(0, target[0]);
  EXPECT_EQ(target, cxx14::adjacent_difference(values, values, target,
                                               add_one()));
  EXPECT_EQ(0, target[0]);
}
