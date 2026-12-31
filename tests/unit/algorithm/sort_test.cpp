// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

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

}

TEST(AlgorithmSort, SortAllSizesPatternsAndComparator)
{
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

  int values[] = { 3, 1, 4, 1, 5, 9, 2, 6 };
  cxx14::vector<int> sequence(values, values + 8);
  cxx14::sort(sequence.begin(), sequence.end(), counting_greater());
  EXPECT_EQ(9, sequence[0]);
  EXPECT_EQ(1, sequence[7]);
  for (cxx14::vector<int>::size_type i = 1; i < sequence.size(); ++i)
    EXPECT_GE(sequence[i - 1], sequence[i]);

  cxx14::vector<int> sorted_copy = sequence;
  cxx14::sort(sorted_copy.begin(), sorted_copy.end());
  EXPECT_EQ(multiset_checksum(values, 8),
            multiset_checksum(&sorted_copy[0], 8));

  int throwing_values[] = { 3, 1, 2 };
  EXPECT_THROW(cxx14::sort(throwing_values, throwing_values + 3,
                           throwing_less()), comparison_failure);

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

TEST(AlgorithmSort, StableSortKeepsEquivalentOrder)
{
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

  cxx14::vector<keyed> large;
  for (int i = 0; i < 130; ++i) large.push_back(keyed(i % 5, i));
  cxx14::stable_sort(large.begin(), large.end(), keyed_greater());
  for (cxx14::vector<keyed>::size_type i = 1; i < large.size(); ++i)
    EXPECT_GE(large[i - 1].key, large[i].key);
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

  int throwing_values[] = { 3, 1, 2 };
  EXPECT_THROW(cxx14::stable_sort(throwing_values, throwing_values + 3,
                                  throwing_less()), comparison_failure);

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

TEST(AlgorithmSort, PartialSortFrontRangeSorted)
{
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
          cxx14::vector<int> sorted_copy = sequence;
          cxx14::sort(sorted_copy.begin(), sorted_copy.end());
          for (int i = 0; i < n; ++i) EXPECT_EQ(expected[i], sorted_copy[i]);
        }
    }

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

  int throwing_values[] = { 3, 1, 2, 4 };
  EXPECT_THROW(cxx14::partial_sort(throwing_values, throwing_values + 2,
                                   throwing_values + 4, throwing_less()),
               comparison_failure);
}

TEST(AlgorithmSort, PartialSortCopyOutputBoundaries)
{
  int values[] = { 5, 1, 4, 2, 3 };
  cxx14::vector<int> sequence(values, values + 5);

  int full[5] = { 0, 0, 0, 0, 0 };
  EXPECT_EQ(full + 5, cxx14::partial_sort_copy(sequence.begin(),
                                               sequence.end(), full,
                                               full + 5));
  EXPECT_EQ(1, full[0]);
  EXPECT_EQ(5, full[4]);

  int small[2] = { 0, 0 };
  EXPECT_EQ(small + 2, cxx14::partial_sort_copy(sequence.begin(),
                                                sequence.end(), small,
                                                small + 2));
  EXPECT_EQ(1, small[0]);
  EXPECT_EQ(2, small[1]);

  int large[7] = { 9, 9, 9, 9, 9, 9, 9 };
  EXPECT_EQ(large + 5, cxx14::partial_sort_copy(sequence.begin(),
                                                sequence.end(), large,
                                                large + 7));
  EXPECT_EQ(1, large[0]);
  EXPECT_EQ(5, large[4]);

  int untouched[2] = { 9, 9 };
  EXPECT_EQ(untouched, cxx14::partial_sort_copy(sequence.begin(),
                                                sequence.end(), untouched,
                                                untouched));
  EXPECT_EQ(9, untouched[0]);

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

TEST(AlgorithmSort, NthElementPartitionInvariant)
{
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

  int values[] = { 3, 1, 2 };
  cxx14::vector<int> untouched(values, values + 3);
  cxx14::nth_element(untouched.begin(), untouched.end(), untouched.end());
  EXPECT_EQ(3, untouched[0]);

  int descending_values[] = { 1, 5, 2, 4, 3 };
  cxx14::vector<int> descending(descending_values, descending_values + 5);
  cxx14::nth_element(descending.begin(), descending.begin() + 2,
                     descending.end(), counting_greater());
  EXPECT_EQ(3, descending[2]);
  EXPECT_GE(descending[0], descending[2]);
  EXPECT_GE(descending[1], descending[2]);
  EXPECT_LE(descending[3], descending[2]);

  int throwing_values[] = { 3, 1, 2, 4 };
  EXPECT_THROW(cxx14::nth_element(throwing_values, throwing_values + 2,
                                  throwing_values + 4, throwing_less()),
               comparison_failure);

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

  EXPECT_FALSE(cxx14::is_sorted(ascending_values, ascending_values + 4,
                                counting_greater()));
  EXPECT_TRUE(cxx14::is_sorted(descending_values, descending_values + 2,
                               counting_greater()));
}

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

  int descending_values[] = { 5, 4, 4, 3, 6 };
  EXPECT_EQ(descending_values + 4,
            cxx14::is_sorted_until(descending_values, descending_values + 5,
                                   counting_greater()));
}
