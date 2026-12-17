// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// algorithm 单元测试：去重 / 划分族（docs/test-contract/algorithm.md 第 48–54 行）。
//
// 契约驱动：稳定性、返回的新尾/划分点、谓词调用次数（partition_point 的
// O(log n) 契约）、move-only 元素支持；不依赖未承诺的相对顺序。
#include <gtest/gtest.h>

#include "unit/algorithm/support_algorithm_fixtures.hpp"

namespace
{

using algorithm_test_support::counting_predicate;
using algorithm_test_support::is_even;
using algorithm_test_support::move_only;
using algorithm_test_support::operation_counters;
using algorithm_test_support::tracked_int;

struct same_parity_pair
{
  bool operator()(int lhs, int rhs) const { return (lhs % 2) == (rhs % 2); }
};

struct move_only_even
{
  bool operator()(const move_only& value) const
  { return value.value() % 2 == 0; }
};

struct move_only_same_parity
{
  bool operator()(const move_only& lhs, const move_only& rhs) const
  { return (lhs.value() % 2) == (rhs.value() % 2); }
};

void fill_move_only(move_only* first, const int* values, int count)
{
  for (int i = 0; i < count; ++i)
    {
      move_only value(values[i]);
      first[i] = cxx14::move(value);
    }
}

// 划分点必须满足：前缀全真、后缀全假（划分的可观察不变量）。
bool satisfies_partition(cxx14::vector<int>& sequence,
                         cxx14::vector<int>::iterator point)
{
  for (cxx14::vector<int>::iterator it = sequence.begin();
       it != sequence.end(); ++it)
    {
      const bool is_even_element = (*it % 2) == 0;
      const bool in_prefix = it < point;
      if (is_even_element != in_prefix) return false;
    }
  return true;
}

} // namespace

// CONTRACT: algorithm:48
TEST(AlgorithmUniquePartition, UniqueStableDedup)
{
  int values[] = { 1, 1, 2, 2, 2, 3, 1 };
  cxx14::vector<int> sequence(values, values + 7);

  cxx14::vector<int>::iterator tail = cxx14::unique(sequence.begin(),
                                                    sequence.end());
  EXPECT_EQ(sequence.begin() + 4, tail);
  EXPECT_EQ(1, sequence[0]);
  EXPECT_EQ(2, sequence[1]);
  EXPECT_EQ(3, sequence[2]);
  EXPECT_EQ(1, sequence[3]);

  // 严格递增：无相邻等价，返回 last。
  int increasing_values[] = { 1, 2, 3, 4 };
  cxx14::vector<int> increasing(increasing_values, increasing_values + 4);
  EXPECT_EQ(increasing.end(), cxx14::unique(increasing.begin(),
                                            increasing.end()));

  // 全同 / 空 / 单元素。
  int same_values[] = { 9, 9, 9 };
  cxx14::vector<int> same(same_values, same_values + 3);
  EXPECT_EQ(same.begin() + 1, cxx14::unique(same.begin(), same.end()));
  EXPECT_EQ(same.begin(), cxx14::unique(same.begin(), same.begin()));
  EXPECT_EQ(same.begin() + 1, cxx14::unique(same.begin(), same.begin() + 1));

  // 谓词版：同奇偶为等价关系 → 保留每组首个。
  int parity_values[] = { 1, 3, 2, 4, 5 };
  cxx14::vector<int> parity(parity_values, parity_values + 5);
  cxx14::vector<int>::iterator parity_tail = cxx14::unique(
      parity.begin(), parity.end(), same_parity_pair());
  EXPECT_EQ(parity.begin() + 3, parity_tail);
  EXPECT_EQ(1, parity[0]);
  EXPECT_EQ(2, parity[1]);
  EXPECT_EQ(5, parity[2]);

  // move-only 元素：全不重复原样保留；前导重复组压缩。
  move_only distinct[3];
  const int distinct_values[] = { 1, 2, 3 };
  fill_move_only(distinct, distinct_values, 3);
  EXPECT_EQ(distinct + 3, cxx14::unique(distinct, distinct + 3));
  EXPECT_EQ(3, distinct[2].value());

  move_only repeated[6];
  const int repeated_values[] = { 5, 5, 5, 7, 8, 8 };
  fill_move_only(repeated, repeated_values, 6);
  move_only* repeated_tail = cxx14::unique(repeated, repeated + 6);
  EXPECT_EQ(3, static_cast<int>(repeated_tail - repeated));
  EXPECT_EQ(5, repeated[0].value());
  EXPECT_EQ(7, repeated[1].value());
  EXPECT_EQ(8, repeated[2].value());

  // move-only 元素 + 谓词版。
  move_only parity_elements[5];
  const int parity_element_values[] = { 1, 3, 2, 4, 5 };
  fill_move_only(parity_elements, parity_element_values, 5);
  move_only* parity_element_tail = cxx14::unique(parity_elements,
                                                 parity_elements + 5,
                                                 move_only_same_parity());
  EXPECT_EQ(3, static_cast<int>(parity_element_tail - parity_elements));
  EXPECT_EQ(1, parity_elements[0].value());
  EXPECT_EQ(2, parity_elements[1].value());
  EXPECT_EQ(5, parity_elements[2].value());
}

