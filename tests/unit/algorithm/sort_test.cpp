// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// algorithm 单元测试：排序族与有序区间判定（docs/test-contract/algorithm.md
// 第 55–61 行）。
//
// 契约驱动：只断言「排序结果的可观察量」——升序/按 comp 有序、多重集不变、
// 稳定性（stable_sort 承诺）、返回位置前缀/后缀不变量；复杂度只断言契约承诺的
// 同阶上界（不依赖具体比较次数实现细节）。
#include <gtest/gtest.h>

#include "unit/algorithm/support_algorithm_fixtures.hpp"

namespace
{

using algorithm_test_support::comparison_failure;
using algorithm_test_support::counting_less;
using algorithm_test_support::counting_greater;
using algorithm_test_support::move_only;
using algorithm_test_support::operation_counters;
using algorithm_test_support::throwing_less;

struct keyed
{
  int key;
  int id;
  keyed() : key(0), id(0) { }
  keyed(int key_value, int id_value) : key(key_value), id(id_value) { }
};

struct keyed_less
{
  bool operator()(const keyed& lhs, const keyed& rhs) const
  { return lhs.key < rhs.key; }
};

struct keyed_greater
{
  bool operator()(const keyed& lhs, const keyed& rhs) const
  { return lhs.key > rhs.key; }
};

bool is_ascending(const cxx14::vector<int>& sequence)
{
  for (cxx14::vector<int>::size_type i = 1; i < sequence.size(); ++i)
    if (sequence[i - 1] > sequence[i]) return false;
  return true;
}

// 顺序无关的多重集指纹（和 + 平方和）：排序只允许重排，不允许增删元素。
int multiset_checksum(const int* values, int count)
{
  int sum = 0;
  int square_sum = 0;
  for (int i = 0; i < count; ++i)
    {
      sum += values[i];
      square_sum += values[i] * values[i];
    }
  return sum * 100003 + square_sum;
}

// 确定性伪随机序列（LCG）：不依赖平台随机数，保证跨编译器同输入同结果。
void fill_pseudo_random(cxx14::vector<int>& sequence, int count,
                        unsigned long seed)
{
  unsigned long state = seed;
  for (int i = 0; i < count; ++i)
    {
      state = state * 1103515245u + 12345u;
      sequence.push_back(static_cast<int>((state >> 16) % 97));
    }
}

void fill_move_only(move_only* first, const int* values, int count)
{
  for (int i = 0; i < count; ++i)
    {
      move_only value(values[i]);
      first[i] = cxx14::move(value);
    }
}

} // namespace

// CONTRACT: algorithm:55
TEST(AlgorithmSort, SortAllSizesPatternsAndComparator)
{
  // n=0..40 全尺寸（含插入排序阈值 16 前后的边界）+ 有序/逆序/全等/有机模式。
  for (int n = 0; n <= 40; ++n)
    {
      cxx14::vector<int> ascending;
      for (int i = 0; i < n; ++i) ascending.push_back(i);
      cxx14::vector<int> copy = ascending;
      cxx14::sort(copy.begin(), copy.end());
      EXPECT_TRUE(is_ascending(copy));
      EXPECT_EQ(n, static_cast<int>(copy.size()));

      cxx14::vector<int> reversed;
      for (int i = n; i > 0; --i) reversed.push_back(i);
      cxx14::sort(reversed.begin(), reversed.end());
      EXPECT_TRUE(is_ascending(reversed));

      cxx14::vector<int> same;
      for (int i = 0; i < n; ++i) same.push_back(7);
      cxx14::sort(same.begin(), same.end());
      for (int i = 0; i < n; ++i) EXPECT_EQ(7, same[i]);

      cxx14::vector<int> organic;
      for (int i = 0; i < n; ++i) organic.push_back((i * 7 + 3) % (n + 1));
      cxx14::sort(organic.begin(), organic.end());
      EXPECT_TRUE(is_ascending(organic));
    }

  // 谓词版：降序。
  int values[] = { 3, 1, 4, 1, 5, 9, 2, 6 };
  cxx14::vector<int> sequence(values, values + 8);
  cxx14::sort(sequence.begin(), sequence.end(), counting_greater());
  EXPECT_EQ(9, sequence[0]);
  EXPECT_EQ(1, sequence[7]);
  for (cxx14::vector<int>::size_type i = 1; i < sequence.size(); ++i)
    EXPECT_GE(sequence[i - 1], sequence[i]);

  // 多重集不变（排序只重排）。
  cxx14::vector<int> sorted_copy = sequence;
  cxx14::sort(sorted_copy.begin(), sorted_copy.end());
  EXPECT_EQ(multiset_checksum(values, 8),
            multiset_checksum(&sorted_copy[0], 8));

  // 比较器异常透传。
  int throwing_values[] = { 3, 1, 2 };
  EXPECT_THROW(cxx14::sort(throwing_values, throwing_values + 3,
                           throwing_less()), comparison_failure);

  // move-only 元素：2 元素最小用例 / 重复 / 逆序（tag 载体排序）。
  move_only pair_values[2];
  const int pair_source[] = { 2, 1 };
  fill_move_only(pair_values, pair_source, 2);
  cxx14::sort(pair_values, pair_values + 2);
  EXPECT_EQ(1, pair_values[0].value());
  EXPECT_EQ(2, pair_values[1].value());

  move_only repeated[5];
  const int repeated_source[] = { 3, 1, 3, 1, 2 };
  fill_move_only(repeated, repeated_source, 5);
  cxx14::sort(repeated, repeated + 5);
  for (int i = 1; i < 5; ++i) EXPECT_LE(repeated[i - 1].value(),
                                        repeated[i].value());
  EXPECT_EQ(1, repeated[0].value());
  EXPECT_EQ(3, repeated[4].value());

  move_only reversed_values[4];
  const int reversed_source[] = { 4, 3, 2, 1 };
  fill_move_only(reversed_values, reversed_source, 4);
  cxx14::sort(reversed_values, reversed_values + 4);
  EXPECT_EQ(1, reversed_values[0].value());
  EXPECT_EQ(4, reversed_values[3].value());
}

