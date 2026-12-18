// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// algorithm 单元测试：第二轮 Bug 狩猎新增边界（空区间/空针/并列语义/四迭代器重载/
// n<=0 计数/move-only 元素算法路径/vector<bool> 代理）。
//
// 契约来源：docs/test-contract/algorithm.md（返回值/区间内容/并列语义/异常透传）。
// 只使用模块聚合头；无平台/编译器分支；纯 C++98 + gtest 1.8.1。
#include <gtest/gtest.h>

#include <cxx14/cxx14.hpp>

#include <cstddef>

#include "unit/algorithm/support_algorithm_fixtures.hpp"

namespace
{

using algorithm_test_support::move_only;
using algorithm_test_support::move_only_less;

struct null_generator
{
  int operator()() const { return 0; }
};

struct count_calls
{
  int* calls;
  explicit count_calls(int* value) : calls(value) { }
  int operator()() const { return ++*calls; }
};

struct is_nonzero
{
  bool operator()(int value) const { return value != 0; }
};

} // namespace

// CONTRACT: algorithm:39
TEST(AlgorithmHuntRound2, FourIteratorMismatchStopsWhenEitherRangeEnds)
{
  int first[3] = {1, 2, 3};
  int longer[4] = {1, 2, 3, 4};
  int shorter[2] = {1, 2};
  cxx14::pair<int*, int*> longer_pair =
      cxx14::mismatch(first, first + 3, longer, longer + 4);
  EXPECT_EQ(first + 3, longer_pair.first);
  EXPECT_EQ(longer + 3, longer_pair.second);
  cxx14::pair<int*, int*> shorter_pair =
      cxx14::mismatch(first, first + 3, shorter, shorter + 2);
  EXPECT_EQ(first + 2, shorter_pair.first);
  EXPECT_EQ(shorter + 2, shorter_pair.second);
}

// CONTRACT: algorithm:41
TEST(AlgorithmHuntRound2, FourIteratorEqualChecksBothLengths)
{
  int first[3] = {1, 2, 3};
  int same[3] = {1, 2, 3};
  int longer[4] = {1, 2, 3, 4};
  EXPECT_TRUE(cxx14::equal(first, first + 3, same, same + 3));
  EXPECT_FALSE(cxx14::equal(first, first + 3, longer, longer + 4));
}

// CONTRACT: algorithm:42
TEST(AlgorithmHuntRound2, FourIteratorIsPermutationChecksLengthThenMultiset)
{
  int first[3] = {1, 2, 2};
  int permutation[3] = {2, 1, 2};
  int longer[4] = {1, 2, 2, 2};
  EXPECT_TRUE(cxx14::is_permutation(first, first + 3, permutation, permutation + 3));
  EXPECT_FALSE(cxx14::is_permutation(first, first + 3, longer, longer + 4));
}

TEST(AlgorithmHuntRound2, SearchAndFindEndWithEmptyNeedle)
{
  int haystack[5] = {1, 2, 1, 2, 1};
  int needle[1] = {0};
  EXPECT_EQ(haystack, cxx14::search(haystack, haystack + 5, needle, needle));
  EXPECT_EQ(haystack + 5, cxx14::find_end(haystack, haystack + 5, needle, needle));
  // 自重叠模式：aa 在 aaaa 中，search 取首个、find_end 取最后
  int text[4] = {1, 1, 1, 1};
  int pattern[2] = {1, 1};
  EXPECT_EQ(text, cxx14::search(text, text + 4, pattern, pattern + 2));
  EXPECT_EQ(text + 2, cxx14::find_end(text, text + 4, pattern, pattern + 2));
}

TEST(AlgorithmHuntRound2, SearchNNonPositiveCountReturnsFirst)
{
  int values[5] = {1, 2, 1, 2, 1};
  EXPECT_EQ(values, cxx14::search_n(values, values + 5, 0, 1));
  EXPECT_EQ(values, cxx14::search_n(values, values + 5, -2, 1));
  EXPECT_EQ(values + 1, cxx14::search_n(values, values + 5, 1, 2));
}

