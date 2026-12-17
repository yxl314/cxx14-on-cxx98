// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// A 类约束（[allocator.requirements]）：allocator_traits<A> 要求 A::value_type；
// 缺失时必须硬错，不得静默回退到错误类型。
// NEG-EXPECT: no type named .value_type.|has no member named .value_type.
#include <cxx14/memory/memory.hpp>

struct NoValueTypeAlloc
{
};

typedef cxx14::allocator_traits<NoValueTypeAlloc>::value_type bad_value_type; // NEG-LINE
