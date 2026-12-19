// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// algorithm · C++14 标准模式 noexcept 对拍（1.1.5 异常规范审计）
//
// 对拍口径：C++14 的 <algorithm>/<numeric> 公开函数在 GCC 6.4 参考实现中均不带
// 异常规范（stl_algo.h / stl_algobase.h / stl_heap.h / stl_numeric.h /
// stl_tempbuf.h 的 noexcept 计数为 0；C++14 标准同样未声明 noexcept），宿主
// libstdc++ 的 std:: 同名函数因此全部可抛（noexcept(expr) == false）。
// 本用例对 cxx14::<algorithm>/<numeric> 的全部公开 API（含比较器/谓词/函数对象/
// 生成器/数值二元运算重载与 iter_swap/shuffle）逐项比较
// `noexcept(cxx14::f(...))` 与 `noexcept(std::f(...))`；另对代理迭代器路径
// （cxx14::vector<bool>，走 algorithm.hpp 的 __proxy_sort 特化）做同口径对拍，
// 并以运行时抛出的比较器确认异常可传播、不 terminate。详细矩阵与结论见
// docs/验证/1.1.5/algorithm.md。
//
// 编译标准：-std=c++14（tests/CMakeLists.txt 源文件级），只经公开聚合头。

#include <cxx14/algorithm/algorithm.hpp>
#include <cxx14/container/container.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <numeric>
#include <random>
#include <stdexcept>
#include <utility>
#include <vector>

static_assert(CXX14_TEST_STD_LEVEL >= 201402L,
              "algorithm C++14 noexcept 对拍必须在 C++14 标准模式下编译");

