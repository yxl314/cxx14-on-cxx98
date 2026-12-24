// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
// 1.1.11 N2 依据：B 类边界：`make_tuple` 上限 8 元，9 实参无重载。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

// B 类边界：make_tuple 上限 8 元（9 个实参无重载）。
// NEG-EXPECT: no matching function|no type named|too many arguments
#include <cxx14/tuple/tuple.hpp>

void case_make_tuple_9()
{
  (void)cxx14::make_tuple(1, 2, 3, 4, 5, 6, 7, 8, 9); // NEG-LINE
}
