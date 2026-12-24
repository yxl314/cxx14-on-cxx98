// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
// 1.1.11 N1 依据：C++14 明确禁止/标准行为；GCC 6.4 与宿主 std（`-std=c++14`）同拒。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。
//
// atomic · 1.1.8 属性审查（对齐下界 / i386 8 字节原子 ABI，C++14 负向用例）
//
// 契约点：B11（标准原子类型对齐 == GCC 6.4 `_S_alignment =
// max(sizeof(T), alignof(T))`；即 atomic<long long> 在所有 ABI 上都按 8 对齐，
// i386 上由 CXX14_ATOMIC_BASE 的 alignas(sizeof(T)) 载体抬到 8，覆盖
// 1.1.6 对 8 字节原子 load 的未对齐修复）。语义：若未来去掉该对齐载体
// （i386 上 long long 自然对齐仅 4 → atomic<long long> 对齐退化为 4），下面的
// static_assert 会成立并编译通过（COMPILED），从而暴露 1.1.6/B11 回归。
// 只 include 公开聚合头；不引 std oracle（测试纯度 R10）；不引用
// CXX14_DETAIL_* 或 cxx14::detail::。
// NEG-STD: c++14
// NEG-EXPECT: static assertion failed|static_assert failed|static_assertion<false>
#include <cxx14/atomic/atomic.hpp>

static_assert(alignof(cxx14::atomic<long long>) < (sizeof(long long) > alignof(long long) ? sizeof(long long) : alignof(long long)), // NEG-LINE: 原子对齐不得弱于 GCC 6.4 _S_alignment
              "atomic<long long> alignment must satisfy GCC 6.4 _S_alignment = max(sizeof, alignof)");
