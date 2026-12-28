// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#ifndef CXX14_TEST_ALGORITHM_LINKAGE_SHARED_HPP
#define CXX14_TEST_ALGORITHM_LINKAGE_SHARED_HPP 1

#include <cxx14/algorithm/algorithm.hpp>

namespace algorithm_linkage_test
{

struct Engine
{
  unsigned long operator()(unsigned long __n) const
  {
    return __n == 0 ? 0 : ((__n * 7u + 3u) % __n);
  }
};

struct Less
{
  bool operator()(int __a, int __b) const { return __a < __b; }
};

struct Square
{
  int operator()(int __x) const { return __x * __x; }
};

struct IsEven
{
  bool operator()(int __x) const { return (__x & 1) == 0; }
};

struct Counter
{
  int total;
  Counter() : total(0) {}
  void operator()(int __x) { total += __x; }
};

struct Sequence
{
  int next;
  Sequence() : next(0) {}
  int operator()() { return next++; }
};

struct AddressTable
{
  void (*sort_ptr)(int*, int*);
  void (*sort_less_ptr)(int*, int*, Less);
  void (*stable_sort_ptr)(int*, int*);
  void (*partial_sort_ptr)(int*, int*, int*);
  void (*nth_element_ptr)(int*, int*, int*);
  int* (*lower_bound_ptr)(int*, int*, const int&);
  int* (*upper_bound_ptr)(int*, int*, const int&);
  cxx14::pair<int*, int*> (*equal_range_ptr)(int*, int*, const int&);
  bool (*binary_search_ptr)(int*, int*, const int&);
  const int& (*min_ptr)(const int&, const int&);
  const int& (*max_ptr)(const int&, const int&);
  const int& (*min_less_ptr)(const int&, const int&, Less);
  const int& (*max_less_ptr)(const int&, const int&, Less);
  cxx14::pair<const int&, const int&> (*minmax_ptr)(const int&, const int&);
  cxx14::pair<const int&, const int&> (*minmax_less_ptr)(
      const int&, const int&, Less);
  int* (*min_element_ptr)(int*, int*);
  int* (*max_element_ptr)(int*, int*);
  cxx14::pair<int*, int*> (*minmax_element_ptr)(int*, int*);
  int* (*merge_ptr)(int*, int*, int*, int*, int*);
  void (*inplace_merge_ptr)(int*, int*, int*);
  int* (*set_union_ptr)(int*, int*, int*, int*, int*);
  int* (*search_ptr)(int*, int*, int*, int*);
  bool (*equal_ptr)(int*, int*, int*);
  int* (*unique_ptr)(int*, int*);
  int* (*partition_ptr)(int*, int*, IsEven);
  int* (*stable_partition_ptr)(int*, int*, IsEven);
  int* (*copy_ptr)(int*, int*, int*);
  void (*fill_ptr)(int*, int*, const int&);
  int* (*transform_ptr)(int*, int*, int*, Square);
  Counter (*for_each_ptr)(int*, int*, Counter);
  void (*generate_ptr)(int*, int*, Sequence);
  void (*reverse_ptr)(int*, int*);
  int* (*reverse_copy_ptr)(int*, int*, int*);
  int* (*rotate_ptr)(int*, int*, int*);
  void (*make_heap_ptr)(int*, int*);
  void (*push_heap_ptr)(int*, int*);
  void (*pop_heap_ptr)(int*, int*);
  void (*sort_heap_ptr)(int*, int*);
  bool (*is_heap_ptr)(int*, int*);
  int* (*is_heap_until_ptr)(int*, int*);
  bool (*is_sorted_ptr)(int*, int*);
  int* (*is_sorted_until_ptr)(int*, int*);
  bool (*next_permutation_ptr)(int*, int*);
  bool (*prev_permutation_ptr)(int*, int*);
  void (*shuffle_ptr)(int*, int*, Engine&);
  int (*accumulate_ptr)(int*, int*, int);
  int (*inner_product_ptr)(int*, int*, int*, int);
  int* (*partial_sum_ptr)(int*, int*, int*);
  int* (*adjacent_difference_ptr)(int*, int*, int*);
  void (*iota_ptr)(int*, int*, int);
};

const AddressTable& tu2_addresses();

int tu2_pipeline(int (&__output)[8]);

inline int run_pipeline(int (&__output)[8])
{
  int __a[8] = {7, 2, 9, 4, 2, 8, 1, 5};
  cxx14::sort(__a, __a + 8);
  cxx14::stable_sort(__a, __a + 8, Less());
  cxx14::nth_element(__a, __a + 3, __a + 8);
  __output[0] = __a[3] * 100 + cxx14::min(3, 9) * 10 + cxx14::max(3, 9);

  int __sorted[8] = {1, 2, 3, 4, 5, 6, 7, 8};
  int* __lb = cxx14::lower_bound(__sorted, __sorted + 8, 4);
  int* __ub = cxx14::upper_bound(__sorted, __sorted + 8, 4);
  cxx14::pair<int*, int*> __er = cxx14::equal_range(__sorted, __sorted + 8, 4);
  bool __bs = cxx14::binary_search(__sorted, __sorted + 8, 8);
  __output[1] = static_cast<int>((__lb - __sorted) * 1000 + (__ub - __sorted) * 100
             + (__er.first - __er.second == 0 ? 10 : 0) + (__bs ? 1 : 0));

  int __lhs = 9;
  int __rhs = 3;
  const int& __min_ref = cxx14::min(__lhs, __rhs, Less());
  const int& __max_ref = cxx14::max(__lhs, __rhs, Less());
  int __mm_a = 4;
  int __mm_b = 2;
  cxx14::pair<const int&, const int&> __mm =
      cxx14::minmax(__mm_a, __mm_b, Less());
  int* __min_el = cxx14::min_element(__sorted, __sorted + 8);
  int* __max_el = cxx14::max_element(__sorted, __sorted + 8);
  cxx14::pair<int*, int*> __mm_el = cxx14::minmax_element(__sorted, __sorted + 8);
  __output[2] = __min_ref * 10000 + __max_ref * 1000 + __mm.first * 100
             + __mm.second * 10 + (__min_el == __sorted ? 1 : 0)
             + (__max_el == __sorted + 7 ? 1 : 0)
             + (__mm_el.first == __sorted && __mm_el.second == __sorted + 7
                    ? 100000
                    : 0);

  int __left[4] = {1, 3, 5, 7};
  int __right[4] = {2, 4, 6, 8};
  int __merged[8] = {0};
  int* __merged_end = cxx14::merge(__left, __left + 4, __right, __right + 4,
                                   __merged);
  int __half[8] = {2, 5, 6, 9, 1, 3, 4, 8};
  cxx14::inplace_merge(__half, __half + 4, __half + 8);
  int __uni[8] = {0};
  int* __uni_end = cxx14::set_union(__left, __left + 4, __right, __right + 4,
                                    __uni);
  int __needle[2] = {5, 7};
  int* __hit = cxx14::search(__sorted, __sorted + 8, __needle, __needle + 2);
  int __dup[8] = {1, 1, 2, 2, 3, 3, 4, 4};
  int* __dup_end = cxx14::unique(__dup, __dup + 8);
  int __part[6] = {5, 2, 8, 3, 6, 1};
  int* __cut = cxx14::partition(__part, __part + 6, IsEven());
  int __part2[6] = {5, 2, 8, 3, 6, 1};
  int* __cut2 = cxx14::stable_partition(__part2, __part2 + 6, IsEven());
  bool __eq = cxx14::equal(__left, __left + 4, __uni);
  __output[3] = static_cast<int>((__merged_end - __merged) * 100000
             + (__uni_end - __uni) * 10000 + (__hit - __sorted) * 1000
             + (__dup_end - __dup) * 100 + (__cut - __part) * 10
             + (__cut2 - __part2) + (__eq ? 10000000 : 0));

  int __filled[4] = {0};
  cxx14::fill(__filled, __filled + 4, 7);
  int __copied[4] = {0};
  cxx14::copy(__filled, __filled + 4, __copied);
  int __squared[4] = {0};
  cxx14::transform(__copied, __copied + 4, __squared, Square());
  Counter __counter = cxx14::for_each(__squared, __squared + 4, Counter());
  int __gen[4] = {0};
  cxx14::generate(__gen, __gen + 4, Sequence());
  __output[4] = __counter.total * 1000 + __gen[3] * 100 + __squared[3];

  int __rev[4] = {1, 2, 3, 4};
  cxx14::reverse(__rev, __rev + 4);
  int __rev_copy[4] = {0};
  cxx14::reverse_copy(__rev, __rev + 4, __rev_copy);
  int __rot[4] = {1, 2, 3, 4};
  int* __rot_cut = cxx14::rotate(__rot, __rot + 1, __rot + 4);
  int __heap[6] = {5, 1, 4, 2, 3, 0};
  cxx14::make_heap(__heap, __heap + 6);
  bool __heap_ok = cxx14::is_heap(__heap, __heap + 6);
  __heap[5] = 9;
  cxx14::push_heap(__heap, __heap + 6);
  cxx14::pop_heap(__heap, __heap + 6);
  cxx14::sort_heap(__heap, __heap + 5);
  int __perm[3] = {1, 2, 3};
  bool __next = cxx14::next_permutation(__perm, __perm + 3);
  bool __prev = cxx14::prev_permutation(__perm, __perm + 3);
  __output[5] = static_cast<int>(__rev_copy[0] * 10000 + (__rot_cut - __rot) * 1000
             + (__heap_ok ? 100 : 0) + __heap[5]
             + (__next ? 10 : 0) + (__prev ? 1 : 0));

  int __sh[6] = {1, 2, 3, 4, 5, 6};
  Engine __eng;
  cxx14::shuffle(__sh, __sh + 6, __eng);
  int __broken[5] = {1, 3, 2, 4, 5};
  bool __sorted_ok = cxx14::is_sorted(__sorted, __sorted + 8);
  int* __until = cxx14::is_sorted_until(__broken, __broken + 5);
  int* __heap_until = cxx14::is_heap_until(__heap, __heap + 5);
  __output[6] = static_cast<int>(__sh[3] * 1000 + (__sorted_ok ? 100 : 0) * 1
             + (__until - __broken) * 10 + (__heap_until - __heap));

  int __nums[4] = {1, 2, 3, 4};
  int __iota[4] = {0};
  cxx14::iota(__iota, __iota + 4, 10);
  int __acc = cxx14::accumulate(__nums, __nums + 4, 0);
  int __ip = cxx14::inner_product(__nums, __nums + 4, __iota, 0);
  int __ps[4] = {0};
  cxx14::partial_sum(__iota, __iota + 4, __ps);
  int __ad[4] = {0};
  cxx14::adjacent_difference(__nums, __nums + 4, __ad);
  __output[7] = __acc * 10000 + __ip * 100 + __ps[3] * 10 + __ad[3];

  long long __sum = 0;
  for (int __i = 0; __i < 8; ++__i)
    __sum = (__sum * 31 + __output[__i]) % 1000000007LL;
  return static_cast<int>(__sum);
}

}

#endif
