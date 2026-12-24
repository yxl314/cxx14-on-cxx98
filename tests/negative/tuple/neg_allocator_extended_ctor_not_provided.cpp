// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
// 1.1.11 N2 依据：C++11 uses_allocator 设施；C++98 不可表达，C 类不提供 allocator_arg 构造。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

// C 类（allocator-extended tuple 构造是 C++11 uses_allocator 设施）：
// allocator_arg 构造必须不存在。
// NEG-EXPECT: no matching function|no member named|cannot convert|no matching constructor
#include <cxx14/memory/memory.hpp>
#include <cxx14/tuple/tuple.hpp>

void case_alloc_ctor()
{
  cxx14::allocator<int> a;
  cxx14::tuple<int> t(cxx14::allocator_arg, a, 1); // NEG-LINE
  (void)t;
}
