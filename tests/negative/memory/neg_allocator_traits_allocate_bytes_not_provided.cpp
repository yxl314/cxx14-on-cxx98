// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// D 类：C++23 allocator_traits::allocate_bytes/deallocate_bytes/
// allocate_object/construct_at/destroy_at 等新增成员不提供
// （C++14 的 allocator_traits 只有 allocate/deallocate/construct/destroy/
//  max_size/select_on_container_copy_construction。
// NEG-EXPECT: is not a member|has no member|no type named|no member named
// 1.1.11 N1 依据：allocate_bytes/deallocate_bytes/allocate_object/construct_at/destroy_at 是 C++20/23 新增（[allocator.traits.members]），C++14 allocator_traits 无此成员；std C++14 对拍 p09 rc=1；本库 D 类不提供。
#include <cxx14/memory/memory.hpp>

void case_allocate_bytes()
{
  cxx14::allocator<int> a;
  (void)cxx14::allocator_traits<cxx14::allocator<int> >::allocate_bytes(
      a, 4); // NEG-LINE
}