// CONTRACT: algorithm:49
TEST(AlgorithmUniquePartition, UniqueCopyDedupAndPredicate)
{
  int values[] = { 1, 1, 2, 3, 3, 3 };
  cxx14::vector<int> sequence(values, values + 6);

  int target[6] = { 0, 0, 0, 0, 0, 0 };
  int* tail = cxx14::unique_copy(sequence.begin(), sequence.end(), target);
  EXPECT_EQ(target + 3, tail);
  EXPECT_EQ(1, target[0]);
  EXPECT_EQ(2, target[1]);
  EXPECT_EQ(3, target[2]);

  // 空 / 全同。
  int untouched[6] = { 0, 0, 0, 0, 0, 0 };
  EXPECT_EQ(untouched, cxx14::unique_copy(sequence.begin(), sequence.begin(),
                                          untouched));
  int same_values[] = { 4, 4 };
  cxx14::vector<int> same(same_values, same_values + 2);
  int same_target[2] = { 0, 0 };
  EXPECT_EQ(same_target + 1, cxx14::unique_copy(same.begin(), same.end(),
                                                same_target));
  EXPECT_EQ(4, same_target[0]);

  // 谓词版（同奇偶等价）。
  int parity_values[] = { 1, 3, 2, 4, 5 };
  cxx14::vector<int> parity(parity_values, parity_values + 5);
  int parity_target[5] = { 0, 0, 0, 0, 0 };
  int* parity_tail = cxx14::unique_copy(parity.begin(), parity.end(),
                                        parity_target, same_parity_pair());
  EXPECT_EQ(parity_target + 3, parity_tail);
  EXPECT_EQ(1, parity_target[0]);
  EXPECT_EQ(2, parity_target[1]);
  EXPECT_EQ(5, parity_target[2]);
}

// CONTRACT: algorithm:50
TEST(AlgorithmUniquePartition, PartitionReturnsBoundary)
{
  int values[] = { 1, 2, 3, 4, 5, 6 };
  cxx14::vector<int> sequence(values, values + 6);

  cxx14::vector<int>::iterator point = cxx14::partition(sequence.begin(),
                                                        sequence.end(),
                                                        is_even());
  EXPECT_TRUE(cxx14::is_partitioned(sequence.begin(), sequence.end(),
                                    is_even()));
  EXPECT_EQ(static_cast<int>(cxx14::distance(sequence.begin(), point)), 3);
  EXPECT_TRUE(satisfies_partition(sequence, point));
  EXPECT_EQ(point, cxx14::partition_point(sequence.begin(), sequence.end(),
                                          is_even()));

  // 全真 / 全假 / 无匹配 / 空区间。
  int all_values[] = { 2, 4, 6 };
  cxx14::vector<int> all(all_values, all_values + 3);
  EXPECT_EQ(all.end(), cxx14::partition(all.begin(), all.end(), is_even()));

  int none_values[] = { 1, 3, 5 };
  cxx14::vector<int> none(none_values, none_values + 3);
  EXPECT_EQ(none.begin(), cxx14::partition(none.begin(), none.end(),
                                           is_even()));

  EXPECT_EQ(sequence.begin(), cxx14::partition(sequence.begin(),
                                               sequence.begin(), is_even()));
}

