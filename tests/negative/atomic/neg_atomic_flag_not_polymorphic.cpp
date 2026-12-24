// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
// 1.1.11 N1 依据：C++14 明确禁止/标准行为；GCC 6.4 与宿主 std（`-std=c++14`）同拒。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

// atomic · 1.1.7 virtual/override/final 审计（无多态类证据，C++14 标准模式）：
// `cxx14::atomic_flag` 公开继承 `CXX14_ATOMIC_FLAG_BASE`，全类无虚函数/虚析构，
// 非多态。C++14 [expr.dynamic.cast]：`dynamic_cast` 源类型必须为多态类型，因此
// 从 `atomic_flag *` 做 `dynamic_cast<void *>` 必须编译失败。
// 不引用任何内部名（CXX14_DETAIL_* / cxx14::detail::）。
// NEG-STD: c++14
// NEG-EXPECT: not polymorphic
#include <cxx14/atomic/atomic.hpp>

void neg_atomic_flag_not_polymorphic()
{
  cxx14::atomic_flag value;
  (void)dynamic_cast<void *>(&value); // NEG-LINE: 源类型 atomic_flag 非多态，须编译失败
}