// CONTRACT: algorithm:56
TEST(AlgorithmSort, StableSortKeepsEquivalentOrder)
{
  // 等价元素（同 key）保持原相对顺序：id 递增。
  keyed values[7] = {
    keyed(2, 0), keyed(1, 1), keyed(2, 2), keyed(1, 3),
    keyed(2, 4), keyed(1, 5), keyed(2, 6)
  };
  cxx14::stable_sort(values, values + 7, keyed_less());
  EXPECT_EQ(1, values[0].key);
  EXPECT_EQ(1, values[0].id);
  EXPECT_EQ(3, values[1].id);
  EXPECT_EQ(5, values[2].id);
  EXPECT_EQ(2, values[3].key);
  EXPECT_EQ(0, values[3].id);
  EXPECT_EQ(2, values[4].id);
  EXPECT_EQ(4, values[5].id);
  EXPECT_EQ(6, values[6].id);

  // n 大（超过插入排序阈值与归并 chunk）且带重复 key，稳定性仍成立。
  cxx14::vector<keyed> large;
  for (int i = 0; i < 130; ++i) large.push_back(keyed(i % 5, i));
  cxx14::stable_sort(large.begin(), large.end(), keyed_greater());
  for (cxx14::vector<keyed>::size_type i = 1; i < large.size(); ++i)
    EXPECT_GE(large[i - 1].key, large[i].key);     // 按 greater 已有序
  for (int key = 0; key < 5; ++key)
    {
      int last_id = -1;
      for (cxx14::vector<keyed>::size_type i = 0; i < large.size(); ++i)
        if (large[i].key == key)
          {
            EXPECT_LT(last_id, large[i].id);
            last_id = large[i].id;
          }
    }

  // 小尺寸 / 已排序 / 逆序 / 全等。
  cxx14::vector<int> empty;
  cxx14::stable_sort(empty.begin(), empty.end());
  int single_values[] = { 5 };
  cxx14::stable_sort(single_values, single_values + 1);
  EXPECT_EQ(5, single_values[0]);
  int reversed_values[] = { 4, 3, 2, 1 };
  cxx14::stable_sort(reversed_values, reversed_values + 4);
  EXPECT_EQ(1, reversed_values[0]);
  int same_values[] = { 2, 2, 2 };
  cxx14::stable_sort(same_values, same_values + 3);
  EXPECT_EQ(2, same_values[0]);

  // 比较器异常透传。
  int throwing_values[] = { 3, 1, 2 };
  EXPECT_THROW(cxx14::stable_sort(throwing_values, throwing_values + 3,
                                  throwing_less()), comparison_failure);

  // move-only 元素：2 元素最小用例 / 重复 / 逆序。
  move_only pair_values[2];
  const int pair_source[] = { 2, 1 };
  fill_move_only(pair_values, pair_source, 2);
  cxx14::stable_sort(pair_values, pair_values + 2);
  EXPECT_EQ(1, pair_values[0].value());
  EXPECT_EQ(2, pair_values[1].value());

  move_only repeated[4];
  const int repeated_source[] = { 2, 1, 2, 1 };
  fill_move_only(repeated, repeated_source, 4);
  cxx14::stable_sort(repeated, repeated + 4);
  EXPECT_EQ(1, repeated[0].value());
  EXPECT_EQ(2, repeated[3].value());

  move_only reversed[4];
  const int reversed_source[] = { 4, 3, 2, 1 };
  fill_move_only(reversed, reversed_source, 4);
  cxx14::stable_sort(reversed, reversed + 4);
  EXPECT_EQ(1, reversed[0].value());
  EXPECT_EQ(4, reversed[3].value());
}

