// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 契约 algorithm#55（sort）：内省排序的 median-of-3 枢轴选择分支覆盖。
//
// 黑盒观测手段：sort 在区间长度 > 阈值时用 __unguarded_partition_pivot 选枢轴，
// 其中 __move_median_to_first 按 first / 中位 / last-1 三个候选值的 6 种全序关系
// 分别走不同 iter_swap 分支。这里构造 32 元素输入（造成一次枢轴选择），让三个候选
// 位（下标 0 / 16 / 31）遍历 6 种排列，再对「默认 less」与「自定义 greater」两种
// 实例各跑一遍，从而在公开接口层面覆盖枢轴选择的全部分支。
//
// 只使用公开聚合头；纯 C++98、gtest；无平台/编译器分支。

#include <gtest/gtest.h>

#include <cxx14/algorithm/algorithm.hpp>
#include <cxx14/container/container.hpp>
#include <cxx14/functional/functional.hpp>

namespace
{
  const std::size_t kSize = 32;

  // 构造 32 元素向量，三个枢轴候选位设为给定值，其余元素固定为 7。
  cxx14::vector<int> make_input(int __a0, int __amid, int __alast)
  {
    cxx14::vector<int> values(kSize, 7);
    // __move_median_to_first 的候选位：first+1 / first+（区间长/2）/ last-1。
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

// CONTRACT: algorithm:55
TEST(AlgorithmSortPivot, MedianOfThreeAllOrdersAscending)
{
  // (first, middle, last-1) 的 6 种全序关系。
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

// CONTRACT: algorithm:55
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
      // 自定义比较器实例：降序排序（greater<int> 是公开函数对象）。
      cxx14::sort(values.begin(), values.end(), cxx14::greater<int>());
      EXPECT_TRUE(is_nonincreasing(values));
      ASSERT_EQ(kSize, values.size());
      EXPECT_EQ(7, values[0]);
      EXPECT_EQ(1, values[values.size() - 1]);
    }
}
