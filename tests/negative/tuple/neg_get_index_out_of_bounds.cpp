// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
// 1.1.11 N1 依据：C++14 明确禁止/标准行为；GCC 6.4 与宿主 std（`-std=c++14`）同拒，保留并补依据。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

// A 类约束（[tuple.elem] 20.4.2.6 / [tuple.helper]）：get<I> 的 I 必须 < tuple_size，
// 越界必须硬错（SFINAE 友好/诊断属实现质量）。
// NEG-EXPECT: no matching function|static assertion|index_out_of_bounds|not a function template|implicit instantiation of undefined template
#include <cxx14/tuple/tuple.hpp>

void case_get_oob()
{
  cxx14::tuple<int, int> t(1, 2);
  (void)cxx14::get<3>(t); // NEG-LINE
}
