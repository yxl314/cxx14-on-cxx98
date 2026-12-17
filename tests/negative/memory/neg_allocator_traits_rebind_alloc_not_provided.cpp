// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// C 类（C++14 提供、C++98 不可诚实模拟）：allocator_traits<A>::rebind_alloc<U>
// 在 C++14 是 alias template（N4140 [allocator.traits.types]/9），C++98 无法
// 诚实模拟为“同名类型”；本库不提供该名字，替代公开设施为
// allocator_traits<A>::rebind_traits<U> 与 cxx14::__alloc_rebind<A,U>::type。
// 本用例证明 std 形态确实不可用（诚实失败，而不是悄悄给出错误类型）。
// NEG-EXPECT: does not name a (template )?type|is not a member|has no member|no type named|no member named|too few template-parameter-lists|no template named
#include <cxx14/memory/memory.hpp>

typedef cxx14::allocator_traits<cxx14::allocator<int> >::rebind_alloc<char>
    bad_rebind_alloc; // NEG-LINE