// CONTRACT: algorithm:57
TEST(AlgorithmSort, PartialSortFrontRangeSorted)
{
  // n=0..12 全 k：前 k 个是整体最小的 k 个且有序，后半区不承诺顺序。
  for (int n = 0; n <= 12; ++n)
    {
      for (int k = 0; k <= n; ++k)
        {
          cxx14::vector<int> sequence;
          for (int i = 0; i < n; ++i) sequence.push_back((i * 5 + 1) % (n + 2));
          cxx14::vector<int> expected = sequence;
          cxx14::sort(expected.begin(), expected.end());
          cxx14::partial_sort(sequence.begin(), sequence.begin() + k,
                              sequence.end());
          for (int i = 0; i < k; ++i) EXPECT_EQ(expected[i], sequence[i]);
          // 多重集不变。
          cxx14::vector<int> sorted_copy = sequence;
          cxx14::sort(sorted_copy.begin(), sorted_copy.end());
          for (int i = 0; i < n; ++i) EXPECT_EQ(expected[i], sorted_copy[i]);
        }
    }

  // middle==first 不排序；middle==last 全排序；谓词版降序。
  int values[] = { 5, 4, 3, 2, 1 };
  cxx14::vector<int> untouched(values, values + 5);
  cxx14::partial_sort(untouched.begin(), untouched.begin(), untouched.end());
  EXPECT_EQ(5, untouched[0]);
  EXPECT_EQ(1, untouched[4]);

  cxx14::vector<int> full(values, values + 5);
  cxx14::partial_sort(full.begin(), full.end(), full.end());
  EXPECT_EQ(1, full[0]);
  EXPECT_EQ(5, full[4]);

  cxx14::vector<int> descending(values, values + 5);
  cxx14::partial_sort(descending.begin(), descending.begin() + 3,
                      descending.end(), counting_greater());
  EXPECT_EQ(5, descending[0]);
  EXPECT_EQ(4, descending[1]);
  EXPECT_EQ(3, descending[2]);

  // 比较器异常透传。
  int throwing_values[] = { 3, 1, 2, 4 };
  EXPECT_THROW(cxx14::partial_sort(throwing_values, throwing_values + 2,
                                   throwing_values + 4, throwing_less()),
               comparison_failure);
}

// CONTRACT: algorithm:58
TEST(AlgorithmSort, PartialSortCopyOutputBoundaries)
{
  int values[] = { 5, 1, 4, 2, 3 };
  cxx14::vector<int> sequence(values, values + 5);

  // 输出区间与输入等长：全排序复制。
  int full[5] = { 0, 0, 0, 0, 0 };
  EXPECT_EQ(full + 5, cxx14::partial_sort_copy(sequence.begin(),
                                               sequence.end(), full,
                                               full + 5));
  EXPECT_EQ(1, full[0]);
  EXPECT_EQ(5, full[4]);

  // 输出小于输入：只放最小的 k 个。
  int small[2] = { 0, 0 };
  EXPECT_EQ(small + 2, cxx14::partial_sort_copy(sequence.begin(),
                                                sequence.end(), small,
                                                small + 2));
  EXPECT_EQ(1, small[0]);
  EXPECT_EQ(2, small[1]);

  // 输出大于输入：其余位置保持不变，返回输出起点+输入长度。
  int large[7] = { 9, 9, 9, 9, 9, 9, 9 };
  EXPECT_EQ(large + 5, cxx14::partial_sort_copy(sequence.begin(),
                                                sequence.end(), large,
                                                large + 7));
  EXPECT_EQ(1, large[0]);
  EXPECT_EQ(5, large[4]);

  // 输出空区间：立即返回，不写任何元素。
  int untouched[2] = { 9, 9 };
  EXPECT_EQ(untouched, cxx14::partial_sort_copy(sequence.begin(),
                                                sequence.end(), untouched,
                                                untouched));
  EXPECT_EQ(9, untouched[0]);

  // 谓词版降序。
  int descending[3] = { 0, 0, 0 };
  EXPECT_EQ(descending + 3, cxx14::partial_sort_copy(sequence.begin(),
                                                     sequence.end(),
                                                     descending,
                                                     descending + 3,
                                                     counting_greater()));
  EXPECT_EQ(5, descending[0]);
  EXPECT_EQ(4, descending[1]);
  EXPECT_EQ(3, descending[2]);
}

