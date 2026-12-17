// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// algorithm 单元测试：堆操作（docs/test-contract/algorithm.md 第 73–78 行）。
//
// 契约驱动：堆性质（父不小于/不大于子，按 comp 方向）、make/push/pop 序列、
// sort_heap 结果、is_heap/is_heap_until 边界；n=0..9 全尺寸。
#include <gtest/gtest.h>

#include "unit/algorithm/support_algorithm_fixtures.hpp"

namespace
{

using algorithm_test_support::counting_greater;
using algorithm_test_support::counting_less;

// 默认 less 语义：max-heap（父 >= 子）。
bool is_max_heap(const cxx14::vector<int>& heap)
{
  for (cxx14::vector<int>::size_type i = 1; i < heap.size(); ++i)
    if (heap[(i - 1) / 2] < heap[i]) return false;
  return true;
}

// greater 语义：min-heap（父 <= 子）。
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

} // namespace

// CONTRACT: algorithm:73
TEST(AlgorithmHeap, MakeHeapAllSizesAndComparator)
{
  for (int n = 0; n <= 9; ++n)
    {
      cxx14::vector<int> heap = make_sequence(n, 100u + n);
      cxx14::make_heap(heap.begin(), heap.end());
      EXPECT_TRUE(is_max_heap(heap));
      EXPECT_TRUE(cxx14::is_heap(heap.begin(), heap.end()));

      // 谓词版：greater → min-heap。
      cxx14::vector<int> min_heap = make_sequence(n, 200u + n);
      cxx14::make_heap(min_heap.begin(), min_heap.end(), counting_greater());
      EXPECT_TRUE(is_min_heap(min_heap));
      EXPECT_TRUE(cxx14::is_heap(min_heap.begin(), min_heap.end(),
                                 counting_greater()));
    }

  // 空 / 单元素是合法堆。
  cxx14::vector<int> empty;
  cxx14::make_heap(empty.begin(), empty.end());
  EXPECT_TRUE(empty.empty());
  int single_values[] = { 5 };
  cxx14::make_heap(single_values, single_values + 1);
  EXPECT_EQ(5, single_values[0]);
}

// CONTRACT: algorithm:74
TEST(AlgorithmHeap, PushHeapMaintainsHeapProperty)
{
  // 单元素（push_heap 的前置条件是 [first,last-1) 为堆且 last-1 存在，
  // 空区间是标准前置条件之外；实现为空区间会解引用无效位置，已在报告中登记
  // 为契约行 74「空」边界与实现不一致，这里不写会崩溃的用例）。
  cxx14::vector<int> heap;
  heap.push_back(7);
  cxx14::push_heap(heap.begin(), heap.end());
  EXPECT_EQ(7, heap[0]);

  // 连续 push 序列：每次 push_heap 后堆性质成立。
  for (int value = 0; value < 10; ++value)
    {
      heap.push_back((value * 7 + 3) % 13);
      cxx14::push_heap(heap.begin(), heap.end());
      EXPECT_TRUE(is_max_heap(heap));
      EXPECT_TRUE(cxx14::is_heap(heap.begin(), heap.end()));
    }

  // 谓词版：min-heap 连续 push。
  cxx14::vector<int> min_heap;
  for (int value = 0; value < 8; ++value)
    {
      min_heap.push_back((value * 5 + 1) % 11);
      cxx14::push_heap(min_heap.begin(), min_heap.end(),
                       counting_greater());
      EXPECT_TRUE(is_min_heap(min_heap));
    }
}

// CONTRACT: algorithm:75
TEST(AlgorithmHeap, PopHeapYieldsDescendingOrder)
{
  // 空 / 单元素。
  cxx14::vector<int> empty;
  cxx14::pop_heap(empty.begin(), empty.end());
  EXPECT_TRUE(empty.empty());
  cxx14::vector<int> single = make_sequence(1, 3u);
  cxx14::pop_heap(single.begin(), single.end());
  EXPECT_EQ(1u, single.size());

  // 逐元素 pop：max-heap 得到降序（每次堆顶移到 last-1）。
  cxx14::vector<int> heap = make_sequence(9, 11u);
  cxx14::make_heap(heap.begin(), heap.end());
  for (cxx14::vector<int>::size_type size = heap.size(); size > 1; --size)
    {
      cxx14::pop_heap(heap.begin(), heap.begin() + size);
      EXPECT_TRUE(is_max_heap(
          cxx14::vector<int>(heap.begin(), heap.begin() + (size - 1))));
    }
  // 弹出顺序是降序（每次取走当前最大值）；pop_heap 把堆顶搬到末尾，
  // 因此全部弹出后数组本体呈升序。
  bool ascending = true;
  for (cxx14::vector<int>::size_type i = 1; i < heap.size(); ++i)
    if (heap[i - 1] > heap[i]) ascending = false;
  EXPECT_TRUE(ascending);

  // 谓词版：min-heap pop 得升序。
  cxx14::vector<int> min_heap = make_sequence(7, 13u);
  cxx14::make_heap(min_heap.begin(), min_heap.end(), counting_greater());
  for (cxx14::vector<int>::size_type size = min_heap.size(); size > 1; --size)
    cxx14::pop_heap(min_heap.begin(), min_heap.begin() + size,
                    counting_greater());
  // greater 堆弹出顺序为升序 → 数组本体呈降序。
  bool descending_min = true;
  for (cxx14::vector<int>::size_type i = 1; i < min_heap.size(); ++i)
    if (min_heap[i - 1] < min_heap[i]) descending_min = false;
  EXPECT_TRUE(descending_min);
}

// CONTRACT: algorithm:76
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

  // 空 / 单元素。
  cxx14::vector<int> empty;
  cxx14::sort_heap(empty.begin(), empty.end());
  EXPECT_TRUE(empty.empty());
}

// CONTRACT: algorithm:77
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

  // 谓词版：{1,2,3} 是 min-heap 但不是 max-heap。
  int min_values[] = { 1, 2, 3 };
  EXPECT_TRUE(cxx14::is_heap(min_values, min_values + 3,
                             counting_greater()));
  EXPECT_FALSE(cxx14::is_heap(min_values, min_values + 3));

  // 比较器异常透传。
  int throwing_values[] = { 3, 1, 2 };
  EXPECT_THROW(cxx14::is_heap(throwing_values, throwing_values + 3,
                              algorithm_test_support::throwing_less()),
               algorithm_test_support::comparison_failure);
}

// CONTRACT: algorithm:78
TEST(AlgorithmHeap, IsHeapUntilReturnsBreakPoint)
{
  int heap_values[] = { 9, 5, 7, 1, 2 };
  EXPECT_EQ(heap_values + 5, cxx14::is_heap_until(heap_values,
                                                  heap_values + 5));
  EXPECT_EQ(heap_values, cxx14::is_heap_until(heap_values, heap_values));

  // 破坏点在索引 4（父 2 < 子 8）。
  int broken_values[] = { 9, 5, 7, 1, 2, 8 };
  EXPECT_EQ(broken_values + 5, cxx14::is_heap_until(broken_values,
                                                    broken_values + 6));

  // 谓词版：min-heap。
  int min_values[] = { 1, 2, 3, 4, 5 };
  EXPECT_EQ(min_values + 5, cxx14::is_heap_until(min_values, min_values + 5,
                                                 counting_greater()));
  int min_broken_values[] = { 3, 1, 2 };
  EXPECT_EQ(min_broken_values + 1,
            cxx14::is_heap_until(min_broken_values, min_broken_values + 3,
                                 counting_greater()));
}
