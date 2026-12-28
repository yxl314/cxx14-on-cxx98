// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 1.1.11 N2 依据：B2 边界：`pair<T1,T2>` 自然对齐 == max(元素对齐)，1..256 over-aligned 存储边界；C++14 合法但本库不支持的 B 类边界，保留并写替代。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。
// NEG-EXPECT: static assertion failed|static_assert failed|static_assertion<false>
#include <cxx14/utility/utility.hpp>

struct over_aligned_probe {
  int value;
};
struct alignas(32) aligned_probe_32 {
  int value;
};

static_assert(alignof(cxx14::pair<int, int>) > alignof(aligned_probe_32), // NEG-LINE: 自然对齐远小于 32，本断言必失败
              "pair<int,int> must not be over-aligned: natural element alignment only");

