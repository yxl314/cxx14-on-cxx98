// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 1.1.8 对齐边界负向（C++14）：aligned_union 中 over-aligned 实参受 256 桶上限约束
// （契约 B32/B31）。aligned_union<0, OverAligned512>::type 以 alignment_value=512
// 实例化 aligned_storage<..., 512>，超 256 对齐桶 → 编译期拒绝；若未来把 union
// 的对齐静默截断到 256 或改走堆分配，本用例将不再失败、NEG-EXPECT 不命中。
#include <cxx14/type_traits/type_traits.hpp>

struct alignas(512) OverAligned512
{
  long long value;
};

// NEG-STD: c++14
// NEG-EXPECT: incomplete type|no type named .type.|implicit instantiation of undefined template|undefined template
typedef cxx14::aligned_union<0, OverAligned512>::type tt_neg_union_over_256; // NEG-LINE: 512 对齐实参超 256 桶必须拒绝
int main() { return 0; }
