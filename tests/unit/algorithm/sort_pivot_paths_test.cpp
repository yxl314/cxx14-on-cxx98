// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/algorithm/algorithm.hpp>
#include <cxx14/container/container.hpp>
#include <cxx14/functional/functional.hpp>

namespace
{
  const std::size_t kSize = 32;

  cxx14::vector<int> make_input(int __a0, int __amid, int __alast)
  {
    cxx14::vector<int> values(kSize, 7);
    values[1] = __a0;
    values[16] = __amid;
    values[31] = __alast;
    return values;
  }

  bool is_nondecreasing(const cxx14::vector<int> &values)
  {
    for (std::size_t i = 1; i < values.size(); ++i)
      if (values[i - 1] > values[i])
        return false;
    return true;
  }

  bool is_nonincreasing(const cxx14::vector<int> &values)
  {
    for (std::size_t i = 1; i < values.size(); ++i)
      if (values[i - 1] < values[i])
        return false;
    return true;
  }
}

TEST(AlgorithmSortPivot, MedianOfThreeAllOrdersAscending)
{
  const int permutations[6][3] = {
    {1, 2, 3}, {1, 3, 2}, {2, 1, 3}, {2, 3, 1}, {3, 1, 2}, {3, 2, 1}
  };

  for (int i = 0; i < 6; ++i)
    {
      cxx14::vector<int> values = make_input(permutations[i][0],
                                             permutations[i][1],
                                             permutations[i][2]);
      cxx14::sort(values.begin(), values.end());
      EXPECT_TRUE(is_nondecreasing(values));
      ASSERT_EQ(kSize, values.size());
      EXPECT_EQ(1, values[0]);
      EXPECT_EQ(7, values[values.size() - 1]);
    }
}

TEST(AlgorithmSortPivot, MedianOfThreeAllOrdersWithCustomComparator)
{
  const int permutations[6][3] = {
    {1, 2, 3}, {1, 3, 2}, {2, 1, 3}, {2, 3, 1}, {3, 1, 2}, {3, 2, 1}
  };

  for (int i = 0; i < 6; ++i)
    {
      cxx14::vector<int> values = make_input(permutations[i][0],
                                             permutations[i][1],
                                             permutations[i][2]);
      cxx14::sort(values.begin(), values.end(), cxx14::greater<int>());
      EXPECT_TRUE(is_nonincreasing(values));
      ASSERT_EQ(kSize, values.size());
      EXPECT_EQ(7, values[0]);
      EXPECT_EQ(1, values[values.size() - 1]);
    }
}
