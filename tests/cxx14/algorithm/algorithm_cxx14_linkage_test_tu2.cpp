// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// algorithm 1.1.9 跨 TU 链接 / ODR 用例（第二翻译单元）：
// - 对公开函数模板与 inline 两值极值函数取同一特化/函数地址，与主 TU 比较，
//   验证多个 TU 中地址一致（单一实体，无内部链接副本、无强符号重复定义）；
// - 在第二 TU 独立执行共享流水线，实例化全部公开算法模板并与主 TU 对照。
// 仅包含公开聚合头与本地共享声明；不注册 TEST 用例（由主 TU 的 TEST 调用）。

#include "algorithm_cxx14_linkage_shared.hpp"

#include <cxx14/algorithm/algorithm.hpp>

namespace algorithm_linkage_test
{

const AddressTable& tu2_addresses()
{
  static const AddressTable __table = {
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
  return __table;
}

int tu2_pipeline(int (&__output)[8])
{
  return run_pipeline(__output);
}

} // namespace algorithm_linkage_test
