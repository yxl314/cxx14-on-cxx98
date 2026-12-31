// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 1.1.11 N1 依据：type_index 无默认构造；宿主 std 同拒。保留；2.0.0 纯 C++98 收敛：纯 C++98 无 thread_local，改以普通局部对象表达「无默认构造」。
// NEG-EXPECT: no matching function for call|no matching constructor|cannot be default-constructed|no default constructor
#include <cxx14/typeindex/typeindex.hpp>

void neg_typeindex_no_default_ctor()
{
  cxx14::type_index value; // NEG-LINE: 载体不改变「无默认构造」契约
  (void)value;
}
