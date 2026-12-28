// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 1.1.11 N1 依据：C++14 明确禁止/标准行为；GCC 6.4 与宿主 std（`-std=c++14`）同拒。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。
// NEG-EXPECT: static assertion failed|static_assert failed|static_assertion<false>
#include <cxx14/atomic/atomic.hpp>
#include <cxx14/cstddef.hpp>

static_assert(alignof(cxx14::atomic<long long>) > alignof(cxx14::max_align_t), // NEG-LINE: 标准原子类型自然对齐不越过 max_align_t
              "standard atomic types must not be over-aligned beyond max_align_t");

