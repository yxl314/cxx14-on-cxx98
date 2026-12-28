// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/algorithm/algorithm.hpp>
#include <cxx14/container/container.hpp>
#include <cxx14/cstddef.hpp>

#include <gtest/gtest.h>

#include <stdexcept>
#include <utility>

namespace
{

struct Less
{
  bool operator()(int a, int b) const { return a < b; }
};

struct Unary
{
  bool operator()(int a) const { return a != 0; }
};

struct BinOp
{
  int operator()(int a, int b) const { return a + b; }
};

struct Gen
{
  int operator()() const { return 1; }
};

struct EngineC
{
  unsigned long operator()(unsigned long n) const { return n ? 1ul % n : 0ul; }
};

struct ThrowingLess
{
  bool operator()(bool, bool) const { throw std::runtime_error("comparator"); }
};

}

TEST(AlgorithmCxx14Noexcept, NonModifyingQueries)
{
  EXPECT_FALSE(noexcept(cxx14::all_of(std::declval<int*>(), std::declval<int*>(), std::declval<Unary>())));
  EXPECT_FALSE(noexcept(cxx14::any_of(std::declval<int*>(), std::declval<int*>(), std::declval<Unary>())));
  EXPECT_FALSE(noexcept(cxx14::none_of(std::declval<int*>(), std::declval<int*>(), std::declval<Unary>())));
  EXPECT_FALSE(noexcept(cxx14::for_each(std::declval<int*>(), std::declval<int*>(), std::declval<Unary>())));
  EXPECT_FALSE(noexcept(cxx14::find(std::declval<int*>(), std::declval<int*>(), 0)));
  EXPECT_FALSE(noexcept(cxx14::find_if(std::declval<int*>(), std::declval<int*>(), std::declval<Unary>())));
  EXPECT_FALSE(noexcept(cxx14::find_if_not(std::declval<int*>(), std::declval<int*>(), std::declval<Unary>())));
  EXPECT_FALSE(noexcept(cxx14::find_end(std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<int*>())));
  EXPECT_FALSE(noexcept(cxx14::find_end(std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<Less>())));
  EXPECT_FALSE(noexcept(cxx14::find_first_of(std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<int*>())));
  EXPECT_FALSE(noexcept(cxx14::find_first_of(std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<Less>())));
  EXPECT_FALSE(noexcept(cxx14::adjacent_find(std::declval<int*>(), std::declval<int*>())));
  EXPECT_FALSE(noexcept(cxx14::adjacent_find(std::declval<int*>(), std::declval<int*>(), std::declval<Less>())));
  EXPECT_FALSE(noexcept(cxx14::count(std::declval<int*>(), std::declval<int*>(), 0)));
  EXPECT_FALSE(noexcept(cxx14::count_if(std::declval<int*>(), std::declval<int*>(), std::declval<Unary>())));
  EXPECT_FALSE(noexcept(cxx14::mismatch(std::declval<int*>(), std::declval<int*>(), std::declval<int*>())));
  EXPECT_FALSE(noexcept(cxx14::mismatch(std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<Less>())));
  EXPECT_FALSE(noexcept(cxx14::equal(std::declval<int*>(), std::declval<int*>(), std::declval<int*>())));
  EXPECT_FALSE(noexcept(cxx14::equal(std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<Less>())));
  EXPECT_FALSE(noexcept(cxx14::is_permutation(std::declval<int*>(), std::declval<int*>(), std::declval<int*>())));
  EXPECT_FALSE(noexcept(cxx14::is_permutation(std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<Less>())));
  EXPECT_FALSE(noexcept(cxx14::search(std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<int*>())));
  EXPECT_FALSE(noexcept(cxx14::search(std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<Less>())));
  EXPECT_FALSE(noexcept(cxx14::search_n(std::declval<int*>(), std::declval<int*>(), 3, 0)));
  EXPECT_FALSE(noexcept(cxx14::search_n(std::declval<int*>(), std::declval<int*>(), 3, 0, std::declval<Less>())));
}



