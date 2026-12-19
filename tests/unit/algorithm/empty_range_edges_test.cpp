// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 契约算法族的空/退化区间边界（公共接口全覆盖：remove/remove_if/partition/
// next_permutation/prev_permutation/stable_partition 的空区间与极值臂）。
//
// 目的：锁定「空区间提前返回」与「无下一/上一排列」等退化分支；同时用较大
// 区间驱动 stable_partition 的递归分裂路径（缓冲可用时）。
//
// 只使用公开接口；纯 C++98、gtest；无平台/编译器分支。

#include <gtest/gtest.h>

#include <cxx14/cstddef.hpp>
#include <cxx14/algorithm/algorithm.hpp>
#include <cxx14/container/container.hpp>
#include <cxx14/functional/functional.hpp>

namespace
{
  bool is_even(int value) { return value % 2 == 0; }
}

// CONTRACT: algorithm:35
TEST(AlgorithmEmptyRangeEdges, RemoveAndRemoveIfEmptyRangeReturnFirst)
{
  cxx14::vector<int> values;
  EXPECT_EQ(values.begin(), cxx14::remove(values.begin(), values.end(), 7));
  EXPECT_EQ(values.begin(), cxx14::remove_if(values.begin(), values.end(),
                                             is_even));

  values.push_back(1);
  values.push_back(2);
  // 无匹配：返回 end；remove_if 删除偶数 2 后新尾 = begin + 1。
  EXPECT_EQ(values.end(), cxx14::remove(values.begin(), values.end(), 9));
  EXPECT_EQ(values.begin() + 1,
            cxx14::remove_if(values.begin(), values.end(), is_even));
}

// CONTRACT: algorithm:50
TEST(AlgorithmEmptyRangeEdges, PartitionEmptyRangeReturnsFirst)
{
  cxx14::vector<int> values;
  EXPECT_EQ(values.begin(), cxx14::partition(values.begin(), values.end(),
                                             is_even));
  // 已划分区间（全假）返回划分点 begin；（全真）返回 end。
  values.push_back(1);
  values.push_back(3);
  EXPECT_EQ(values.begin(), cxx14::partition(values.begin(), values.end(),
                                             is_even));
  cxx14::vector<int> all_even;
  all_even.push_back(2);
  all_even.push_back(4);
  EXPECT_EQ(all_even.end(),
            cxx14::partition(all_even.begin(), all_even.end(), is_even));
}

// CONTRACT: algorithm:86
TEST(AlgorithmEmptyRangeEdges, PermutationEdges)
{
  int empty_values[1] = {0};
  EXPECT_FALSE(cxx14::next_permutation(empty_values, empty_values));
  EXPECT_FALSE(cxx14::prev_permutation(empty_values, empty_values));

  // 单元素：既是首个也是最后一个排列。
  int single[1] = {42};
  EXPECT_FALSE(cxx14::next_permutation(single, single + 1));
  EXPECT_FALSE(cxx14::prev_permutation(single, single + 1));

  // 全降序：无下一排列；全升序：无上一排列。
  int descending[3] = {3, 2, 1};
  EXPECT_FALSE(cxx14::next_permutation(descending, descending + 3));
  int ascending[3] = {1, 2, 3};
  EXPECT_FALSE(cxx14::prev_permutation(ascending, ascending + 3));

  // 有下一/上一排列的常规路径（保证非仅走提前返回臂）。
  int plain[3] = {1, 2, 3};
  EXPECT_TRUE(cxx14::next_permutation(plain, plain + 3));
  EXPECT_EQ(1, plain[0]);
  EXPECT_EQ(3, plain[1]);
  EXPECT_EQ(2, plain[2]);
  int back[3] = {2, 3, 1};
  EXPECT_TRUE(cxx14::prev_permutation(back, back + 3));
  EXPECT_EQ(2, back[0]);
  EXPECT_EQ(1, back[1]);
  EXPECT_EQ(3, back[2]);
}

// CONTRACT: algorithm:51
TEST(AlgorithmEmptyRangeEdges, StablePartitionLargeRangeRecursiveSplit)
{
  // 大区间且混合真值 → 迫使 stable_partition 递归分裂（右侧前导 true 的
  // __right_split 路径），验证稳定性与结果。
  cxx14::vector<int> values;
  for (int i = 0; i < 400; ++i)
    values.push_back(i);

  cxx14::vector<int>::iterator split =
      cxx14::stable_partition(values.begin(), values.end(), is_even);
  EXPECT_EQ(200, static_cast<int>(split - values.begin()));
  for (int i = 0; i < 200; ++i)
    EXPECT_EQ(i * 2, values[static_cast<cxx14::size_t>(i)]);
  for (int i = 0; i < 200; ++i)
    EXPECT_EQ(i * 2 + 1, values[static_cast<cxx14::size_t>(200 + i)]);

  // 空区间与全真区间（两侧边界）。
  cxx14::vector<int> empty;
  EXPECT_EQ(empty.begin(), cxx14::stable_partition(empty.begin(), empty.end(),
                                                   is_even));
  cxx14::vector<int> all_even;
  for (int i = 0; i < 64; ++i)
    all_even.push_back(i * 2);
  EXPECT_EQ(all_even.end(),
            cxx14::stable_partition(all_even.begin(), all_even.end(),
                                    is_even));
}

// CONTRACT: algorithm:81
TEST(AlgorithmEmptyRangeEdges, MinMaxElementEmptyAndSingle)
{
  const int empty_values[1] = {0};
  cxx14::pair<const int *, const int *> empty_pair =
      cxx14::minmax_element(empty_values, empty_values);
  EXPECT_EQ(empty_values, empty_pair.first);
  EXPECT_EQ(empty_values, empty_pair.second);

  const int single_values[1] = {7};
  cxx14::pair<const int *, const int *> single_pair =
      cxx14::minmax_element(single_values, single_values + 1);
  EXPECT_EQ(single_values, single_pair.first);
  EXPECT_EQ(single_values, single_pair.second);
}