// CONTRACT: algorithm:59
TEST(AlgorithmSort, NthElementPartitionInvariant)
{
  // n=0..15 全 nth：左侧不大于、右侧不小于，nth 位置为第 nth 小。
  for (int n = 0; n <= 15; ++n)
    {
      for (int nth = 0; nth <= n; ++nth)
        {
          cxx14::vector<int> sequence;
          for (int i = 0; i < n; ++i) sequence.push_back((i * 11 + 2) % (n + 1));
          cxx14::vector<int> expected = sequence;
          cxx14::sort(expected.begin(), expected.end());
          cxx14::nth_element(sequence.begin(), sequence.begin() + nth,
                             sequence.end());
          if (nth < n)
            {
              for (int i = 0; i < nth; ++i)
                EXPECT_LE(sequence[i], sequence[nth]);
              for (int i = nth + 1; i < n; ++i)
                EXPECT_GE(sequence[i], sequence[nth]);
              EXPECT_EQ(expected[nth], sequence[nth]);
            }
        }
    }

  // nth==last：提前返回，区间内容不变（契约明确的可观察边界）。
  int values[] = { 3, 1, 2 };
  cxx14::vector<int> untouched(values, values + 3);
  cxx14::nth_element(untouched.begin(), untouched.end(), untouched.end());
  EXPECT_EQ(3, untouched[0]);

  // 谓词版。
  int descending_values[] = { 1, 5, 2, 4, 3 };
  cxx14::vector<int> descending(descending_values, descending_values + 5);
  cxx14::nth_element(descending.begin(), descending.begin() + 2,
                     descending.end(), counting_greater());
  EXPECT_EQ(3, descending[2]);
  EXPECT_GE(descending[0], descending[2]);
  EXPECT_GE(descending[1], descending[2]);
  EXPECT_LE(descending[3], descending[2]);

  // 比较器异常透传。
  int throwing_values[] = { 3, 1, 2, 4 };
  EXPECT_THROW(cxx14::nth_element(throwing_values, throwing_values + 2,
                                  throwing_values + 4, throwing_less()),
               comparison_failure);

  // 复杂度契约：平均 O(n) 比较（n=2048 时远低于完整排序的 n log n）。
  operation_counters counters;
  counting_less less(&counters);
  cxx14::vector<int> large;
  fill_pseudo_random(large, 2048, 20240701u);
  cxx14::nth_element(large.begin(), large.begin() + 1024, large.end(), less);
  EXPECT_LE(counters.comparisons, 10 * 2048);
  EXPECT_GT(counters.comparisons, 0);
  for (int i = 0; i < 1024; ++i) EXPECT_LE(large[i], large[1024]);
  for (int i = 1025; i < 2048; ++i) EXPECT_GE(large[i], large[1024]);
}

// CONTRACT: algorithm:60
TEST(AlgorithmSort, IsSortedBoundaries)
{
  int ascending_values[] = { 1, 2, 2, 3 };
  EXPECT_TRUE(cxx14::is_sorted(ascending_values, ascending_values + 4));
  EXPECT_TRUE(cxx14::is_sorted(ascending_values, ascending_values));
  EXPECT_TRUE(cxx14::is_sorted(ascending_values, ascending_values + 1));

  int descending_values[] = { 2, 1 };
  EXPECT_FALSE(cxx14::is_sorted(descending_values, descending_values + 2));

  int tail_break_values[] = { 1, 2, 4, 3 };
  EXPECT_FALSE(cxx14::is_sorted(tail_break_values, tail_break_values + 4));

  // 谓词版：升序区间按 greater 判为 false，降序为 true。
  EXPECT_FALSE(cxx14::is_sorted(ascending_values, ascending_values + 4,
                                counting_greater()));
  EXPECT_TRUE(cxx14::is_sorted(descending_values, descending_values + 2,
                               counting_greater()));
}

// CONTRACT: algorithm:61
TEST(AlgorithmSort, IsSortedUntilReturnsBreakPoint)
{
  int values[] = { 1, 2, 4, 3, 5 };
  EXPECT_EQ(values + 3, cxx14::is_sorted_until(values, values + 5));

  int sorted_values[] = { 1, 2, 3 };
  EXPECT_EQ(sorted_values + 3, cxx14::is_sorted_until(sorted_values,
                                                      sorted_values + 3));
  EXPECT_EQ(sorted_values, cxx14::is_sorted_until(sorted_values,
                                                  sorted_values));
  EXPECT_EQ(sorted_values + 1, cxx14::is_sorted_until(sorted_values,
                                                      sorted_values + 1));

  // 谓词版：降序序列按 greater 视为有序。
  int descending_values[] = { 5, 4, 4, 3, 6 };
  EXPECT_EQ(descending_values + 4,
            cxx14::is_sorted_until(descending_values, descending_values + 5,
                                   counting_greater()));
}