TEST(AlgorithmCxx14Noexcept, ModifyingCopyMoveFillGenerate)
{
  EXPECT_FALSE(noexcept(cxx14::copy(std::declval<int*>(), std::declval<int*>(), std::declval<int*>())));
  EXPECT_FALSE(noexcept(cxx14::copy_backward(std::declval<int*>(), std::declval<int*>(), std::declval<int*>())));
  EXPECT_FALSE(noexcept(cxx14::copy_if(std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<Unary>())));
  EXPECT_FALSE(noexcept(cxx14::copy_n(std::declval<int*>(), 3, std::declval<int*>())));
  EXPECT_FALSE(noexcept(cxx14::move(std::declval<int*>(), std::declval<int*>(), std::declval<int*>())));
  EXPECT_FALSE(noexcept(cxx14::move_backward(std::declval<int*>(), std::declval<int*>(), std::declval<int*>())));
  EXPECT_FALSE(noexcept(cxx14::swap_ranges(std::declval<int*>(), std::declval<int*>(), std::declval<int*>())));
  EXPECT_FALSE(noexcept(cxx14::transform(std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<Unary>())));
  EXPECT_FALSE(noexcept(cxx14::transform(std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<BinOp>())));
  EXPECT_FALSE(noexcept(cxx14::fill(std::declval<int*>(), std::declval<int*>(), 0)));
  EXPECT_FALSE(noexcept(cxx14::fill_n(std::declval<int*>(), 3, 0)));
  EXPECT_FALSE(noexcept(cxx14::generate(std::declval<int*>(), std::declval<int*>(), std::declval<Gen>())));
  EXPECT_FALSE(noexcept(cxx14::generate_n(std::declval<int*>(), 3, std::declval<Gen>())));
}



TEST(AlgorithmCxx14Noexcept, RemovalReplaceReverseRotateUniquePartition)
{
  EXPECT_FALSE(noexcept(cxx14::remove(std::declval<int*>(), std::declval<int*>(), 0)));
  EXPECT_FALSE(noexcept(cxx14::remove_if(std::declval<int*>(), std::declval<int*>(), std::declval<Unary>())));
  EXPECT_FALSE(noexcept(cxx14::remove_copy(std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), 0)));
  EXPECT_FALSE(noexcept(cxx14::remove_copy_if(std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<Unary>())));
  EXPECT_FALSE(noexcept(cxx14::replace(std::declval<int*>(), std::declval<int*>(), 0, 1)));
  EXPECT_FALSE(noexcept(cxx14::replace_if(std::declval<int*>(), std::declval<int*>(), std::declval<Unary>(), 1)));
  EXPECT_FALSE(noexcept(cxx14::replace_copy(std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), 0, 1)));
  EXPECT_FALSE(noexcept(cxx14::replace_copy_if(std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<Unary>(), 1)));
  EXPECT_FALSE(noexcept(cxx14::reverse(std::declval<int*>(), std::declval<int*>())));
  EXPECT_FALSE(noexcept(cxx14::reverse_copy(std::declval<int*>(), std::declval<int*>(), std::declval<int*>())));
  EXPECT_FALSE(noexcept(cxx14::rotate(std::declval<int*>(), std::declval<int*>(), std::declval<int*>())));
  EXPECT_FALSE(noexcept(cxx14::rotate_copy(std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<int*>())));
  EXPECT_FALSE(noexcept(cxx14::unique(std::declval<int*>(), std::declval<int*>())));
  EXPECT_FALSE(noexcept(cxx14::unique(std::declval<int*>(), std::declval<int*>(), std::declval<Less>())));
  EXPECT_FALSE(noexcept(cxx14::unique_copy(std::declval<int*>(), std::declval<int*>(), std::declval<int*>())));
  EXPECT_FALSE(noexcept(cxx14::unique_copy(std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<Less>())));
  EXPECT_FALSE(noexcept(cxx14::partition(std::declval<int*>(), std::declval<int*>(), std::declval<Unary>())));
  EXPECT_FALSE(noexcept(cxx14::stable_partition(std::declval<int*>(), std::declval<int*>(), std::declval<Unary>())));
  EXPECT_FALSE(noexcept(cxx14::partition_copy(std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<Unary>())));
  EXPECT_FALSE(noexcept(cxx14::is_partitioned(std::declval<int*>(), std::declval<int*>(), std::declval<Unary>())));
  EXPECT_FALSE(noexcept(cxx14::partition_point(std::declval<int*>(), std::declval<int*>(), std::declval<Unary>())));
}