namespace
{

// 与 std 侧可互换语义的函数对象/生成器/引擎；不要求 nothrow（标准算法本身
// 不声明 noexcept，故 noexcept(expr) 与实参是否可抛无关）。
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

// 矩阵断言：cxx14 与 std 的 noexcept 结果逐项相等（两侧均为 false）。
#define CXX14_NOEXCEPT_EQ(...)                                               \
  EXPECT_EQ(noexcept(cxx14::__VA_ARGS__), noexcept(std::__VA_ARGS__))        \
      << "cxx14::" #__VA_ARGS__

TEST(AlgorithmCxx14Noexcept, NonModifyingQueries)
{
  CXX14_NOEXCEPT_EQ(all_of(std::declval<int*>(), std::declval<int*>(), std::declval<Unary>()));
  CXX14_NOEXCEPT_EQ(any_of(std::declval<int*>(), std::declval<int*>(), std::declval<Unary>()));
  CXX14_NOEXCEPT_EQ(none_of(std::declval<int*>(), std::declval<int*>(), std::declval<Unary>()));
  CXX14_NOEXCEPT_EQ(for_each(std::declval<int*>(), std::declval<int*>(), std::declval<Unary>()));
  CXX14_NOEXCEPT_EQ(find(std::declval<int*>(), std::declval<int*>(), 0));
  CXX14_NOEXCEPT_EQ(find_if(std::declval<int*>(), std::declval<int*>(), std::declval<Unary>()));
  CXX14_NOEXCEPT_EQ(find_if_not(std::declval<int*>(), std::declval<int*>(), std::declval<Unary>()));
  CXX14_NOEXCEPT_EQ(find_end(std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<int*>()));
  CXX14_NOEXCEPT_EQ(find_end(std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<Less>()));
  CXX14_NOEXCEPT_EQ(find_first_of(std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<int*>()));
  CXX14_NOEXCEPT_EQ(find_first_of(std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<Less>()));
  CXX14_NOEXCEPT_EQ(adjacent_find(std::declval<int*>(), std::declval<int*>()));
  CXX14_NOEXCEPT_EQ(adjacent_find(std::declval<int*>(), std::declval<int*>(), std::declval<Less>()));
  CXX14_NOEXCEPT_EQ(count(std::declval<int*>(), std::declval<int*>(), 0));
  CXX14_NOEXCEPT_EQ(count_if(std::declval<int*>(), std::declval<int*>(), std::declval<Unary>()));
  CXX14_NOEXCEPT_EQ(mismatch(std::declval<int*>(), std::declval<int*>(), std::declval<int*>()));
  CXX14_NOEXCEPT_EQ(mismatch(std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<Less>()));
  CXX14_NOEXCEPT_EQ(equal(std::declval<int*>(), std::declval<int*>(), std::declval<int*>()));
  CXX14_NOEXCEPT_EQ(equal(std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<Less>()));
  CXX14_NOEXCEPT_EQ(is_permutation(std::declval<int*>(), std::declval<int*>(), std::declval<int*>()));
  CXX14_NOEXCEPT_EQ(is_permutation(std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<Less>()));
  CXX14_NOEXCEPT_EQ(search(std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<int*>()));
  CXX14_NOEXCEPT_EQ(search(std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<Less>()));
  CXX14_NOEXCEPT_EQ(search_n(std::declval<int*>(), std::declval<int*>(), 3, 0));
  CXX14_NOEXCEPT_EQ(search_n(std::declval<int*>(), std::declval<int*>(), 3, 0, std::declval<Less>()));
}



TEST(AlgorithmCxx14Noexcept, ModifyingCopyMoveFillGenerate)
{
  CXX14_NOEXCEPT_EQ(copy(std::declval<int*>(), std::declval<int*>(), std::declval<int*>()));
  CXX14_NOEXCEPT_EQ(copy_backward(std::declval<int*>(), std::declval<int*>(), std::declval<int*>()));
  CXX14_NOEXCEPT_EQ(copy_if(std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<Unary>()));
  CXX14_NOEXCEPT_EQ(copy_n(std::declval<int*>(), 3, std::declval<int*>()));
  CXX14_NOEXCEPT_EQ(move(std::declval<int*>(), std::declval<int*>(), std::declval<int*>()));
  CXX14_NOEXCEPT_EQ(move_backward(std::declval<int*>(), std::declval<int*>(), std::declval<int*>()));
  CXX14_NOEXCEPT_EQ(swap_ranges(std::declval<int*>(), std::declval<int*>(), std::declval<int*>()));
  CXX14_NOEXCEPT_EQ(transform(std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<Unary>()));
  CXX14_NOEXCEPT_EQ(transform(std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<BinOp>()));
  CXX14_NOEXCEPT_EQ(fill(std::declval<int*>(), std::declval<int*>(), 0));
  CXX14_NOEXCEPT_EQ(fill_n(std::declval<int*>(), 3, 0));
  CXX14_NOEXCEPT_EQ(generate(std::declval<int*>(), std::declval<int*>(), std::declval<Gen>()));
  CXX14_NOEXCEPT_EQ(generate_n(std::declval<int*>(), 3, std::declval<Gen>()));
}



TEST(AlgorithmCxx14Noexcept, RemovalReplaceReverseRotateUniquePartition)
{
  CXX14_NOEXCEPT_EQ(remove(std::declval<int*>(), std::declval<int*>(), 0));
  CXX14_NOEXCEPT_EQ(remove_if(std::declval<int*>(), std::declval<int*>(), std::declval<Unary>()));
  CXX14_NOEXCEPT_EQ(remove_copy(std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), 0));
  CXX14_NOEXCEPT_EQ(remove_copy_if(std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<Unary>()));
  CXX14_NOEXCEPT_EQ(replace(std::declval<int*>(), std::declval<int*>(), 0, 1));
  CXX14_NOEXCEPT_EQ(replace_if(std::declval<int*>(), std::declval<int*>(), std::declval<Unary>(), 1));
  CXX14_NOEXCEPT_EQ(replace_copy(std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), 0, 1));
  CXX14_NOEXCEPT_EQ(replace_copy_if(std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<Unary>(), 1));
  CXX14_NOEXCEPT_EQ(reverse(std::declval<int*>(), std::declval<int*>()));
  CXX14_NOEXCEPT_EQ(reverse_copy(std::declval<int*>(), std::declval<int*>(), std::declval<int*>()));
  CXX14_NOEXCEPT_EQ(rotate(std::declval<int*>(), std::declval<int*>(), std::declval<int*>()));
  CXX14_NOEXCEPT_EQ(rotate_copy(std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<int*>()));
  CXX14_NOEXCEPT_EQ(unique(std::declval<int*>(), std::declval<int*>()));
  CXX14_NOEXCEPT_EQ(unique(std::declval<int*>(), std::declval<int*>(), std::declval<Less>()));
  CXX14_NOEXCEPT_EQ(unique_copy(std::declval<int*>(), std::declval<int*>(), std::declval<int*>()));
  CXX14_NOEXCEPT_EQ(unique_copy(std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<Less>()));
  CXX14_NOEXCEPT_EQ(partition(std::declval<int*>(), std::declval<int*>(), std::declval<Unary>()));
  CXX14_NOEXCEPT_EQ(stable_partition(std::declval<int*>(), std::declval<int*>(), std::declval<Unary>()));
  CXX14_NOEXCEPT_EQ(partition_copy(std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<Unary>()));
  CXX14_NOEXCEPT_EQ(is_partitioned(std::declval<int*>(), std::declval<int*>(), std::declval<Unary>()));
  CXX14_NOEXCEPT_EQ(partition_point(std::declval<int*>(), std::declval<int*>(), std::declval<Unary>()));
}



