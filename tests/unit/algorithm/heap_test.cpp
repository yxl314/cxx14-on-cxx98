// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include "unit/algorithm/support_algorithm_fixtures.hpp"

namespace
{

using algorithm_test_support::counting_greater;
using algorithm_test_support::counting_less;

bool is_max_heap(const cxx14::vector<int>& heap)
{
  for (cxx14::vector<int>::size_type i = 1; i < heap.size(); ++i)
    if (heap[(i - 1) / 2] < heap[i]) return false;
  return true;
}

bool is_min_heap(const cxx14::vector<int>& heap)
{
  for (cxx14::vector<int>::size_type i = 1; i < heap.size(); ++i)
    if (heap[(i - 1) / 2] > heap[i]) return false;
  return true;
}

cxx14::vector<int> make_sequence(int count, unsigned long seed)
{
  cxx14::vector<int> out;
  unsigned long state = seed;
  for (int i = 0; i < count; ++i)
    {
      state = state * 1103515245u + 12345u;
      out.push_back(static_cast<int>((state >> 16) % 31));
    }
  return out;
}

}

TEST(AlgorithmHeap, MakeHeapAllSizesAndComparator)
{
  for (int n = 0; n <= 9; ++n)
    {
      cxx14::vector<int> heap = make_sequence(n, 100u + n);
      cxx14::make_heap(heap.begin(), heap.end());
      EXPECT_TRUE(is_max_heap(heap));
      EXPECT_TRUE(cxx14::is_heap(heap.begin(), heap.end()));

      cxx14::vector<int> min_heap = make_sequence(n, 200u + n);
      cxx14::make_heap(min_heap.begin(), min_heap.end(), counting_greater());
      EXPECT_TRUE(is_min_heap(min_heap));
      EXPECT_TRUE(cxx14::is_heap(min_heap.begin(), min_heap.end(),
                                 counting_greater()));
    }

  cxx14::vector<int> empty;
  cxx14::make_heap(empty.begin(), empty.end());
  EXPECT_TRUE(empty.empty());
  int single_values[] = { 5 };
  cxx14::make_heap(single_values, single_values + 1);
  EXPECT_EQ(5, single_values[0]);
}

TEST(AlgorithmHeap, PushHeapMaintainsHeapProperty)
{
  cxx14::vector<int> heap;
  heap.push_back(7);
  cxx14::push_heap(heap.begin(), heap.end());
  EXPECT_EQ(7, heap[0]);

  for (int value = 0; value < 10; ++value)
    {
      heap.push_back((value * 7 + 3) % 13);
      cxx14::push_heap(heap.begin(), heap.end());
      EXPECT_TRUE(is_max_heap(heap));
      EXPECT_TRUE(cxx14::is_heap(heap.begin(), heap.end()));
    }

  cxx14::vector<int> min_heap;
  for (int value = 0; value < 8; ++value)
    {
      min_heap.push_back((value * 5 + 1) % 11);
      cxx14::push_heap(min_heap.begin(), min_heap.end(),
                       counting_greater());
      EXPECT_TRUE(is_min_heap(min_heap));
    }
}

TEST(AlgorithmHeap, PopHeapYieldsDescendingOrder)
{
  cxx14::vector<int> empty;
  cxx14::pop_heap(empty.begin(), empty.end());
  EXPECT_TRUE(empty.empty());
  cxx14::vector<int> single = make_sequence(1, 3u);
  cxx14::pop_heap(single.begin(), single.end());
  EXPECT_EQ(1u, single.size());

  cxx14::vector<int> heap = make_sequence(9, 11u);
  cxx14::make_heap(heap.begin(), heap.end());
  for (cxx14::vector<int>::size_type size = heap.size(); size > 1; --size)
    {
      cxx14::pop_heap(heap.begin(), heap.begin() + size);
      EXPECT_TRUE(is_max_heap(
          cxx14::vector<int>(heap.begin(), heap.begin() + (size - 1))));
    }
  bool ascending = true;
  for (cxx14::vector<int>::size_type i = 1; i < heap.size(); ++i)
    if (heap[i - 1] > heap[i]) ascending = false;
  EXPECT_TRUE(ascending);

  cxx14::vector<int> min_heap = make_sequence(7, 13u);
  cxx14::make_heap(min_heap.begin(), min_heap.end(), counting_greater());
  for (cxx14::vector<int>::size_type size = min_heap.size(); size > 1; --size)
    cxx14::pop_heap(min_heap.begin(), min_heap.begin() + size,
                    counting_greater());
  bool descending_min = true;
  for (cxx14::vector<int>::size_type i = 1; i < min_heap.size(); ++i)
    if (min_heap[i - 1] < min_heap[i]) descending_min = false;
  EXPECT_TRUE(descending_min);
}