TEST(AlgorithmCxx14Noexcept, SortingAndSelection)
{
  EXPECT_FALSE(noexcept(cxx14::sort(std::declval<int*>(), std::declval<int*>())));
  EXPECT_FALSE(noexcept(cxx14::sort(std::declval<int*>(), std::declval<int*>(), std::declval<Less>())));
  EXPECT_FALSE(noexcept(cxx14::stable_sort(std::declval<int*>(), std::declval<int*>())));
  EXPECT_FALSE(noexcept(cxx14::stable_sort(std::declval<int*>(), std::declval<int*>(), std::declval<Less>())));
  EXPECT_FALSE(noexcept(cxx14::partial_sort(std::declval<int*>(), std::declval<int*>(), std::declval<int*>())));
  EXPECT_FALSE(noexcept(cxx14::partial_sort(std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<Less>())));
  EXPECT_FALSE(noexcept(cxx14::partial_sort_copy(std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<int*>())));
  EXPECT_FALSE(noexcept(cxx14::partial_sort_copy(std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<Less>())));
  EXPECT_FALSE(noexcept(cxx14::nth_element(std::declval<int*>(), std::declval<int*>(), std::declval<int*>())));
  EXPECT_FALSE(noexcept(cxx14::nth_element(std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<Less>())));
  EXPECT_FALSE(noexcept(cxx14::is_sorted(std::declval<int*>(), std::declval<int*>())));
  EXPECT_FALSE(noexcept(cxx14::is_sorted(std::declval<int*>(), std::declval<int*>(), std::declval<Less>())));
  EXPECT_FALSE(noexcept(cxx14::is_sorted_until(std::declval<int*>(), std::declval<int*>())));
  EXPECT_FALSE(noexcept(cxx14::is_sorted_until(std::declval<int*>(), std::declval<int*>(), std::declval<Less>())));
}



TEST(AlgorithmCxx14Noexcept, BinarySearch)
{
  EXPECT_FALSE(noexcept(cxx14::lower_bound(std::declval<int*>(), std::declval<int*>(), 0)));
  EXPECT_FALSE(noexcept(cxx14::lower_bound(std::declval<int*>(), std::declval<int*>(), 0, std::declval<Less>())));
  EXPECT_FALSE(noexcept(cxx14::upper_bound(std::declval<int*>(), std::declval<int*>(), 0)));
  EXPECT_FALSE(noexcept(cxx14::upper_bound(std::declval<int*>(), std::declval<int*>(), 0, std::declval<Less>())));
  EXPECT_FALSE(noexcept(cxx14::equal_range(std::declval<int*>(), std::declval<int*>(), 0)));
  EXPECT_FALSE(noexcept(cxx14::equal_range(std::declval<int*>(), std::declval<int*>(), 0, std::declval<Less>())));
  EXPECT_FALSE(noexcept(cxx14::binary_search(std::declval<int*>(), std::declval<int*>(), 0)));
  EXPECT_FALSE(noexcept(cxx14::binary_search(std::declval<int*>(), std::declval<int*>(), 0, std::declval<Less>())));
}



TEST(AlgorithmCxx14Noexcept, MergeAndSetOperations)
{
  EXPECT_FALSE(noexcept(cxx14::merge(std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<int*>())));
  EXPECT_FALSE(noexcept(cxx14::merge(std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<Less>())));
  EXPECT_FALSE(noexcept(cxx14::inplace_merge(std::declval<int*>(), std::declval<int*>(), std::declval<int*>())));
  EXPECT_FALSE(noexcept(cxx14::inplace_merge(std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<Less>())));
  EXPECT_FALSE(noexcept(cxx14::set_union(std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<int*>())));
  EXPECT_FALSE(noexcept(cxx14::set_union(std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<Less>())));
  EXPECT_FALSE(noexcept(cxx14::set_intersection(std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<int*>())));
  EXPECT_FALSE(noexcept(cxx14::set_intersection(std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<Less>())));
  EXPECT_FALSE(noexcept(cxx14::set_difference(std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<int*>())));
  EXPECT_FALSE(noexcept(cxx14::set_difference(std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<Less>())));
  EXPECT_FALSE(noexcept(cxx14::set_symmetric_difference(std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<int*>())));
  EXPECT_FALSE(noexcept(cxx14::set_symmetric_difference(std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<Less>())));
  EXPECT_FALSE(noexcept(cxx14::includes(std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<int*>())));
  EXPECT_FALSE(noexcept(cxx14::includes(std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<Less>())));
}