TEST(AlgorithmCxx14Noexcept, SortingAndSelection)
{
  CXX14_NOEXCEPT_EQ(sort(std::declval<int*>(), std::declval<int*>()));
  CXX14_NOEXCEPT_EQ(sort(std::declval<int*>(), std::declval<int*>(), std::declval<Less>()));
  CXX14_NOEXCEPT_EQ(stable_sort(std::declval<int*>(), std::declval<int*>()));
  CXX14_NOEXCEPT_EQ(stable_sort(std::declval<int*>(), std::declval<int*>(), std::declval<Less>()));
  CXX14_NOEXCEPT_EQ(partial_sort(std::declval<int*>(), std::declval<int*>(), std::declval<int*>()));
  CXX14_NOEXCEPT_EQ(partial_sort(std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<Less>()));
  CXX14_NOEXCEPT_EQ(partial_sort_copy(std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<int*>()));
  CXX14_NOEXCEPT_EQ(partial_sort_copy(std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<Less>()));
  CXX14_NOEXCEPT_EQ(nth_element(std::declval<int*>(), std::declval<int*>(), std::declval<int*>()));
  CXX14_NOEXCEPT_EQ(nth_element(std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<Less>()));
  CXX14_NOEXCEPT_EQ(is_sorted(std::declval<int*>(), std::declval<int*>()));
  CXX14_NOEXCEPT_EQ(is_sorted(std::declval<int*>(), std::declval<int*>(), std::declval<Less>()));
  CXX14_NOEXCEPT_EQ(is_sorted_until(std::declval<int*>(), std::declval<int*>()));
  CXX14_NOEXCEPT_EQ(is_sorted_until(std::declval<int*>(), std::declval<int*>(), std::declval<Less>()));
}



TEST(AlgorithmCxx14Noexcept, BinarySearch)
{
  CXX14_NOEXCEPT_EQ(lower_bound(std::declval<int*>(), std::declval<int*>(), 0));
  CXX14_NOEXCEPT_EQ(lower_bound(std::declval<int*>(), std::declval<int*>(), 0, std::declval<Less>()));
  CXX14_NOEXCEPT_EQ(upper_bound(std::declval<int*>(), std::declval<int*>(), 0));
  CXX14_NOEXCEPT_EQ(upper_bound(std::declval<int*>(), std::declval<int*>(), 0, std::declval<Less>()));
  CXX14_NOEXCEPT_EQ(equal_range(std::declval<int*>(), std::declval<int*>(), 0));
  CXX14_NOEXCEPT_EQ(equal_range(std::declval<int*>(), std::declval<int*>(), 0, std::declval<Less>()));
  CXX14_NOEXCEPT_EQ(binary_search(std::declval<int*>(), std::declval<int*>(), 0));
  CXX14_NOEXCEPT_EQ(binary_search(std::declval<int*>(), std::declval<int*>(), 0, std::declval<Less>()));
}



