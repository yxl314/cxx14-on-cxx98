// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// A 类约束（[tuple.helper] 20.4.2.5）：tuple_element<I, tuple> 的 I 越界必须硬错。
// NEG-EXPECT: no type named|static assertion|index_out_of_bounds|incomplete type|implicit instantiation of undefined template
#include <cxx14/tuple/tuple.hpp>

void case_element_oob()
{
  typedef cxx14::tuple<int> T;
  typedef cxx14::tuple_element<3, T>::type bad; // NEG-LINE
  (void)sizeof(bad);
}