TEST(AlgorithmCxx14Noexcept, HeapOperations)
{
  EXPECT_FALSE(noexcept(cxx14::make_heap(std::declval<int*>(), std::declval<int*>())));
  EXPECT_FALSE(noexcept(cxx14::make_heap(std::declval<int*>(), std::declval<int*>(), std::declval<Less>())));
  EXPECT_FALSE(noexcept(cxx14::push_heap(std::declval<int*>(), std::declval<int*>())));
  EXPECT_FALSE(noexcept(cxx14::push_heap(std::declval<int*>(), std::declval<int*>(), std::declval<Less>())));
  EXPECT_FALSE(noexcept(cxx14::pop_heap(std::declval<int*>(), std::declval<int*>())));
  EXPECT_FALSE(noexcept(cxx14::pop_heap(std::declval<int*>(), std::declval<int*>(), std::declval<Less>())));
  EXPECT_FALSE(noexcept(cxx14::sort_heap(std::declval<int*>(), std::declval<int*>())));
  EXPECT_FALSE(noexcept(cxx14::sort_heap(std::declval<int*>(), std::declval<int*>(), std::declval<Less>())));
  EXPECT_FALSE(noexcept(cxx14::is_heap(std::declval<int*>(), std::declval<int*>())));
  EXPECT_FALSE(noexcept(cxx14::is_heap(std::declval<int*>(), std::declval<int*>(), std::declval<Less>())));
  EXPECT_FALSE(noexcept(cxx14::is_heap_until(std::declval<int*>(), std::declval<int*>())));
  EXPECT_FALSE(noexcept(cxx14::is_heap_until(std::declval<int*>(), std::declval<int*>(), std::declval<Less>())));
}



TEST(AlgorithmCxx14Noexcept, MinMaxAndPermutation)
{
  EXPECT_FALSE(noexcept(cxx14::min(std::declval<const int&>(), std::declval<const int&>())));
  EXPECT_FALSE(noexcept(cxx14::min(std::declval<const int&>(), std::declval<const int&>(), std::declval<Less>())));
  EXPECT_FALSE(noexcept(cxx14::max(std::declval<const int&>(), std::declval<const int&>())));
  EXPECT_FALSE(noexcept(cxx14::max(std::declval<const int&>(), std::declval<const int&>(), std::declval<Less>())));
  EXPECT_FALSE(noexcept(cxx14::minmax(std::declval<const int&>(), std::declval<const int&>())));
  EXPECT_FALSE(noexcept(cxx14::minmax(std::declval<const int&>(), std::declval<const int&>(), std::declval<Less>())));
  EXPECT_FALSE(noexcept(cxx14::min_element(std::declval<int*>(), std::declval<int*>())));
  EXPECT_FALSE(noexcept(cxx14::min_element(std::declval<int*>(), std::declval<int*>(), std::declval<Less>())));
  EXPECT_FALSE(noexcept(cxx14::max_element(std::declval<int*>(), std::declval<int*>())));
  EXPECT_FALSE(noexcept(cxx14::max_element(std::declval<int*>(), std::declval<int*>(), std::declval<Less>())));
  EXPECT_FALSE(noexcept(cxx14::minmax_element(std::declval<int*>(), std::declval<int*>())));
  EXPECT_FALSE(noexcept(cxx14::minmax_element(std::declval<int*>(), std::declval<int*>(), std::declval<Less>())));
  EXPECT_FALSE(noexcept(cxx14::lexicographical_compare(std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<int*>())));
  EXPECT_FALSE(noexcept(cxx14::lexicographical_compare(std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<Less>())));
  EXPECT_FALSE(noexcept(cxx14::next_permutation(std::declval<int*>(), std::declval<int*>())));
  EXPECT_FALSE(noexcept(cxx14::next_permutation(std::declval<int*>(), std::declval<int*>(), std::declval<Less>())));
  EXPECT_FALSE(noexcept(cxx14::prev_permutation(std::declval<int*>(), std::declval<int*>())));
  EXPECT_FALSE(noexcept(cxx14::prev_permutation(std::declval<int*>(), std::declval<int*>(), std::declval<Less>())));
}



