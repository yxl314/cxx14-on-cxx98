// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// NEG-EXPECT: could not convert|cannot convert|no matching constructor|no matching function|cannot be initialized with an initializer list
//   2.0.0 P5 老措辞矩阵：补 Apple clang/libc++（macarm 实测）诊断形态候选。
#include <cxx14/typeindex/typeindex.hpp>

#include <typeinfo>

void neg_typeindex_brace_init_from_pointer()
{
  cxx14::type_index value = { &typeid(int) }; // NEG-LINE: 指针不能花括号初始化 type_index
  (void)value;
}

