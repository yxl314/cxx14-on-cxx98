// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// D 类：C++20 std::uses_allocator_construction_args 不提供
// （uses-allocator 构造实参选择是 C++20 接口；本库只提供 C++14 的
// uses_allocator 特征与 allocator_arg 标签）。
// NEG-EXPECT: is not a member|has not been declared|no member named|no matching
// 1.1.11 N1 依据：uses_allocator_construction_args 是 C++20 新增名（[allocator.uses.construction]），C++14 无此名；std C++14 对拍 p08 rc=1；本库 D 类不提供。
#include <cxx14/memory/memory.hpp>

struct UaType
{
  typedef cxx14::allocator<int> allocator_type;
};

void case_uses_allocator_construction_args()
{
  cxx14::uses_allocator_construction_args<UaType>( // NEG-LINE
      cxx14::allocator<int>());
}
