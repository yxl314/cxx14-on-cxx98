// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
// 1.1.11 N2 依据：C++17 `[tuple.apply]` 接口；C++14 不要求、C++98 不可表达，D 类不提供。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

// D 类（[tuple.apply] 20.4.2.9 是 C++17 接口；docs/cxx14差分-02-STL.md
// 明确“apply 是 C++17 接口，不提供”）。
// NEG-EXPECT: is not a member|has not been declared|no member named|no matching
#include <cxx14/tuple/tuple.hpp>

void tuple_apply_case()
{
  cxx14::tuple<int> t(1);
  (void)cxx14::apply(&tuple_apply_case, t); // NEG-LINE
}
