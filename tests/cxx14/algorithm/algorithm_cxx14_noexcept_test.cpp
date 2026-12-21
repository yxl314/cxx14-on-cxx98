// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// algorithm · C++14 标准模式 noexcept 契约断言（1.1.5 异常规范审计 · 铁面测试整改）
//
// 口径：C++14 标准（N4140）未对 <algorithm>/<numeric> 公开函数声明异常规范；
// 本库 1.1.5 契约基线保持全部公开 API 非 noexcept（可抛），与 N4140 及参考
// 实现一致。该项属标准未规定项，故本 TU 不以宿主 std 的 noexcept 为 oracle，
// 而逐项直接断言 `noexcept(cxx14::f(...)) == false`（统一契约选择，全机同
// 断言；详见 docs/验证/1.1.5/algorithm.md「铁面测试整改」节）。
// 覆盖：136 项公开 API（含比较器/谓词/函数对象/生成器/数值二元运算重载、
// iter_swap、min/max/minmax、shuffle）+ 8 项代理迭代器路径（cxx14::vector<bool>
// 的 __proxy_sort 等特化）；另以运行时用例确认排序结果正确、用户比较器异常
// 可跨算法调用传播且不 terminate。
//
// 编译标准：-std=c++14（tests/CMakeLists.txt 源文件级），只经公开聚合头。

#include <cxx14/algorithm/algorithm.hpp>
#include <cxx14/container/container.hpp>
#include <cxx14/cstddef.hpp>

#include <gtest/gtest.h>

#include <stdexcept>
#include <utility>

namespace
{

// 算法实参用的函数对象/生成器/引擎（不要求 nothrow：算法本身非 noexcept）。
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

// 代理迭代器路径（vector<bool>）运行时抛出比较器：确认 __proxy_sort 路径
// 在 C++14 模式下不 terminate、异常可跨算法调用传播。
struct ThrowingLess
{
  bool operator()(bool, bool) const { throw std::runtime_error("comparator"); }
};

}  // namespace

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
  // 两值 min/max/minmax：N4140 未声明 noexcept（C++14 为 constexpr），按 1.1.5
  // 契约保持非 noexcept（标准未规定项，统一直接断言，不作宿主 std 对拍）。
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
  // std::iter_swap 与 std::shuffle 的 noexcept 在 N4140 未规定；本库按 1.1.5
  // 契约均保持非 noexcept（统一直接断言，不作宿主 std 对拍）。
  EXPECT_FALSE(noexcept(cxx14::iter_swap(std::declval<int*>(), std::declval<int*>())));
  EXPECT_FALSE(noexcept(cxx14::shuffle(std::declval<int*>(), std::declval<int*>(),
                                       std::declval<EngineC&>())));
}

// 代理迭代器路径：cxx14::sort 等对 vector<bool> 的代理引用走 __proxy_sort
// 特化路径（algorithm.hpp 的 __is_proxy_reference 分派）；N4140 未对算法
// 声明 noexcept，按 1.1.5 契约保持非 noexcept（统一直接断言）。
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

// 运行时兜底：代理引用路径（__proxy_sort）的排序结果正确（升序），且用户
// 比较器抛出的异常可跨 cxx14::sort 传播、不 terminate（与非 noexcept 契约一致）。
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