TEST(AlgorithmHeap, SortHeapSortsInPlace)
{
  for (int n = 0; n <= 9; ++n)
    {
      cxx14::vector<int> ascending = make_sequence(n, 300u + n);
      cxx14::make_heap(ascending.begin(), ascending.end());
      cxx14::sort_heap(ascending.begin(), ascending.end());
      for (int i = 1; i < n; ++i) EXPECT_LE(ascending[i - 1], ascending[i]);

      cxx14::vector<int> descending = make_sequence(n, 400u + n);
      cxx14::make_heap(descending.begin(), descending.end(),
                       counting_greater());
      cxx14::sort_heap(descending.begin(), descending.end(),
                       counting_greater());
      for (int i = 1; i < n; ++i)
        EXPECT_GE(descending[i - 1], descending[i]);
    }

  cxx14::vector<int> empty;
  cxx14::sort_heap(empty.begin(), empty.end());
  EXPECT_TRUE(empty.empty());
}

TEST(AlgorithmHeap, IsHeapDetectsBrokenProperty)
{
  int heap_values[] = { 9, 5, 7, 1, 2 };
  cxx14::vector<int> heap(heap_values, heap_values + 5);
  EXPECT_TRUE(cxx14::is_heap(heap.begin(), heap.end()));

  int broken_values[] = { 9, 5, 7, 1, 8 };
  cxx14::vector<int> broken(broken_values, broken_values + 5);
  EXPECT_FALSE(cxx14::is_heap(broken.begin(), broken.end()));

  int minimal_break_values[] = { 1, 2 };
  EXPECT_FALSE(cxx14::is_heap(minimal_break_values,
                              minimal_break_values + 2));

  EXPECT_TRUE(cxx14::is_heap(heap.begin(), heap.begin()));
  EXPECT_TRUE(cxx14::is_heap(heap.begin(), heap.begin() + 1));

  int min_values[] = { 1, 2, 3 };
  EXPECT_TRUE(cxx14::is_heap(min_values, min_values + 3,
                             counting_greater()));
  EXPECT_FALSE(cxx14::is_heap(min_values, min_values + 3));

  int throwing_values[] = { 3, 1, 2 };
  EXPECT_THROW(cxx14::is_heap(throwing_values, throwing_values + 3,
                              algorithm_test_support::throwing_less()),
               algorithm_test_support::comparison_failure);
}

TEST(AlgorithmHeap, IsHeapUntilReturnsBreakPoint)
{
  int heap_values[] = { 9, 5, 7, 1, 2 };
  EXPECT_EQ(heap_values + 5, cxx14::is_heap_until(heap_values,
                                                  heap_values + 5));
  EXPECT_EQ(heap_values, cxx14::is_heap_until(heap_values, heap_values));

  int broken_values[] = { 9, 5, 7, 1, 2, 8 };
  EXPECT_EQ(broken_values + 5, cxx14::is_heap_until(broken_values,
                                                    broken_values + 6));

  int min_values[] = { 1, 2, 3, 4, 5 };
  EXPECT_EQ(min_values + 5, cxx14::is_heap_until(min_values, min_values + 5,
                                                 counting_greater()));
  int min_broken_values[] = { 3, 1, 2 };
  EXPECT_EQ(min_broken_values + 1,
            cxx14::is_heap_until(min_broken_values, min_broken_values + 3,
                                 counting_greater()));
}