TEST(AlgorithmCxx14Noexcept, MergeAndSetOperations)
{
  CXX14_NOEXCEPT_EQ(merge(std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<int*>()));
  CXX14_NOEXCEPT_EQ(merge(std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<Less>()));
  CXX14_NOEXCEPT_EQ(inplace_merge(std::declval<int*>(), std::declval<int*>(), std::declval<int*>()));
  CXX14_NOEXCEPT_EQ(inplace_merge(std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<Less>()));
  CXX14_NOEXCEPT_EQ(set_union(std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<int*>()));
  CXX14_NOEXCEPT_EQ(set_union(std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<Less>()));
  CXX14_NOEXCEPT_EQ(set_intersection(std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<int*>()));
  CXX14_NOEXCEPT_EQ(set_intersection(std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<Less>()));
  CXX14_NOEXCEPT_EQ(set_difference(std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<int*>()));
  CXX14_NOEXCEPT_EQ(set_difference(std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<Less>()));
  CXX14_NOEXCEPT_EQ(set_symmetric_difference(std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<int*>()));
  CXX14_NOEXCEPT_EQ(set_symmetric_difference(std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<Less>()));
  CXX14_NOEXCEPT_EQ(includes(std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<int*>()));
  CXX14_NOEXCEPT_EQ(includes(std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<Less>()));
}



TEST(AlgorithmCxx14Noexcept, HeapOperations)
{
  CXX14_NOEXCEPT_EQ(make_heap(std::declval<int*>(), std::declval<int*>()));
  CXX14_NOEXCEPT_EQ(make_heap(std::declval<int*>(), std::declval<int*>(), std::declval<Less>()));
  CXX14_NOEXCEPT_EQ(push_heap(std::declval<int*>(), std::declval<int*>()));
  CXX14_NOEXCEPT_EQ(push_heap(std::declval<int*>(), std::declval<int*>(), std::declval<Less>()));
  CXX14_NOEXCEPT_EQ(pop_heap(std::declval<int*>(), std::declval<int*>()));
  CXX14_NOEXCEPT_EQ(pop_heap(std::declval<int*>(), std::declval<int*>(), std::declval<Less>()));
  CXX14_NOEXCEPT_EQ(sort_heap(std::declval<int*>(), std::declval<int*>()));
  CXX14_NOEXCEPT_EQ(sort_heap(std::declval<int*>(), std::declval<int*>(), std::declval<Less>()));
  CXX14_NOEXCEPT_EQ(is_heap(std::declval<int*>(), std::declval<int*>()));
  CXX14_NOEXCEPT_EQ(is_heap(std::declval<int*>(), std::declval<int*>(), std::declval<Less>()));
  CXX14_NOEXCEPT_EQ(is_heap_until(std::declval<int*>(), std::declval<int*>()));
  CXX14_NOEXCEPT_EQ(is_heap_until(std::declval<int*>(), std::declval<int*>(), std::declval<Less>()));
}