TEST(AlgorithmHuntRound2, MinMaxElementTieSemantics)
{
  // 并列语义：min_element 取首个最小；max_element 取首个最大；
  // minmax_element 取首个最小 + 最后一个最大（[alg.min.max]）。
  int values[6] = {3, 1, 1, 3, 2, 3};
  EXPECT_EQ(values + 1, cxx14::min_element(values, values + 6));
  EXPECT_EQ(values, cxx14::max_element(values, values + 6));
  cxx14::pair<int*, int*> result = cxx14::minmax_element(values, values + 6);
  EXPECT_EQ(values + 1, result.first);
  EXPECT_EQ(values + 5, result.second);
  // minmax 两值形态（1.1.1 起与 C++14 一致，返回 pair<const T&,const T&>）：
  // 并列时返回 (a, b)，转成按值 pair 后值相同。
  cxx14::pair<int, int> pair_result = cxx14::minmax(5, 5);
  EXPECT_EQ(5, pair_result.first);
  EXPECT_EQ(5, pair_result.second);
}

TEST(AlgorithmHuntRound2, PartialSortCopyBoundaryShapes)
{
  int source[8] = {5, 2, 7, 1, 9, 0, 3, 8};
  int zero_out[1] = {-1};
  EXPECT_EQ(zero_out, cxx14::partial_sort_copy(source, source + 8,
                                               zero_out, zero_out));
  int three_out[3] = {-1, -1, -1};
  EXPECT_EQ(three_out + 3, cxx14::partial_sort_copy(source, source + 8,
                                                    three_out, three_out + 3));
  EXPECT_EQ(0, three_out[0]);
  EXPECT_EQ(1, three_out[1]);
  EXPECT_EQ(2, three_out[2]);
  int large_out[20];
  for (int i = 0; i < 20; ++i) large_out[i] = -1;
  EXPECT_EQ(large_out + 8, cxx14::partial_sort_copy(source, source + 8,
                                                    large_out, large_out + 20));
  EXPECT_TRUE(cxx14::is_sorted(large_out, large_out + 8));
  EXPECT_EQ(three_out, cxx14::partial_sort_copy(source, source,
                                                three_out, three_out + 3));
}

TEST(AlgorithmHuntRound2, NonPositiveCountsDoNotWrite)
{
  int buffer[4] = {-7, -7, -7, -7};
  EXPECT_EQ(buffer, cxx14::fill_n(buffer, 0, 1));
  EXPECT_EQ(buffer, cxx14::fill_n(buffer, -3, 1));
  for (int i = 0; i < 4; ++i) EXPECT_EQ(-7, buffer[i]);
  EXPECT_EQ(buffer + 1, cxx14::copy_n(buffer, 0, buffer + 1));
  EXPECT_EQ(buffer + 1, cxx14::copy_n(buffer, -2, buffer + 1));
  int calls = 0;
  EXPECT_EQ(buffer, cxx14::generate_n(buffer, 0, count_calls(&calls)));
  EXPECT_EQ(buffer, cxx14::generate_n(buffer, -2, count_calls(&calls)));
  EXPECT_EQ(0, calls);
  EXPECT_EQ(buffer, cxx14::generate_n(buffer, 0, null_generator()));
}

TEST(AlgorithmHuntRound2, EmptyRangeAlgorithmsAreNoOps)
{
  /* R2b：数组至少 _S_threshold+1 个元素——空区间 sort 的分支表达式
     `__first + _S_threshold` 在 GCC5.4/-O2 会被 -Warray-bounds 判为越界
     （libstdc++ 因系统头不告警；本库头是用户头，故测试用足够大的数组，
     空区间语义不变）。 */
  int storage[32] = {0};
  int* first = storage;
  int* last = storage;
  int out[32] = {0};
  EXPECT_EQ(out, cxx14::copy(first, last, out));
  EXPECT_EQ(out, cxx14::move(first, last, out));
  EXPECT_EQ(last, cxx14::remove(first, last, 1));
  EXPECT_EQ(last, cxx14::unique(first, last));
  EXPECT_EQ(last, cxx14::partition(first, last, is_nonzero()));
  EXPECT_EQ(last, cxx14::lower_bound(first, last, 1));
  EXPECT_FALSE(cxx14::binary_search(first, last, 1));
  EXPECT_TRUE(cxx14::is_sorted(first, last));
  EXPECT_TRUE(cxx14::is_heap(first, last));
  cxx14::sort(first, last);
  cxx14::stable_sort(first, last);
  cxx14::make_heap(first, last);
  EXPECT_EQ(out, cxx14::merge(first, last, first, last, out));
  EXPECT_EQ(out, cxx14::set_union(first, last, first, last, out));
  EXPECT_EQ(0, cxx14::accumulate(first, last, 0));
  EXPECT_EQ(out, cxx14::partial_sum(first, last, out));
}