// CONTRACT: algorithm:51
TEST(AlgorithmUniquePartition, StablePartitionPreservesRelativeOrder)
{
  int values[] = { 1, 2, 3, 4, 5, 6 };
  cxx14::vector<int> sequence(values, values + 6);

  cxx14::vector<int>::iterator point = cxx14::stable_partition(
      sequence.begin(), sequence.end(), is_even());
  EXPECT_EQ(sequence.begin() + 3, point);
  EXPECT_TRUE(satisfies_partition(sequence, point));
  // 稳定性：偶数 2,4,6 与奇数 1,3,5 各自保持原相对顺序。
  EXPECT_EQ(2, sequence[0]);
  EXPECT_EQ(4, sequence[1]);
  EXPECT_EQ(6, sequence[2]);
  EXPECT_EQ(1, sequence[3]);
  EXPECT_EQ(3, sequence[4]);
  EXPECT_EQ(5, sequence[5]);

  // 全真 / 全假 / 交替 / 前段满足 / 后段满足。
  int all_values[] = { 2, 4, 6 };
  cxx14::vector<int> all(all_values, all_values + 3);
  EXPECT_EQ(all.end(), cxx14::stable_partition(all.begin(), all.end(),
                                               is_even()));

  int none_values[] = { 1, 3, 5 };
  cxx14::vector<int> none(none_values, none_values + 3);
  EXPECT_EQ(none.begin(), cxx14::stable_partition(none.begin(), none.end(),
                                                  is_even()));

  int alternating_values[] = { 2, 1, 4, 3, 6, 5 };
  cxx14::vector<int> alternating(alternating_values, alternating_values + 6);
  EXPECT_EQ(alternating.begin() + 3,
            cxx14::stable_partition(alternating.begin(), alternating.end(),
                                    is_even()));
  EXPECT_EQ(2, alternating[0]);
  EXPECT_EQ(4, alternating[1]);
  EXPECT_EQ(6, alternating[2]);

  int prefix_values[] = { 2, 4, 1, 3 };
  cxx14::vector<int> prefix(prefix_values, prefix_values + 4);
  EXPECT_EQ(prefix.begin() + 2, cxx14::stable_partition(prefix.begin(),
                                                        prefix.end(),
                                                        is_even()));

  int suffix_values[] = { 1, 3, 2, 4 };
  cxx14::vector<int> suffix(suffix_values, suffix_values + 4);
  EXPECT_EQ(suffix.begin() + 2, cxx14::stable_partition(suffix.begin(),
                                                        suffix.end(),
                                                        is_even()));

  // 单元素满足谓词必须返回 end（BUG-ALGO-004 回归）。
  int single_values[] = { 2 };
  cxx14::vector<int> single(single_values, single_values + 1);
  EXPECT_EQ(single.end(), cxx14::stable_partition(single.begin(),
                                                  single.end(), is_even()));

  // move-only 元素：稳定划分。
  move_only elements[6];
  const int element_values[] = { 1, 2, 3, 4, 5, 6 };
  fill_move_only(elements, element_values, 6);
  move_only* move_point = cxx14::stable_partition(elements, elements + 6,
                                                  move_only_even());
  EXPECT_EQ(3, static_cast<int>(move_point - elements));
  EXPECT_EQ(2, elements[0].value());
  EXPECT_EQ(4, elements[1].value());
  EXPECT_EQ(6, elements[2].value());
  EXPECT_EQ(1, elements[3].value());
  EXPECT_EQ(3, elements[4].value());
  EXPECT_EQ(5, elements[5].value());
}