TEST(AlgorithmCxx14Noexcept, MinMaxAndPermutation)
{
  // 两值 min/max/minmax：GCC 6.4 与 N4140 无 noexcept（C++14 为 constexpr）；
  // 宿主 MSVC STL 对 std::min/max/minmax 标了 noexcept（libstdc++ 13 未标）→
  // 只断言本库侧非 noexcept，不与宿主 std 对拍。
  EXPECT_FALSE(noexcept(cxx14::min(std::declval<const int&>(), std::declval<const int&>())));
  EXPECT_FALSE(noexcept(cxx14::min(std::declval<const int&>(), std::declval<const int&>(), std::declval<Less>())));
  EXPECT_FALSE(noexcept(cxx14::max(std::declval<const int&>(), std::declval<const int&>())));
  EXPECT_FALSE(noexcept(cxx14::max(std::declval<const int&>(), std::declval<const int&>(), std::declval<Less>())));
  EXPECT_FALSE(noexcept(cxx14::minmax(std::declval<const int&>(), std::declval<const int&>())));
  EXPECT_FALSE(noexcept(cxx14::minmax(std::declval<const int&>(), std::declval<const int&>(), std::declval<Less>())));
  CXX14_NOEXCEPT_EQ(min_element(std::declval<int*>(), std::declval<int*>()));
  CXX14_NOEXCEPT_EQ(min_element(std::declval<int*>(), std::declval<int*>(), std::declval<Less>()));
  CXX14_NOEXCEPT_EQ(max_element(std::declval<int*>(), std::declval<int*>()));
  CXX14_NOEXCEPT_EQ(max_element(std::declval<int*>(), std::declval<int*>(), std::declval<Less>()));
  CXX14_NOEXCEPT_EQ(minmax_element(std::declval<int*>(), std::declval<int*>()));
  CXX14_NOEXCEPT_EQ(minmax_element(std::declval<int*>(), std::declval<int*>(), std::declval<Less>()));
  CXX14_NOEXCEPT_EQ(lexicographical_compare(std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<int*>()));
  CXX14_NOEXCEPT_EQ(lexicographical_compare(std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<Less>()));
  CXX14_NOEXCEPT_EQ(next_permutation(std::declval<int*>(), std::declval<int*>()));
  CXX14_NOEXCEPT_EQ(next_permutation(std::declval<int*>(), std::declval<int*>(), std::declval<Less>()));
  CXX14_NOEXCEPT_EQ(prev_permutation(std::declval<int*>(), std::declval<int*>()));
  CXX14_NOEXCEPT_EQ(prev_permutation(std::declval<int*>(), std::declval<int*>(), std::declval<Less>()));
}



TEST(AlgorithmCxx14Noexcept, NumericOperations)
{
  CXX14_NOEXCEPT_EQ(accumulate(std::declval<int*>(), std::declval<int*>(), 0));
  CXX14_NOEXCEPT_EQ(accumulate(std::declval<int*>(), std::declval<int*>(), 0, std::declval<BinOp>()));
  CXX14_NOEXCEPT_EQ(inner_product(std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), 0));
  CXX14_NOEXCEPT_EQ(inner_product(std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), 0, std::declval<BinOp>(), std::declval<BinOp>()));
  CXX14_NOEXCEPT_EQ(partial_sum(std::declval<int*>(), std::declval<int*>(), std::declval<int*>()));
  CXX14_NOEXCEPT_EQ(partial_sum(std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<BinOp>()));
  CXX14_NOEXCEPT_EQ(adjacent_difference(std::declval<int*>(), std::declval<int*>(), std::declval<int*>()));
  CXX14_NOEXCEPT_EQ(adjacent_difference(std::declval<int*>(), std::declval<int*>(), std::declval<int*>(), std::declval<BinOp>()));
  CXX14_NOEXCEPT_EQ(iota(std::declval<int*>(), std::declval<int*>(), 0));
}



TEST(AlgorithmCxx14Noexcept, IterSwapAndShuffle)
{
  // 宿主 std::iter_swap(int*,int*) 的 noexcept 存在实现漂移（libc++ 为 true，
  // libstdc++ 为 false）；本库按 GCC 6.4 参照保持非 noexcept，仅断言本库侧。
  EXPECT_FALSE(noexcept(cxx14::iter_swap(std::declval<int*>(), std::declval<int*>())));
  EXPECT_EQ(noexcept(cxx14::shuffle(std::declval<int*>(), std::declval<int*>(),
                                    std::declval<EngineC&>())),
            noexcept(std::shuffle(std::declval<int*>(), std::declval<int*>(),
                                  std::declval<std::minstd_rand&>())));
}

