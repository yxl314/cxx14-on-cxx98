// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cstddef>

#include "unit/algorithm/exception_fallback_test_allocation.hpp"
#include "unit/algorithm/support_algorithm_fixtures.hpp"

namespace
{

struct allocation_failure_guard
{
  explicit allocation_failure_guard(std::size_t min_bytes = 0)
    : previous_flag(algorithm_test_allocation::failure_enabled()),
      previous_min(algorithm_test_allocation::failure_min_bytes())
  {
    algorithm_test_allocation::failure_enabled() = true;
    algorithm_test_allocation::failure_min_bytes() = min_bytes;
  }
  ~allocation_failure_guard()
  {
    algorithm_test_allocation::failure_enabled() = previous_flag;
    algorithm_test_allocation::failure_min_bytes() = previous_min;
  }
  bool previous_flag;
  std::size_t previous_min;
};

}

namespace
{

using algorithm_test_support::copy_failure;
using algorithm_test_support::is_even;
using algorithm_test_support::throwing_copy;

struct throwing_copy_even
{
  bool operator()(const throwing_copy& value) const
  { return value.value() % 2 == 0; }
};

void fill_pseudo_random(int* values, int count, unsigned long seed)
{
  unsigned long state = seed;
  for (int i = 0; i < count; ++i)
    {
      state = state * 1103515245u + 12345u;
      values[i] = static_cast<int>((state >> 16) % 1000);
    }
}

bool is_ascending(const int* values, int count)
{
  for (int i = 1; i < count; ++i)
    if (values[i - 1] > values[i]) return false;
  return true;
}

unsigned long checksum(const int* values, int count)
{
  unsigned long sum = 0;
  unsigned long square_sum = 0;
  for (int i = 0; i < count; ++i)
    {
      const unsigned long value = static_cast<unsigned long>(values[i]);
      sum += value;
      square_sum += value * value;
    }
  return sum * 100003u + square_sum;
}

void fill_throwing_copy(throwing_copy* values, int count, int* budget,
                        int start)
{
  for (int i = 0; i < count; ++i)
    {
      throwing_copy value(start + i, budget);
      values[i] = value;
    }
}

}

TEST(AlgorithmExceptionFallback, StableSortFallsBackWithoutBufferAllocation)
{
  const int n = 64;
  int values[64];
  fill_pseudo_random(values, n, 20240301u);
  unsigned long checksum_before = checksum(values, n);

  {
    allocation_failure_guard guard;
    cxx14::stable_sort(values, values + n);
  }

  EXPECT_TRUE(is_ascending(values, n));
  EXPECT_EQ(checksum_before, checksum(values, n));
}

TEST(AlgorithmExceptionFallback, StableSortWithComparatorFallsBack)
{
  const int n = 48;
  int values[48];
  fill_pseudo_random(values, n, 20240302u);

  {
    allocation_failure_guard guard;
    cxx14::stable_sort(values, values + n,
                       algorithm_test_support::counting_greater());
  }

  bool descending = true;
  for (int i = 1; i < n; ++i)
    if (values[i - 1] < values[i]) descending = false;
  EXPECT_TRUE(descending);
}

TEST(AlgorithmExceptionFallback, StablePartitionFallsBackWithoutBuffer)
{
  const int n = 64;
  int values[64];
  for (int i = 0; i < n; ++i) values[i] = i;

  int* point = 0;
  {
    allocation_failure_guard guard;
    point = cxx14::stable_partition(values, values + n, is_even());
  }

  EXPECT_EQ(values + 32, point);
  for (int i = 0; i < 32; ++i)
    {
      EXPECT_EQ(2 * i, values[i]);
      EXPECT_EQ(2 * i + 1, values[32 + i]);
    }
}

TEST(AlgorithmExceptionFallback, InplaceMergeFallsBackWithoutBuffer)
{
  const int n = 64;
  int values[64];
  for (int i = 0; i < n / 2; ++i)
    {
      values[i] = 2 * i;
      values[n / 2 + i] = 2 * i + 1;
    }

  {
    allocation_failure_guard guard;
    cxx14::inplace_merge(values, values + n / 2, values + n);
  }

  EXPECT_TRUE(is_ascending(values, n));
  EXPECT_EQ(0, values[0]);
  EXPECT_EQ(n - 1, values[n - 1]);
}

TEST(AlgorithmExceptionFallback, InplaceMergeUnequalHalvesWithoutBuffer)
{
  int longer_values[] = { 1, 3, 5, 7, 2, 4 };
  {
    allocation_failure_guard guard;
    cxx14::inplace_merge(longer_values, longer_values + 4, longer_values + 6);
  }
  EXPECT_TRUE(is_ascending(longer_values, 6));

  int shorter_values[] = { 1, 2, 4, 6, 8 };
  {
    allocation_failure_guard guard;
    cxx14::inplace_merge(shorter_values, shorter_values + 2,
                         shorter_values + 5);
  }
  EXPECT_TRUE(is_ascending(shorter_values, 5));
}

