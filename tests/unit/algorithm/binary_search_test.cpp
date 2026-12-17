// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// algorithm 单元测试：二分查找族（docs/test-contract/algorithm.md 第 62–65 行）。
//
// 契约驱动：断言返回位置/布尔结果、重复值边界、比较器版本、O(log n) 比较次数，
// 以及 forward（list）迭代器形态可运行。
#include <gtest/gtest.h>

#include "unit/algorithm/support_algorithm_fixtures.hpp"

namespace
{

using algorithm_test_support::counting_less;
using algorithm_test_support::counting_greater;
using algorithm_test_support::make_list;
using algorithm_test_support::operation_counters;

int offset(cxx14::vector<int>::const_iterator begin,
           cxx14::vector<int>::const_iterator it)
{
  return static_cast<int>(it - begin);
}

} // namespace

// CONTRACT: algorithm:62
TEST(AlgorithmBinarySearch, LowerBoundPositions)
{
  int values[] = { 1, 2, 2, 2, 4, 6 };
  cxx14::vector<int> sequence(values, values + 6);

  EXPECT_EQ(0, offset(sequence.begin(),
      cxx14::lower_bound(sequence.begin(), sequence.end(), 1)));
  EXPECT_EQ(1, offset(sequence.begin(),
      cxx14::lower_bound(sequence.begin(), sequence.end(), 2)));  // 重复值首
  EXPECT_EQ(4, offset(sequence.begin(),
      cxx14::lower_bound(sequence.begin(), sequence.end(), 3)));
  EXPECT_EQ(4, offset(sequence.begin(),
      cxx14::lower_bound(sequence.begin(), sequence.end(), 4)));
  EXPECT_EQ(6, offset(sequence.begin(),
      cxx14::lower_bound(sequence.begin(), sequence.end(), 9)));  // 全小于 → last
  EXPECT_EQ(0, offset(sequence.begin(),
      cxx14::lower_bound(sequence.begin(), sequence.end(), 0)));
  EXPECT_TRUE(cxx14::lower_bound(sequence.begin(), sequence.begin(), 1)
              == sequence.begin());                              // 空区间

  // 谓词版：降序区间上用 greater 求「首个不大于」。
  int descending_values[] = { 6, 4, 2, 2, 1 };
  cxx14::vector<int> descending(descending_values, descending_values + 5);
  EXPECT_EQ(0, offset(descending.begin(),
      cxx14::lower_bound(descending.begin(), descending.end(), 6,
                         counting_greater())));
  EXPECT_EQ(5, offset(descending.begin(),
      cxx14::lower_bound(descending.begin(), descending.end(), 0,
                         counting_greater())));

  // forward 迭代器形态（list）可运行。
  cxx14::list<int> listed = make_list(values, values + 6);
  cxx14::list<int>::iterator list_result = cxx14::lower_bound(listed.begin(),
                                                              listed.end(), 2);
  EXPECT_EQ(2, *list_result);
  EXPECT_EQ(1, static_cast<int>(cxx14::distance(listed.begin(), list_result)));

  // O(log n) 比较次数（n=1023，上界 2*log2(n)+2）。
  operation_counters counters;
  counting_less less(&counters);
  cxx14::vector<int> large;
  for (int i = 0; i < 1023; ++i) large.push_back(i * 2);
  cxx14::lower_bound(large.begin(), large.end(), 700, less);
  EXPECT_LE(counters.comparisons, 22);
  EXPECT_GE(counters.comparisons, 1);
}

// CONTRACT: algorithm:63
TEST(AlgorithmBinarySearch, UpperBoundPositions)
{
  int values[] = { 1, 2, 2, 2, 4, 6 };
  cxx14::vector<int> sequence(values, values + 6);

  EXPECT_EQ(4, offset(sequence.begin(),
      cxx14::upper_bound(sequence.begin(), sequence.end(), 2)));  // 重复值尾
  EXPECT_EQ(1, offset(sequence.begin(),
      cxx14::upper_bound(sequence.begin(), sequence.end(), 1)));
  EXPECT_EQ(6, offset(sequence.begin(),
      cxx14::upper_bound(sequence.begin(), sequence.end(), 6)));
  EXPECT_EQ(6, offset(sequence.begin(),
      cxx14::upper_bound(sequence.begin(), sequence.end(), 100)));
  EXPECT_TRUE(cxx14::upper_bound(sequence.begin(), sequence.begin(), 2)
              == sequence.begin());

  int descending_values[] = { 6, 4, 2, 2, 1 };
  cxx14::vector<int> descending(descending_values, descending_values + 5);
  EXPECT_EQ(4, offset(descending.begin(),
      cxx14::upper_bound(descending.begin(), descending.end(), 2,
                         counting_greater())));
}

// CONTRACT: algorithm:64
TEST(AlgorithmBinarySearch, EqualRangePair)
{
  int values[] = { 1, 2, 2, 2, 4 };
  cxx14::vector<int> sequence(values, values + 5);

  cxx14::vector<int>::iterator lower;
  cxx14::vector<int>::iterator upper;
  cxx14::pair<cxx14::vector<int>::iterator, cxx14::vector<int>::iterator>
      range = cxx14::equal_range(sequence.begin(), sequence.end(), 2);
  lower = range.first;
  upper = range.second;
  EXPECT_EQ(1, offset(sequence.begin(), lower));
  EXPECT_EQ(4, offset(sequence.begin(), upper));

  // 无匹配：两个迭代器相等（等于插入点）。
  cxx14::pair<cxx14::vector<int>::iterator, cxx14::vector<int>::iterator>
      missing = cxx14::equal_range(sequence.begin(), sequence.end(), 3);
  EXPECT_TRUE(missing.first == missing.second);
  EXPECT_EQ(4, offset(sequence.begin(), missing.first));

  // 谓词版。
  cxx14::pair<cxx14::vector<int>::iterator, cxx14::vector<int>::iterator>
      less_missing = cxx14::equal_range(sequence.begin(), sequence.end(), 3,
                                        counting_less());
  EXPECT_TRUE(less_missing.first == less_missing.second);
  EXPECT_EQ(4, offset(sequence.begin(), less_missing.first));

  EXPECT_TRUE(cxx14::equal_range(sequence.begin(), sequence.begin(), 1).first
              == sequence.begin());
}

// CONTRACT: algorithm:65
TEST(AlgorithmBinarySearch, BinarySearchMembership)
{
  int values[] = { 1, 2, 4, 6 };
  cxx14::vector<int> sequence(values, values + 4);

  EXPECT_TRUE(cxx14::binary_search(sequence.begin(), sequence.end(), 1));
  EXPECT_TRUE(cxx14::binary_search(sequence.begin(), sequence.end(), 6));
  EXPECT_TRUE(cxx14::binary_search(sequence.begin(), sequence.end(), 4));
  EXPECT_FALSE(cxx14::binary_search(sequence.begin(), sequence.end(), 3));
  EXPECT_FALSE(cxx14::binary_search(sequence.begin(), sequence.end(), 0));
  EXPECT_FALSE(cxx14::binary_search(sequence.begin(), sequence.begin(), 1));

  // 谓词版：降序区间上用 greater。
  int descending_values[] = { 6, 4, 2, 1 };
  cxx14::vector<int> descending(descending_values, descending_values + 4);
  EXPECT_TRUE(cxx14::binary_search(descending.begin(), descending.end(), 2,
                                   counting_greater()));
  EXPECT_FALSE(cxx14::binary_search(descending.begin(), descending.end(), 5,
                                    counting_greater()));
}
