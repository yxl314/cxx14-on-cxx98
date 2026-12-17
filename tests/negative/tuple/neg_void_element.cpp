// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// A 类约束：tuple 元素不能是 void（无法存储/构造）。
// NEG-EXPECT: forming reference to void|reference to void|no matching function|no type named|cannot form a reference to
#include <cxx14/tuple/tuple.hpp>

void case_void_element()
{
  cxx14::tuple<void> t; // NEG-LINE
  (void)t;
}
