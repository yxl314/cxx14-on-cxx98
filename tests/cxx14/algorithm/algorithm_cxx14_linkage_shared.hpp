// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// algorithm 1.1.9 声明与链接跨 TU 用例共享声明（本地 helper，仅被
// algorithm_cxx14_linkage_test.cpp 与 algorithm_cxx14_linkage_test_tu2.cpp
// 包含）。
//
// 契约 #55–#92（公开函数模板 / inline 两值极值与数值算法）：
//   * 公开命名空间作用域函数模板均为头文件内 inline 模板，多个 TU 中取同一
//     特化的地址必须得到同一实体（不重复生成强符号、不各自持有内部链接副本）；
//   * min/max/minmax 两值/比较器形态是公开 inline 非模板函数，跨 TU 取地址
//     必须一致（若误写 static 则为不同地址，若漏 inline 则链接期重定义）；
//   * 其它版本（TEST）在第二翻译单元独立调用公开算法并由链接器合并。
// 地址表字段均使用精确函数指针类型；共享头只用公开聚合头，不引用内部名。

#ifndef CXX14_TEST_ALGORITHM_LINKAGE_SHARED_HPP
#define CXX14_TEST_ALGORITHM_LINKAGE_SHARED_HPP 1

#include <cxx14/algorithm/algorithm.hpp>

namespace algorithm_linkage_test
{

// 确定性 shuffle 引擎：gen(n) 返回 [0,n)（B 类载体，契约 #46）；无状态、
// 结果可复现，保证主 TU 与第二 TU 的流水线输出一致。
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

// generate 的生成器：每次调用递增（C++14 generate 按值接收 Generator）。
struct Sequence
{
  int next;
  Sequence() : next(0) {}
  int operator()() { return next++; }
};

// 公开实体地址表：每个字段为对应公开函数的精确函数指针类型。
struct AddressTable
{
  // 排序/选择族（#55/#56/#57/#59）。
  void (*sort_ptr)(int*, int*);
  void (*sort_less_ptr)(int*, int*, Less);
  void (*stable_sort_ptr)(int*, int*);
  void (*partial_sort_ptr)(int*, int*, int*);
  void (*nth_element_ptr)(int*, int*, int*);
  // 二分族（#62–#65）。
  int* (*lower_bound_ptr)(int*, int*, const int&);
  int* (*upper_bound_ptr)(int*, int*, const int&);
  cxx14::pair<int*, int*> (*equal_range_ptr)(int*, int*, const int&);
  bool (*binary_search_ptr)(int*, int*, const int&);
  // 极值族（#79–#84）：min/max/minmax 为公开 inline 非模板函数实例。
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
  // 归并/集合/查找/相等/划分/去重（#15/#19/#48/#50/#51/#66/#67/#68）。
  int* (*merge_ptr)(int*, int*, int*, int*, int*);
  void (*inplace_merge_ptr)(int*, int*, int*);
  int* (*set_union_ptr)(int*, int*, int*, int*, int*);
  int* (*search_ptr)(int*, int*, int*, int*);
  bool (*equal_ptr)(int*, int*, int*);
  int* (*unique_ptr)(int*, int*);
  int* (*partition_ptr)(int*, int*, IsEven);
  int* (*stable_partition_ptr)(int*, int*, IsEven);
  // 拷贝/变换/生成/修改（#4/#21/#28/#30/#32/#42/#43/#44）。
  int* (*copy_ptr)(int*, int*, int*);
  void (*fill_ptr)(int*, int*, const int&);
  int* (*transform_ptr)(int*, int*, int*, Square);
  Counter (*for_each_ptr)(int*, int*, Counter);
  void (*generate_ptr)(int*, int*, Sequence);
  void (*reverse_ptr)(int*, int*);
  int* (*reverse_copy_ptr)(int*, int*, int*);
  int* (*rotate_ptr)(int*, int*, int*);
  // 堆/有序/排列（#60/#61/#73–#78/#86/#87）。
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
  // shuffle 引擎左值载体（#46）。
  void (*shuffle_ptr)(int*, int*, Engine&);
  // numeric（#88–#92）。
  int (*accumulate_ptr)(int*, int*, int);
  int (*inner_product_ptr)(int*, int*, int*, int);
  int* (*partial_sum_ptr)(int*, int*, int*);
  int* (*adjacent_difference_ptr)(int*, int*, int*);
  void (*iota_ptr)(int*, int*, int);
};

// 第二翻译单元导出的公开实体地址表；主 TU 与自身取得的地址逐项比较。
const AddressTable& tu2_addresses();

// 在第二翻译单元中独立执行公开算法流水线：写入 8 个结果并返回校验和。
// 流水线主体在共享头以 inline 函数给出，两 TU 各自实例化全部公开模板，
// 链接器须合并为同一弱符号集合（无多重定义）。
int tu2_pipeline(int (&__output)[8]);

// 共享流水线：只调用 cxx14 公开算法（不引用 detail/内部名）；确定性输入、
// 确定性输出，两 TU 输出数组与校验和必须一致。
inline int run_pipeline(int (&__output)[8])
{
  // 排序/选择 + 极值两值/比较器形态。
  int __a[8] = {7, 2, 9, 4, 2, 8, 1, 5};
  cxx14::sort(__a, __a + 8);
  cxx14::stable_sort(__a, __a + 8, Less());
  cxx14::nth_element(__a, __a + 3, __a + 8);
  __output[0] = __a[3] * 100 + cxx14::min(3, 9) * 10 + cxx14::max(3, 9);

  // 二分族（在有序数组上）。
  int __sorted[8] = {1, 2, 3, 4, 5, 6, 7, 8};
  int* __lb = cxx14::lower_bound(__sorted, __sorted + 8, 4);
  int* __ub = cxx14::upper_bound(__sorted, __sorted + 8, 4);
  cxx14::pair<int*, int*> __er = cxx14::equal_range(__sorted, __sorted + 8, 4);
  bool __bs = cxx14::binary_search(__sorted, __sorted + 8, 8);
  __output[1] = static_cast<int>((__lb - __sorted) * 1000 + (__ub - __sorted) * 100
             + (__er.first - __er.second == 0 ? 10 : 0) + (__bs ? 1 : 0));

  // 极值族：min/max/minmax 比较器形态与元素迭代器（实参用左值，避免临时量
  // 被返回引用悬垂）。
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

  // 归并/集合/查找/相等/去重/划分。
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

  // 拷贝/变换/填充/生成/for_each。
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

  // 反转/旋转/堆/有序/排列。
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

  // shuffle（引擎左值）+ 有序判定（含 until）。
  int __sh[6] = {1, 2, 3, 4, 5, 6};
  Engine __eng;
  cxx14::shuffle(__sh, __sh + 6, __eng);
  int __broken[5] = {1, 3, 2, 4, 5};
  bool __sorted_ok = cxx14::is_sorted(__sorted, __sorted + 8);
  int* __until = cxx14::is_sorted_until(__broken, __broken + 5);
  int* __heap_until = cxx14::is_heap_until(__heap, __heap + 5);
  __output[6] = static_cast<int>(__sh[3] * 1000 + (__sorted_ok ? 100 : 0) * 1
             + (__until - __broken) * 10 + (__heap_until - __heap));

  // numeric 全族。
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

} // namespace algorithm_linkage_test

#endif