TEST(AlgorithmHuntRound2, MoveOnlyElementsThroughSortHeapAndUnique)
{
  const int source[8] = {5, 1, 5, 3, 2, 3, 4, 0};
  move_only values[8];
  for (int i = 0; i < 8; ++i)
  {
    move_only item(source[i]);
    values[i] = cxx14::move(item);
  }
  cxx14::sort(values, values + 8);
  EXPECT_TRUE(cxx14::is_sorted(values, values + 8));
  EXPECT_EQ(0, values[0].value());
  EXPECT_EQ(5, values[7].value());
  move_only heap_values[8];
  for (int i = 0; i < 8; ++i)
  {
    move_only item(source[i]);
    heap_values[i] = cxx14::move(item);
  }
  cxx14::make_heap(heap_values, heap_values + 8);
  EXPECT_TRUE(cxx14::is_heap(heap_values, heap_values + 8));
  cxx14::sort_heap(heap_values, heap_values + 8);
  EXPECT_TRUE(cxx14::is_sorted(heap_values, heap_values + 8));
  move_only unique_values[5];
  const int repeated[5] = {1, 1, 2, 2, 3};
  for (int i = 0; i < 5; ++i)
  {
    move_only item(repeated[i]);
    unique_values[i] = cxx14::move(item);
  }
  move_only* end = cxx14::unique(unique_values, unique_values + 5);
  EXPECT_EQ(unique_values + 3, end);
  EXPECT_EQ(1, unique_values[0].value());
  EXPECT_EQ(2, unique_values[1].value());
  EXPECT_EQ(3, unique_values[2].value());
}

TEST(AlgorithmHuntRound2, VectorBoolProxyThroughSortHeapAndBackInserter)
{
  cxx14::vector<bool> bits;
  for (int i = 0; i < 40; ++i) bits.push_back((i * 7) % 3 == 0);
  cxx14::sort(bits.begin(), bits.end());
  bool sorted = true;
  for (std::size_t i = 1; i < bits.size(); ++i)
    if (bits[i] < bits[i - 1]) sorted = false;
  EXPECT_TRUE(sorted);
  EXPECT_FALSE(bits[0]);
  EXPECT_TRUE(bits[bits.size() - 1]);

  cxx14::vector<bool> heap_bits;
  for (int i = 0; i < 20; ++i) heap_bits.push_back((i % 3) == 0);
  cxx14::make_heap(heap_bits.begin(), heap_bits.end());
  EXPECT_TRUE(cxx14::is_heap(heap_bits.begin(), heap_bits.end()));
  cxx14::sort_heap(heap_bits.begin(), heap_bits.end());
  EXPECT_TRUE(cxx14::is_sorted(heap_bits.begin(), heap_bits.end()));

  int source[10] = {0, 1, 0, 1, 1, 0, 0, 1, 0, 1};
  cxx14::vector<bool> copied;
  cxx14::copy(source, source + 10, cxx14::back_inserter(copied));
  ASSERT_EQ(std::size_t(10), copied.size());
  for (int i = 0; i < 10; ++i)
    EXPECT_EQ(source[i] != 0, static_cast<bool>(copied[i]));
  cxx14::vector<bool> filtered;
  cxx14::copy_if(source, source + 10, cxx14::back_inserter(filtered), is_nonzero());
  EXPECT_EQ(std::size_t(5), filtered.size());
}
