// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// A 类约束（[default.allocator]）：allocator<void> 特化只提供类型与 rebind，
// 不提供 allocate/address/construct/destroy 等成员；对 allocator<void> 调用
// allocate 必须编译失败。
// NEG-EXPECT: no member named|has no member|is not a member
// 1.1.11 N1 依据：C++14 [default.allocator] 的 allocator<void> 特化只含 pointer/const_pointer/value_type/rebind，无 allocate/deallocate 成员；std C++14 对拍 p10 rc=1；契约 #9。
#include <cxx14/memory/memory.hpp>

void case_void_allocator_allocate()
{
  cxx14::allocator<void> a;
  (void)a.allocate(1); // NEG-LINE
}
