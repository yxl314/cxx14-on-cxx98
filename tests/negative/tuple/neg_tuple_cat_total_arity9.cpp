// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
// 1.1.11 N2 依据：B 类边界：`tuple_cat` 结果上限 8 元，8+1=9 无重载。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

// B 类边界：tuple_cat 结果元数上限 8（8 元 + 1 元 = 9 无重载）。
// NEG-EXPECT: no matching function|no type named
#include <cxx14/tuple/tuple.hpp>

void case_cat_arity9()
{
  cxx14::tuple<int, int, int, int, int, int, int, int> a(1, 2, 3, 4, 5, 6, 7,
                                                          8);
  cxx14::tuple<int> b(9);
  (void)cxx14::tuple_cat(a, b); // NEG-LINE
}
