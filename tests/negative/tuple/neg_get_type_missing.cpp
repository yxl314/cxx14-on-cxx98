// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// A 类约束（[tuple.elem] 20.4.2.6/4）：get<T> 要求 T 在 tuple 中恰出现一次；
// 缺失类型必须硬错。
// NEG-EXPECT: no matching function|no type named|static assertion|not a function template
#include <cxx14/tuple/tuple.hpp>

void case_get_type_missing()
{
  cxx14::tuple<int, double> t(1, 2.5);
  (void)cxx14::get<char>(t); // NEG-LINE
}