// CONTRACT: algorithm:52
TEST(AlgorithmUniquePartition, PartitionCopyReturnsTwoTails)
{
  int values[] = { 1, 2, 3, 4, 5, 6 };
  cxx14::vector<int> sequence(values, values + 6);

  int true_output[6] = { 0, 0, 0, 0, 0, 0 };
  int false_output[6] = { 0, 0, 0, 0, 0, 0 };
  cxx14::pair<int*, int*> tails = cxx14::partition_copy(
      sequence.begin(), sequence.end(), true_output, false_output, is_even());
  EXPECT_EQ(true_output + 3, tails.first);
  EXPECT_EQ(false_output + 3, tails.second);
  EXPECT_EQ(2, true_output[0]);
  EXPECT_EQ(6, true_output[2]);
  EXPECT_EQ(1, false_output[0]);
  EXPECT_EQ(5, false_output[2]);

  // 全真 / 全假 / 空区间。
  int all_values[] = { 2, 4 };
  cxx14::vector<int> all(all_values, all_values + 2);
  int all_true_output[2] = { 0, 0 };
  int all_false_output[2] = { 0, 0 };
  cxx14::pair<int*, int*> all_tails = cxx14::partition_copy(
      all.begin(), all.end(), all_true_output, all_false_output, is_even());
  EXPECT_EQ(all_true_output + 2, all_tails.first);
  EXPECT_EQ(all_false_output, all_tails.second);

  cxx14::pair<int*, int*> empty_tails = cxx14::partition_copy(
      sequence.begin(), sequence.begin(), all_true_output, all_false_output,
      is_even());
  EXPECT_EQ(all_true_output, empty_tails.first);
  EXPECT_EQ(all_false_output, empty_tails.second);
}

// CONTRACT: algorithm:53
TEST(AlgorithmUniquePartition, IsPartitionedStates)
{
  int partitioned_values[] = { 2, 4, 6, 1, 3 };
  cxx14::vector<int> partitioned(partitioned_values, partitioned_values + 5);
  EXPECT_TRUE(cxx14::is_partitioned(partitioned.begin(), partitioned.end(),
                                    is_even()));

  int alternating_values[] = { 2, 1, 4, 3 };
  cxx14::vector<int> alternating(alternating_values, alternating_values + 4);
  EXPECT_FALSE(cxx14::is_partitioned(alternating.begin(), alternating.end(),
                                     is_even()));

  int all_values[] = { 2, 4 };
  cxx14::vector<int> all(all_values, all_values + 2);
  EXPECT_TRUE(cxx14::is_partitioned(all.begin(), all.end(), is_even()));

  int none_values[] = { 1, 3 };
  cxx14::vector<int> none(none_values, none_values + 2);
  EXPECT_TRUE(cxx14::is_partitioned(none.begin(), none.end(), is_even()));

  EXPECT_TRUE(cxx14::is_partitioned(partitioned.begin(), partitioned.begin(),
                                    is_even()));
  int single_values[] = { 1 };
  EXPECT_TRUE(cxx14::is_partitioned(single_values, single_values + 1,
                                    is_even()));
}

// CONTRACT: algorithm:54
TEST(AlgorithmUniquePartition, PartitionPointLogarithmicBoundaries)
{
  int values[] = { 2, 4, 6, 8, 1, 3, 5 };
  cxx14::vector<int> sequence(values, values + 7);

  EXPECT_EQ(sequence.begin() + 4, cxx14::partition_point(sequence.begin(),
                                                         sequence.end(),
                                                         is_even()));
  // 空 → first；全真 → last；全假 → first。
  EXPECT_EQ(sequence.begin(), cxx14::partition_point(sequence.begin(),
                                                     sequence.begin(),
                                                     is_even()));
  int all_true_values[] = { 2, 4, 6 };
  cxx14::vector<int> all_true(all_true_values, all_true_values + 3);
  EXPECT_EQ(all_true.end(), cxx14::partition_point(all_true.begin(),
                                                   all_true.end(), is_even()));
  int all_false_values[] = { 1, 3, 5 };
  cxx14::vector<int> all_false(all_false_values, all_false_values + 3);
  EXPECT_EQ(all_false.begin(), cxx14::partition_point(all_false.begin(),
                                                      all_false.end(),
                                                      is_even()));

  // 复杂度契约：O(log n) 谓词调用（≤ ceil(log2(n))+1）。
  operation_counters counters;
  counting_predicate predicate(&counters);
  const int n = 1023;
  cxx14::vector<int> large;
  for (int i = 0; i < n; ++i) large.push_back(i < 700 ? 2 : 1);
  cxx14::partition_point(large.begin(), large.end(), predicate);
  EXPECT_LE(counters.predicate_calls, 12);
  EXPECT_GE(counters.predicate_calls, 1);
}
