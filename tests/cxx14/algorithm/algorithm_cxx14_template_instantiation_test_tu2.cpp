// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// algorithm · 1.1.10 模板实例化 2-TU 测试（第二 TU：显式实例化定义）
//
// 本 TU 为 9 个公开函数模板特化提供唯一的显式实例化定义，并导出其地址；
// 主 TU（algorithm_cxx14_template_instantiation_test.cpp）用 extern template
// 声明同一组特化，两边地址必须相等，且主 TU 不产生隐式实例化副本。
// 覆盖契约行：algorithm:42/51/55/56/67/79/80/84/88。

#include "algorithm_cxx14_template_instantiation_shared.hpp"

#include <cxx14/algorithm/algorithm.hpp>

// 显式实例化定义：函数模板 inline 且实例化唯一，跨 TU 复用同一实体。
template void cxx14::sort<int*>(int*, int*);
template void cxx14::sort<int*, algorithm_template_instantiation_test::Descending>(
    int*, int*, algorithm_template_instantiation_test::Descending);
template void cxx14::sort<int*, bool (*)(int, int)>(int*, int*, bool (*)(int, int));
template void cxx14::stable_sort<int*>(int*, int*);
template void cxx14::reverse<int*>(int*, int*);
template const int& cxx14::min<int>(const int&, const int&);
template const int& cxx14::max<int>(const int&, const int&);
template int cxx14::accumulate<int*, int>(int*, int*, int);
template int* cxx14::transform<int*, int*, algorithm_template_instantiation_test::Square>(
    int*, int*, int*, algorithm_template_instantiation_test::Square);

namespace algorithm_template_instantiation_test {

sort_int_fn tu2_sort_int_address()
{ return &cxx14::sort<int*>; }

sort_int_desc_fn tu2_sort_int_desc_address()
{ return &cxx14::sort<int*, Descending>; }

sort_int_fp_fn tu2_sort_int_fp_address()
{ return &cxx14::sort<int*, bool (*)(int, int)>; }

stable_sort_int_fn tu2_stable_sort_int_address()
{ return &cxx14::stable_sort<int*>; }

reverse_int_fn tu2_reverse_int_address()
{ return &cxx14::reverse<int*>; }

min_int_fn tu2_min_int_address()
{ return &cxx14::min<int>; }

max_int_fn tu2_max_int_address()
{ return &cxx14::max<int>; }

accumulate_int_fn tu2_accumulate_int_address()
{ return &cxx14::accumulate<int*, int>; }

transform_square_fn tu2_transform_square_address()
{ return &cxx14::transform<int*, int*, Square>; }

}  // namespace algorithm_template_instantiation_test
