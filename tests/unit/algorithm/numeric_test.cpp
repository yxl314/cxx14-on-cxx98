// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// algorithm 单元测试：数值算法（docs/test-contract/algorithm.md 第 88–92 行）。
//
// 契约驱动：空区间返回初值、单元素、自定义二元操作、返回的新尾、首元素原样
// （adjacent_difference）、iota 的递增填充。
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

} // namespace

// CONTRACT: algorithm:88
TEST(AlgorithmNumeric, AccumulateFoldsLeftToRight)
{
  int values[] = { 1, 2, 3, 4 };
  cxx14::vector<int> sequence(values, values + 4);

  EXPECT_EQ(10, cxx14::accumulate(sequence.begin(), sequence.end(), 0));
  EXPECT_EQ(20, cxx14::accumulate(sequence.begin(), sequence.end(), 10));
  EXPECT_EQ(7, cxx14::accumulate(sequence.begin(), sequence.begin(), 7));

  int single_values[] = { 5 };
  EXPECT_EQ(12, cxx14::accumulate(single_values, single_values + 1, 7));

  // 自定义二元操作：lhs 为累积值。
  EXPECT_EQ(14, cxx14::accumulate(sequence.begin(), sequence.end(), 0,
                                  add_one()));   // 0+1+1, +2+1, +3+1, +4+1
  EXPECT_EQ(7, cxx14::accumulate(sequence.begin(), sequence.begin(), 7,
                                 add_one()));
}

// CONTRACT: algorithm:89
TEST(AlgorithmNumeric, InnerProductAndCustomOperations)
{
  int lhs_values[] = { 1, 2, 3 };
  cxx14::vector<int> lhs(lhs_values, lhs_values + 3);
  int rhs_values[] = { 4, 5, 6 };
  cxx14::vector<int> rhs(rhs_values, rhs_values + 3);

  EXPECT_EQ(32, cxx14::inner_product(lhs.begin(), lhs.end(), rhs.begin(), 0));
  EXPECT_EQ(42, cxx14::inner_product(lhs.begin(), lhs.end(), rhs.begin(), 10));
  EXPECT_EQ(7, cxx14::inner_product(lhs.begin(), lhs.begin(), rhs.begin(), 7));

  // 自定义 op1（累积）与 op2（逐元素合并）：((0-4)-10)-18 = -32。
  EXPECT_EQ(-32, cxx14::inner_product(lhs.begin(), lhs.end(), rhs.begin(), 0,
                                      subtract(), multiply()));
  EXPECT_EQ(7, cxx14::inner_product(lhs.begin(), lhs.begin(), rhs.begin(), 7,
                                    subtract(), multiply()));
}

// CONTRACT: algorithm:90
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

  // 空区间：返回 result，不写元素。
  int untouched[4] = { 0, 0, 0, 0 };
  EXPECT_EQ(untouched, cxx14::partial_sum(sequence.begin(), sequence.begin(),
                                          untouched));
  EXPECT_EQ(0, untouched[0]);

  // 单元素。
  int single_target[1] = { 0 };
  EXPECT_EQ(single_target + 1, cxx14::partial_sum(sequence.begin(),
                                                  sequence.begin() + 1,
                                                  single_target));
  EXPECT_EQ(1, single_target[0]);

  // 自定义 op：前缀积。
  int product_target[4] = { 0, 0, 0, 0 };
  EXPECT_EQ(product_target + 4,
            cxx14::partial_sum(sequence.begin(), sequence.end(),
                               product_target, multiply()));
  EXPECT_EQ(1, product_target[0]);
  EXPECT_EQ(24, product_target[3]);
}

// CONTRACT: algorithm:91
TEST(AlgorithmNumeric, AdjacentDifferenceKeepsFirstElement)
{
  int values[] = { 1, 4, 9, 16 };
  cxx14::vector<int> sequence(values, values + 4);

  int target[4] = { 0, 0, 0, 0 };
  int* tail = cxx14::adjacent_difference(sequence.begin(), sequence.end(),
                                         target);
  EXPECT_EQ(target + 4, tail);
  EXPECT_EQ(1, target[0]);              // 首元素原样
  EXPECT_EQ(3, target[1]);
  EXPECT_EQ(5, target[2]);
  EXPECT_EQ(7, target[3]);

  // 空区间：返回 result；单元素。
  int untouched[4] = { 0, 0, 0, 0 };
  EXPECT_EQ(untouched, cxx14::adjacent_difference(sequence.begin(),
                                                  sequence.begin(),
                                                  untouched));
  int single_target[1] = { 0 };
  EXPECT_EQ(single_target + 1,
            cxx14::adjacent_difference(sequence.begin(), sequence.begin() + 1,
                                       single_target));
  EXPECT_EQ(1, single_target[0]);

  // 自定义 op：相邻和。
  int sum_target[4] = { 0, 0, 0, 0 };
  EXPECT_EQ(sum_target + 4,
            cxx14::adjacent_difference(sequence.begin(), sequence.end(),
                                       sum_target, add_one()));
  EXPECT_EQ(1, sum_target[0]);          // 首元素仍原样
  EXPECT_EQ(4 + 1 + 1, sum_target[1]);  // op(4, 1) = 4+1+1
}

// CONTRACT: algorithm:92
TEST(AlgorithmNumeric, IotaIncrementsFromValue)
{
  int target[4] = { 0, 0, 0, 0 };
  cxx14::iota(target, target + 4, 7);
  EXPECT_EQ(7, target[0]);
  EXPECT_EQ(8, target[1]);
  EXPECT_EQ(9, target[2]);
  EXPECT_EQ(10, target[3]);

  // 返回 void：调用后可观察填充结果；空区间不写。
  int untouched[2] = { 5, 5 };
  cxx14::iota(untouched, untouched, 100);
  EXPECT_EQ(5, untouched[0]);

  cxx14::vector<int> sequence;
  for (int i = 0; i < 3; ++i) sequence.push_back(-1);
  cxx14::iota(sequence.begin(), sequence.end(), -2);
  EXPECT_EQ(-2, sequence[0]);
  EXPECT_EQ(0, sequence[2]);
}

// CONTRACT: algorithm:90
// CONTRACT: algorithm:91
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
