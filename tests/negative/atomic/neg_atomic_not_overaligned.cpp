// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
// 1.1.11 N1 依据：C++14 明确禁止/标准行为；GCC 6.4 与宿主 std（`-std=c++14`）同拒。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。
//
// atomic · 1.1.8 属性审查（对齐上界，C++14 标准模式负向用例）
//
// 契约点：B11（标准原子类型自然对齐 == GCC 6.4 `_S_alignment =
// max(sizeof(T), alignof(T))`，不 over-aligned；over-aligned 用户包装由
// alignas(64) 包装类型自身提供）。语义：8 字节原子 atomic<long long> 的对齐
// 必须是自然/ABI 要求的 8，不得超过 max_align_t（当前 x86-64/i386/MSVC x86
// 上 max_align_t 对齐 >= 8）；若未来为绕开某告警把原子类型加 alignas(16/32/64)
// 抬成 over-aligned，下面的 static_assert 会成立并编译通过（COMPILED），
// 从而暴露对齐/ABI 回归。
// 只 include 公开聚合头；不引 std oracle（测试纯度 R10）；不引用
// CXX14_DETAIL_* 或 cxx14::detail::。
// NEG-STD: c++14
// NEG-EXPECT: static assertion failed|static_assert failed|static_assertion<false>
#include <cxx14/atomic/atomic.hpp>
#include <cxx14/cstddef.hpp>

static_assert(alignof(cxx14::atomic<long long>) > alignof(cxx14::max_align_t), // NEG-LINE: 标准原子类型自然对齐不越过 max_align_t
              "standard atomic types must not be over-aligned beyond max_align_t");