TEST(AlgorithmExceptionFallback, StableSortCleansUpWhenElementCopyThrows)
{
  const int n = 32;
  int budget = 1000;
  throwing_copy values[32];
  fill_throwing_copy(values, n, &budget, 0);
  budget = 0;

  EXPECT_THROW(cxx14::stable_sort(values, values + n), copy_failure);
}

TEST(AlgorithmExceptionFallback, StablePartitionPropagatesElementCopyFailure)
{
  const int n = 32;
  int budget = 1000;
  throwing_copy values[32];
  fill_throwing_copy(values, n, &budget, 0);
  budget = 0;

  EXPECT_THROW(cxx14::stable_partition(values, values + n,
                                       throwing_copy_even()),
               copy_failure);
}

TEST(AlgorithmExceptionFallback, InplaceMergePropagatesElementCopyFailure)
{
  const int n = 32;
  int budget = 1000;
  throwing_copy values[32];
  fill_throwing_copy(values, n, &budget, 0);
  budget = 0;

  EXPECT_THROW(cxx14::inplace_merge(values, values + 16, values + 32),
               copy_failure);
}

TEST(AlgorithmExceptionFallback, SortPropagatesComparatorFailure)
{
  int values[] = { 3, 1, 2, 4 };
  EXPECT_THROW(cxx14::sort(values, values + 4,
                           algorithm_test_support::throwing_less()),
               algorithm_test_support::comparison_failure);
}

TEST(AlgorithmExceptionFallback, StableSortUsesSmallerBufferWhenLargeOneFails)
{
  const int n = 64;
  int values[64];
  fill_pseudo_random(values, n, 20240305u);
  unsigned long checksum_before = checksum(values, n);

  {
    allocation_failure_guard guard(128);
    cxx14::stable_sort(values, values + n);
  }

  EXPECT_TRUE(is_ascending(values, n));
  EXPECT_EQ(checksum_before, checksum(values, n));
}

TEST(AlgorithmExceptionFallback, InplaceMergeUsesSmallerBufferWhenLargeOneFails)
{
  const int n = 64;
  int values[64];
  for (int i = 0; i < n / 2; ++i)
    {
      values[i] = 2 * i;
      values[n / 2 + i] = 2 * i + 1;
    }

  {
    allocation_failure_guard guard(128);
    cxx14::inplace_merge(values, values + n / 2, values + n);
  }

  EXPECT_TRUE(is_ascending(values, n));
}

TEST(AlgorithmExceptionFallback, StablePartitionForwardRangeFallsBack)
{
  const int n = 24;
  cxx14::list<int> sequence;
  for (int i = 0; i < n; ++i) sequence.push_back(i);

  cxx14::list<int>::iterator point;
  {
    allocation_failure_guard guard;
    point = cxx14::stable_partition(sequence.begin(), sequence.end(),
                                     is_even());
  }

  EXPECT_EQ(12, static_cast<int>(cxx14::distance(sequence.begin(), point)));
  cxx14::list<int>::const_iterator it = sequence.begin();
  for (int i = 0; i < 12; ++i, ++it) EXPECT_EQ(2 * i, *it);
  for (int i = 0; i < 12; ++i, ++it) EXPECT_EQ(2 * i + 1, *it);
}

TEST(AlgorithmExceptionFallback, StablePartitionForwardAllTrueFallsBack)
{
  const int n = 8;
  cxx14::forward_list<int> sequence;
  for (int i = 0; i < n; ++i) sequence.push_front(2 * i);
  {
    allocation_failure_guard guard;
    EXPECT_TRUE(cxx14::stable_partition(sequence.begin(), sequence.end(),
                                        is_even())
                == sequence.end());
  }
}

TEST(AlgorithmExceptionFallback, StableSortSmallRangeFallsBack)
{
  int values[] = { 5, 1, 4, 2, 3, 0, 9, 7 };
  int descending[] = { 5, 1, 4, 2, 3, 0, 9, 7 };
  {
    allocation_failure_guard guard;
    cxx14::stable_sort(values, values + 8);
  }
  EXPECT_TRUE(is_ascending(values, 8));
  EXPECT_EQ(0, values[0]);
  EXPECT_EQ(9, values[7]);

  {
    allocation_failure_guard guard;
    cxx14::stable_sort(descending, descending + 8,
                       algorithm_test_support::counting_greater());
  }
  for (int i = 1; i < 8; ++i)
    EXPECT_GE(descending[i - 1], descending[i]);
  EXPECT_EQ(9, descending[0]);
  EXPECT_EQ(0, descending[7]);
}

TEST(AlgorithmExceptionFallback, StableSortCopyThrowsAfterFirstBufferElement)
{
  const int n = 32;
  int budget = 1000;
  throwing_copy values[32];
  fill_throwing_copy(values, n, &budget, 0);
  budget = 1;

  EXPECT_THROW(cxx14::stable_sort(values, values + n), copy_failure);
}