TEST(AlgorithmCxx14Noexcept, NumericOperations)
{
  EXPECT_FALSE(noexcept(cxx14::accumulate(std::declval<int*>(), std::declval<int*>(), 0)));
  EXPECT_FALSE(noexcept(cxx14::accumulate(std::declval<int*>(), std::declval<int*>(), 0, std::declval<BinOp>())));
  EXPECT_FALSE(noexcept(cxx14::inner_product(std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), 0)));
  EXPECT_FALSE(noexcept(cxx14::inner_product(std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), 0, std::declval<BinOp>(), std::declval<BinOp>())));
  EXPECT_FALSE(noexcept(cxx14::partial_sum(std::declval<int*>(), std::declval<int*>(), std::declval<int*>())));
  EXPECT_FALSE(noexcept(cxx14::partial_sum(std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<BinOp>())));
  EXPECT_FALSE(noexcept(cxx14::adjacent_difference(std::declval<int*>(), std::declval<int*>(), std::declval<int*>())));
  EXPECT_FALSE(noexcept(cxx14::adjacent_difference(std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<BinOp>())));
  EXPECT_FALSE(noexcept(cxx14::iota(std::declval<int*>(), std::declval<int*>(), 0)));
}



TEST(AlgorithmCxx14Noexcept, IterSwapAndShuffle)
{
  EXPECT_FALSE(noexcept(cxx14::iter_swap(std::declval<int*>(), std::declval<int*>())));
  EXPECT_FALSE(noexcept(cxx14::shuffle(std::declval<int*>(), std::declval<int*>(),
                                       std::declval<EngineC&>())));
}

TEST(AlgorithmCxx14Noexcept, ProxyIteratorPaths)
{
  typedef cxx14::vector<bool>::iterator CIt;
  EXPECT_FALSE(noexcept(cxx14::sort(std::declval<CIt>(), std::declval<CIt>())));
  EXPECT_FALSE(noexcept(cxx14::stable_sort(std::declval<CIt>(), std::declval<CIt>())));
  EXPECT_FALSE(noexcept(cxx14::partial_sort(std::declval<CIt>(), std::declval<CIt>(),
                                            std::declval<CIt>())));
  EXPECT_FALSE(noexcept(cxx14::nth_element(std::declval<CIt>(), std::declval<CIt>(),
                                           std::declval<CIt>())));
  EXPECT_FALSE(noexcept(cxx14::reverse(std::declval<CIt>(), std::declval<CIt>())));
  EXPECT_FALSE(noexcept(cxx14::make_heap(std::declval<CIt>(), std::declval<CIt>())));
  EXPECT_FALSE(noexcept(cxx14::iter_swap(std::declval<CIt>(), std::declval<CIt>())));
  EXPECT_FALSE(noexcept(cxx14::swap_ranges(std::declval<CIt>(), std::declval<CIt>(),
                                           std::declval<CIt>())));
}

TEST(AlgorithmCxx14ProxyIterators, SortAndThrowPropagation)
{
  cxx14::vector<bool> cv;
  const bool bits[7] = {true, false, true, true, false, false, true};
  const bool expected[7] = {false, false, false, true, true, true, true};
  for (int i = 0; i < 7; ++i)
    cv.push_back(bits[i]);
  cxx14::sort(cv.begin(), cv.end());
  ASSERT_EQ(static_cast<cxx14::size_t>(7), cv.size());
  EXPECT_TRUE(cxx14::is_sorted(cv.begin(), cv.end()));
  for (cxx14::size_t i = 0; i < cv.size(); ++i)
    EXPECT_EQ(expected[i], static_cast<bool>(cv[i])) << "i=" << i;

  cxx14::vector<bool> tv;
  tv.push_back(false);
  tv.push_back(true);
  EXPECT_THROW(cxx14::sort(tv.begin(), tv.end(), ThrowingLess()),
               std::runtime_error);
}
