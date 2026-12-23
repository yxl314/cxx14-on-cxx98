// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 1.1.9 B 边界（契约 #47）：`allocator<void>` 按 C++14 [default.allocator] 只提供
// 类型与 rebind，不提供 allocate/address/construct/destroy 成员；GCC 6.4 C++11+ 分支
// 与宿主 std 额外提供 construct/destroy 扩展，本库按标准口径**不**提供。
// 对 allocator<void> 调用 construct 必须编译失败。
// NEG-STD: c++14
// NEG-EXPECT: no member named .construct.|has no member named .construct.|is not a member
#include <cxx14/memory/memory.hpp>

void case_void_allocator_construct()
{
  cxx14::allocator<void> a;
  int *p = 0;
  a.construct(p, 1); // NEG-LINE
}
