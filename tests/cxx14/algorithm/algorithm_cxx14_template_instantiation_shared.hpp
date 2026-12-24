// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// algorithm · 1.1.10 模板实例化 2-TU 测试共享声明（非测试 TU，不含 TEST）。
// 主 TU 经 extern template 引用，_tu2 TU 提供显式实例化定义（唯一强符号）；
// 函数指针 typedef 让跨 TU 地址比较保持类型安全（不转 void*）。
#ifndef CXX14_TESTS_ALGORITHM_CXX14_TEMPLATE_INSTANTIATION_SHARED_HPP
#define CXX14_TESTS_ALGORITHM_CXX14_TEMPLATE_INSTANTIATION_SHARED_HPP

namespace algorithm_template_instantiation_test {

struct Descending {
  bool operator()(int lhs, int rhs) const { return lhs > rhs; }
};

struct Square {
  int operator()(int value) const { return value * value; }
};

inline bool ascending(int lhs, int rhs) { return lhs < rhs; }

typedef void (*sort_int_fn)(int*, int*);
typedef void (*sort_int_desc_fn)(int*, int*, Descending);
typedef void (*sort_int_fp_fn)(int*, int*, bool (*)(int, int));
typedef void (*stable_sort_int_fn)(int*, int*);
typedef void (*reverse_int_fn)(int*, int*);
typedef const int& (*min_int_fn)(const int&, const int&);
typedef const int& (*max_int_fn)(const int&, const int&);
typedef int (*accumulate_int_fn)(int*, int*, int);
typedef int* (*transform_square_fn)(int*, int*, int*, Square);

sort_int_fn tu2_sort_int_address();
sort_int_desc_fn tu2_sort_int_desc_address();
sort_int_fp_fn tu2_sort_int_fp_address();
stable_sort_int_fn tu2_stable_sort_int_address();
reverse_int_fn tu2_reverse_int_address();
min_int_fn tu2_min_int_address();
max_int_fn tu2_max_int_address();
accumulate_int_fn tu2_accumulate_int_address();
transform_square_fn tu2_transform_square_address();

}  // namespace algorithm_template_instantiation_test

#endif  // CXX14_TESTS_ALGORITHM_CXX14_TEMPLATE_INSTANTIATION_SHARED_HPP
