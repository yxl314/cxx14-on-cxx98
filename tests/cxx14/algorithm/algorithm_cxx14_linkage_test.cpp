// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include "algorithm_cxx14_linkage_shared.hpp"

#include <cxx14/algorithm/algorithm.hpp>

#include <gtest/gtest.h>

#include <type_traits>

namespace
{

using algorithm_linkage_test::AddressTable;
using algorithm_linkage_test::Engine;
using algorithm_linkage_test::IsEven;
using algorithm_linkage_test::Less;
using algorithm_linkage_test::Sequence;
using algorithm_linkage_test::Square;
using algorithm_linkage_test::Counter;

static_assert(std::is_same<decltype(&cxx14::sort<int*>),
                           void (*)(int*, int*)>::value,
              "sort 的公开类型");
static_assert(std::is_same<decltype(&cxx14::sort<int*, Less>),
                           void (*)(int*, int*, Less)>::value,
              "sort(comp) 的公开类型");
static_assert(std::is_same<decltype(&cxx14::stable_sort<int*>),
                           void (*)(int*, int*)>::value,
              "stable_sort 的公开类型");
static_assert(std::is_same<decltype(&cxx14::partial_sort<int*>),
                           void (*)(int*, int*, int*)>::value,
              "partial_sort 的公开类型");
static_assert(std::is_same<decltype(&cxx14::nth_element<int*>),
                           void (*)(int*, int*, int*)>::value,
              "nth_element 的公开类型");
static_assert(std::is_same<decltype(&cxx14::min<int>),
                           const int& (*)(const int&, const int&)>::value,
              "min 两值重载的公开函数指针类型");
static_assert(std::is_same<decltype(&cxx14::max<int>),
                           const int& (*)(const int&, const int&)>::value,
              "max 两值重载的公开函数指针类型");
static_assert(std::is_same<decltype(&cxx14::minmax<int>),
                           cxx14::pair<const int&, const int&> (*)(
                               const int&, const int&)>::value,
              "minmax 两值重载的公开函数指针类型");
static_assert(std::is_same<decltype(&cxx14::minmax<int, Less>),
                           cxx14::pair<const int&, const int&> (*)(
                               const int&, const int&, Less)>::value,
              "minmax(comp) 的公开函数指针类型");
static_assert(std::is_same<decltype(&cxx14::min_element<int*>),
                           int* (*)(int*, int*)>::value,
              "min_element 的公开类型");
static_assert(std::is_same<decltype(&cxx14::max_element<int*>),
                           int* (*)(int*, int*)>::value,
              "max_element 的公开类型");
static_assert(std::is_same<decltype(&cxx14::minmax_element<int*>),
                           cxx14::pair<int*, int*> (*)(int*, int*)>::value,
              "minmax_element 的公开类型");
static_assert(std::is_same<decltype(&cxx14::accumulate<int*, int>),
                           int (*)(int*, int*, int)>::value,
              "accumulate 的公开类型");
static_assert(std::is_same<decltype(&cxx14::inner_product<int*, int*, int>),
                           int (*)(int*, int*, int*, int)>::value,
              "inner_product 的公开类型");
static_assert(std::is_same<decltype(&cxx14::partial_sum<int*, int*>),
                           int* (*)(int*, int*, int*)>::value,
              "partial_sum 的公开类型");
static_assert(std::is_same<decltype(&cxx14::adjacent_difference<int*, int*>),
                           int* (*)(int*, int*, int*)>::value,
              "adjacent_difference 的公开类型");
static_assert(std::is_same<decltype(&cxx14::iota<int*, int>),
                           void (*)(int*, int*, int)>::value,
              "iota 的公开类型");
static_assert(std::is_same<decltype(&cxx14::shuffle<int*, Engine>),
                           void (*)(int*, int*, Engine&)>::value,
              "shuffle 的公开类型（引擎左值引用）");
static_assert(std::is_same<decltype(&cxx14::reverse<int*>),
                           void (*)(int*, int*)>::value,
              "reverse 的公开类型");
static_assert(std::is_same<decltype(&cxx14::reverse_copy<int*, int*>),
                           int* (*)(int*, int*, int*)>::value,
              "reverse_copy 的公开类型");
static_assert(std::is_same<decltype(&cxx14::rotate<int*>),
                           int* (*)(int*, int*, int*)>::value,
              "rotate 的公开类型");
static_assert(std::is_same<decltype(&cxx14::merge<int*, int*, int*>),
                           int* (*)(int*, int*, int*, int*, int*)>::value,
              "merge 的公开类型");
static_assert(std::is_same<decltype(&cxx14::inplace_merge<int*>),
                           void (*)(int*, int*, int*)>::value,
              "inplace_merge 的公开类型");
static_assert(std::is_same<decltype(&cxx14::set_union<int*, int*, int*>),
                           int* (*)(int*, int*, int*, int*, int*)>::value,
              "set_union 的公开类型");
static_assert(std::is_same<decltype(&cxx14::make_heap<int*>),
                           void (*)(int*, int*)>::value,
              "make_heap 的公开类型");
static_assert(std::is_same<decltype(&cxx14::push_heap<int*>),
                           void (*)(int*, int*)>::value,
              "push_heap 的公开类型");
static_assert(std::is_same<decltype(&cxx14::pop_heap<int*>),
                           void (*)(int*, int*)>::value,
              "pop_heap 的公开类型");
static_assert(std::is_same<decltype(&cxx14::sort_heap<int*>),
                           void (*)(int*, int*)>::value,
              "sort_heap 的公开类型");
static_assert(std::is_same<decltype(&cxx14::is_heap<int*>),
                           bool (*)(int*, int*)>::value,
              "is_heap 的公开类型");
static_assert(std::is_same<decltype(&cxx14::is_heap_until<int*>),
                           int* (*)(int*, int*)>::value,
              "is_heap_until 的公开类型");
static_assert(std::is_same<decltype(&cxx14::is_sorted<int*>),
                           bool (*)(int*, int*)>::value,
              "is_sorted 的公开类型");
static_assert(std::is_same<decltype(&cxx14::is_sorted_until<int*>),
                           int* (*)(int*, int*)>::value,
              "is_sorted_until 的公开类型");
static_assert(std::is_same<decltype(&cxx14::next_permutation<int*>),
                           bool (*)(int*, int*)>::value,
              "next_permutation 的公开类型");
static_assert(std::is_same<decltype(&cxx14::prev_permutation<int*>),
                           bool (*)(int*, int*)>::value,
              "prev_permutation 的公开类型");
static_assert(std::is_same<decltype(&cxx14::lower_bound<int*, int>),
                           int* (*)(int*, int*, const int&)>::value,
              "lower_bound 的公开类型");
static_assert(std::is_same<decltype(&cxx14::upper_bound<int*, int>),
                           int* (*)(int*, int*, const int&)>::value,
              "upper_bound 的公开类型");
static_assert(std::is_same<decltype(&cxx14::equal_range<int*, int>),
                           cxx14::pair<int*, int*> (*)(int*, int*,
                                                       const int&)>::value,
              "equal_range 的公开类型");
static_assert(std::is_same<decltype(&cxx14::binary_search<int*, int>),
                           bool (*)(int*, int*, const int&)>::value,
              "binary_search 的公开类型");
static_assert(std::is_same<decltype(&cxx14::search<int*, int*>),
                           int* (*)(int*, int*, int*, int*)>::value,
              "search 的公开类型");
static_assert(std::is_same<decltype(&cxx14::unique<int*>),
                           int* (*)(int*, int*)>::value,
              "unique 的公开类型");
static_assert(std::is_same<decltype(&cxx14::partition<int*, IsEven>),
                           int* (*)(int*, int*, IsEven)>::value,
              "partition 的公开类型");
static_assert(std::is_same<decltype(&cxx14::stable_partition<int*, IsEven>),
                           int* (*)(int*, int*, IsEven)>::value,
              "stable_partition 的公开类型");
static_assert(std::is_same<decltype(&cxx14::for_each<int*, Counter>),
                           Counter (*)(int*, int*, Counter)>::value,
              "for_each 的公开类型");
static_assert(std::is_same<decltype(&cxx14::copy<int*, int*>),
                           int* (*)(int*, int*, int*)>::value,
              "copy 的公开类型");
static_assert(std::is_same<decltype(&cxx14::transform<int*, int*, Square>),
                           int* (*)(int*, int*, int*, Square)>::value,
              "transform 的公开类型");
static_assert(std::is_same<decltype(&cxx14::fill<int*, int>),
                           void (*)(int*, int*, const int&)>::value,
              "fill 的公开类型");

AddressTable main_addresses()
{
  AddressTable __t = {
      &cxx14::sort<int*>,
      &cxx14::sort<int*, Less>,
      &cxx14::stable_sort<int*>,
      &cxx14::partial_sort<int*>,
      &cxx14::nth_element<int*>,
      &cxx14::lower_bound<int*, int>,
      &cxx14::upper_bound<int*, int>,
      &cxx14::equal_range<int*, int>,
      &cxx14::binary_search<int*, int>,
      &cxx14::min<int>,
      &cxx14::max<int>,
      &cxx14::min<int, Less>,
      &cxx14::max<int, Less>,
      &cxx14::minmax<int>,
      &cxx14::minmax<int, Less>,
      &cxx14::min_element<int*>,
      &cxx14::max_element<int*>,
      &cxx14::minmax_element<int*>,
      &cxx14::merge<int*, int*, int*>,
      &cxx14::inplace_merge<int*>,
      &cxx14::set_union<int*, int*, int*>,
      &cxx14::search<int*, int*>,
      &cxx14::equal<int*, int*>,
      &cxx14::unique<int*>,
      &cxx14::partition<int*, IsEven>,
      &cxx14::stable_partition<int*, IsEven>,
      &cxx14::copy<int*, int*>,
      &cxx14::fill<int*, int>,
      &cxx14::transform<int*, int*, Square>,
      &cxx14::for_each<int*, Counter>,
      &cxx14::generate<int*, Sequence>,
      &cxx14::reverse<int*>,
      &cxx14::reverse_copy<int*, int*>,
      &cxx14::rotate<int*>,
      &cxx14::make_heap<int*>,
      &cxx14::push_heap<int*>,
      &cxx14::pop_heap<int*>,
      &cxx14::sort_heap<int*>,
      &cxx14::is_heap<int*>,
      &cxx14::is_heap_until<int*>,
      &cxx14::is_sorted<int*>,
      &cxx14::is_sorted_until<int*>,
      &cxx14::next_permutation<int*>,
      &cxx14::prev_permutation<int*>,
      &cxx14::shuffle<int*, Engine>,
      &cxx14::accumulate<int*, int>,
      &cxx14::inner_product<int*, int*, int>,
      &cxx14::partial_sum<int*, int*>,
      &cxx14::adjacent_difference<int*, int*>,
      &cxx14::iota<int*, int>,
  };
  return __t;
}

template <typename _Fn>
void expect_same(_Fn __a, _Fn __b, const char* __field)
{
  EXPECT_TRUE(__a == __b) << "跨 TU 地址不一致：" << __field;
}

void expect_same_table(const AddressTable& __a, const AddressTable& __b)
{
  expect_same(__a.sort_ptr, __b.sort_ptr, "sort");
  expect_same(__a.sort_less_ptr, __b.sort_less_ptr, "sort(comp)");
  expect_same(__a.stable_sort_ptr, __b.stable_sort_ptr, "stable_sort");
  expect_same(__a.partial_sort_ptr, __b.partial_sort_ptr, "partial_sort");
  expect_same(__a.nth_element_ptr, __b.nth_element_ptr, "nth_element");
  expect_same(__a.lower_bound_ptr, __b.lower_bound_ptr, "lower_bound");
  expect_same(__a.upper_bound_ptr, __b.upper_bound_ptr, "upper_bound");
  expect_same(__a.equal_range_ptr, __b.equal_range_ptr, "equal_range");
  expect_same(__a.binary_search_ptr, __b.binary_search_ptr, "binary_search");
  expect_same(__a.min_ptr, __b.min_ptr, "min");
  expect_same(__a.max_ptr, __b.max_ptr, "max");
  expect_same(__a.min_less_ptr, __b.min_less_ptr, "min(comp)");
  expect_same(__a.max_less_ptr, __b.max_less_ptr, "max(comp)");
  expect_same(__a.minmax_ptr, __b.minmax_ptr, "minmax");
  expect_same(__a.minmax_less_ptr, __b.minmax_less_ptr, "minmax(comp)");
  expect_same(__a.min_element_ptr, __b.min_element_ptr, "min_element");
  expect_same(__a.max_element_ptr, __b.max_element_ptr, "max_element");
  expect_same(__a.minmax_element_ptr, __b.minmax_element_ptr,
              "minmax_element");
  expect_same(__a.merge_ptr, __b.merge_ptr, "merge");
  expect_same(__a.inplace_merge_ptr, __b.inplace_merge_ptr, "inplace_merge");
  expect_same(__a.set_union_ptr, __b.set_union_ptr, "set_union");
  expect_same(__a.search_ptr, __b.search_ptr, "search");
  expect_same(__a.equal_ptr, __b.equal_ptr, "equal");
  expect_same(__a.unique_ptr, __b.unique_ptr, "unique");
  expect_same(__a.partition_ptr, __b.partition_ptr, "partition");
  expect_same(__a.stable_partition_ptr, __b.stable_partition_ptr,
              "stable_partition");
  expect_same(__a.copy_ptr, __b.copy_ptr, "copy");
  expect_same(__a.fill_ptr, __b.fill_ptr, "fill");
  expect_same(__a.transform_ptr, __b.transform_ptr, "transform");
  expect_same(__a.for_each_ptr, __b.for_each_ptr, "for_each");
  expect_same(__a.generate_ptr, __b.generate_ptr, "generate");
  expect_same(__a.reverse_ptr, __b.reverse_ptr, "reverse");
  expect_same(__a.reverse_copy_ptr, __b.reverse_copy_ptr, "reverse_copy");
  expect_same(__a.rotate_ptr, __b.rotate_ptr, "rotate");
  expect_same(__a.make_heap_ptr, __b.make_heap_ptr, "make_heap");
  expect_same(__a.push_heap_ptr, __b.push_heap_ptr, "push_heap");
  expect_same(__a.pop_heap_ptr, __b.pop_heap_ptr, "pop_heap");
  expect_same(__a.sort_heap_ptr, __b.sort_heap_ptr, "sort_heap");
  expect_same(__a.is_heap_ptr, __b.is_heap_ptr, "is_heap");
  expect_same(__a.is_heap_until_ptr, __b.is_heap_until_ptr, "is_heap_until");
  expect_same(__a.is_sorted_ptr, __b.is_sorted_ptr, "is_sorted");
  expect_same(__a.is_sorted_until_ptr, __b.is_sorted_until_ptr,
              "is_sorted_until");
  expect_same(__a.next_permutation_ptr, __b.next_permutation_ptr,
              "next_permutation");
  expect_same(__a.prev_permutation_ptr, __b.prev_permutation_ptr,
              "prev_permutation");
  expect_same(__a.shuffle_ptr, __b.shuffle_ptr, "shuffle");
  expect_same(__a.accumulate_ptr, __b.accumulate_ptr, "accumulate");
  expect_same(__a.inner_product_ptr, __b.inner_product_ptr, "inner_product");
  expect_same(__a.partial_sum_ptr, __b.partial_sum_ptr, "partial_sum");
  expect_same(__a.adjacent_difference_ptr, __b.adjacent_difference_ptr,
              "adjacent_difference");
  expect_same(__a.iota_ptr, __b.iota_ptr, "iota");
}

TEST(AlgorithmLinkageCxx14, PublicFunctionAddressesMatchAcrossTranslationUnits)
{
  const AddressTable __mine = main_addresses();
  const AddressTable& __other = algorithm_linkage_test::tu2_addresses();
  expect_same_table(__mine, __other);
  expect_same_table(algorithm_linkage_test::tu2_addresses(),
                    algorithm_linkage_test::tu2_addresses());
}

TEST(AlgorithmLinkageCxx14, PipelineResultsMatchAcrossTranslationUnits)
{
  int __main_out[8] = {0};
  int __tu2_out[8] = {0};
  const int __main_sum = algorithm_linkage_test::run_pipeline(__main_out);
  const int __tu2_sum = algorithm_linkage_test::tu2_pipeline(__tu2_out);
  EXPECT_EQ(__main_sum, __tu2_sum);
  for (int __i = 0; __i < 8; ++__i)
    EXPECT_EQ(__main_out[__i], __tu2_out[__i]) << "流水线输出槽 " << __i;
  int __again[8] = {0};
  EXPECT_EQ(algorithm_linkage_test::run_pipeline(__again), __main_sum);
  for (int __i = 0; __i < 8; ++__i)
    EXPECT_EQ(__again[__i], __main_out[__i]);
}

TEST(AlgorithmLinkageCxx14, DirectCallsAgreeWithSecondTranslationUnit)
{
  int __a[6] = {5, 1, 4, 2, 6, 3};
  cxx14::sort(__a, __a + 6);
  EXPECT_EQ(1, __a[0]);
  EXPECT_EQ(6, __a[5]);

  int __vals[5] = {4, 1, 5, 2, 3};
  EXPECT_EQ(&__vals[1], &cxx14::min(__vals[0], __vals[1]));
  EXPECT_EQ(&__vals[0], &cxx14::max(__vals[0], __vals[1]));
  cxx14::pair<const int&, const int&> __mm =
      cxx14::minmax(__vals[0], __vals[1]);
  EXPECT_EQ(&__vals[1], &__mm.first);
  EXPECT_EQ(&__vals[0], &__mm.second);

  int __nums[4] = {1, 2, 3, 4};
  EXPECT_EQ(20, cxx14::accumulate(__nums, __nums + 4, 10));
  int __output[4] = {0};
  cxx14::iota(__output, __output + 4, 7);
  EXPECT_EQ(7, __output[0]);
  EXPECT_EQ(10, __output[3]);

  int __tu2_out[8] = {0};
  int __main_out[8] = {0};
  const int __tu2_sum = algorithm_linkage_test::tu2_pipeline(__tu2_out);
  const int __main_sum = algorithm_linkage_test::run_pipeline(__main_out);
  EXPECT_EQ(__main_sum, __tu2_sum);
}

}