// 代理迭代器路径：cxx14::sort 等对 vector<bool> 的代理引用走 __proxy_sort
// 特化路径（algorithm.hpp 的 __is_proxy_reference 分派）；异常规范必须与
// std::vector<bool> 同名调用一致（均为 false，可抛）。
TEST(AlgorithmCxx14Noexcept, ProxyIteratorPaths)
{
  typedef cxx14::vector<bool>::iterator CIt;
  typedef std::vector<bool>::iterator SIt;
  EXPECT_EQ(noexcept(cxx14::sort(std::declval<CIt>(), std::declval<CIt>())),
            noexcept(std::sort(std::declval<SIt>(), std::declval<SIt>())));
  EXPECT_EQ(noexcept(cxx14::stable_sort(std::declval<CIt>(), std::declval<CIt>())),
            noexcept(std::stable_sort(std::declval<SIt>(), std::declval<SIt>())));
  EXPECT_EQ(noexcept(cxx14::partial_sort(std::declval<CIt>(), std::declval<CIt>(),
                                         std::declval<CIt>())),
            noexcept(std::partial_sort(std::declval<SIt>(), std::declval<SIt>(),
                                       std::declval<SIt>())));
  EXPECT_EQ(noexcept(cxx14::nth_element(std::declval<CIt>(), std::declval<CIt>(),
                                        std::declval<CIt>())),
            noexcept(std::nth_element(std::declval<SIt>(), std::declval<SIt>(),
                                      std::declval<SIt>())));
  EXPECT_EQ(noexcept(cxx14::reverse(std::declval<CIt>(), std::declval<CIt>())),
            noexcept(std::reverse(std::declval<SIt>(), std::declval<SIt>())));
  EXPECT_EQ(noexcept(cxx14::make_heap(std::declval<CIt>(), std::declval<CIt>())),
            noexcept(std::make_heap(std::declval<SIt>(), std::declval<SIt>())));
  // 同上：std::iter_swap 的 noexcept 属宿主 libc++ 漂移，不对拍。
  EXPECT_FALSE(noexcept(cxx14::iter_swap(std::declval<CIt>(), std::declval<CIt>())));
  EXPECT_EQ(noexcept(cxx14::swap_ranges(std::declval<CIt>(), std::declval<CIt>(),
                                        std::declval<CIt>())),
            noexcept(std::swap_ranges(std::declval<SIt>(), std::declval<SIt>(),
                                      std::declval<SIt>())));
}

// 运行时兜底：代理引用路径（__proxy_sort）的排序结果与 std::vector<bool> 一致，
// 且用户比较器抛出的异常可跨 cxx14::sort 传播、不 terminate（与可抛的
// noexcept(expr)==false 声明一致）。
TEST(AlgorithmCxx14ProxyIterators, SortAndThrowPropagation)
{
  cxx14::vector<bool> cv;
  std::vector<bool> sv;
  const bool bits[7] = {true, false, true, true, false, false, true};
  for (int i = 0; i < 7; ++i)
    {
      cv.push_back(bits[i]);
      sv.push_back(bits[i]);
    }
  cxx14::sort(cv.begin(), cv.end());
  std::sort(sv.begin(), sv.end());
  ASSERT_EQ(cv.size(), sv.size());
  for (std::size_t i = 0; i < sv.size(); ++i)
    EXPECT_EQ(cv[i], sv[i]) << "i=" << i;

  cxx14::vector<bool> tv;
  tv.push_back(false);
  tv.push_back(true);
  EXPECT_THROW(cxx14::sort(tv.begin(), tv.end(), ThrowingLess()),
               std::runtime_error);
}
