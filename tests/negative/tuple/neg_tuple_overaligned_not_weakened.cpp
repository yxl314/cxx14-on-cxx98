// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
// 1.1.11 N1 依据：C++14 明确禁止/标准行为；GCC 6.4 与宿主 std（`-std=c++14`）同拒，保留并补依据。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

// 1.1.8 对齐审查（tuple:K11）：C++14 下 tuple 对 over-aligned 元素（alignas(32)）
// 必须保留其对齐，不得弱化为普通成员对齐；本负向用例在 tuple<Over32,int> 对齐被
// 弱化（< 32）时以 static_assert 硬错拒绝，锁定库自身布局约束。
// NEG-STD: c++14
// NEG-EXPECT: static assertion failed|static_assert failed|over-aligned
#include <cxx14/tuple/tuple.hpp>

struct alignas(32) Over32
{
  int value;
};

static_assert(!(alignof(cxx14::tuple<Over32, int>) >= 32),
              "over-aligned 元素对齐不得被 tuple 弱化"); // NEG-LINE
