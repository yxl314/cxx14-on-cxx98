// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 1.1.11 N1 依据：C++14 明确禁止/标准行为；GCC 6.4 与宿主 std（`-std=c++14`）同拒。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

// 的用例将不再命中 NEG-EXPECT，从而暴露「atomic 无多态面」契约回归。
// NEG-EXPECT: not polymorphic
#include <cxx14/atomic/atomic.hpp>

void neg_atomic_int_not_polymorphic()
{
  cxx14::atomic<int> value;
  (void)dynamic_cast<void *>(&value); // NEG-LINE: 源类型 atomic<int> 非多态，须编译失败
}

