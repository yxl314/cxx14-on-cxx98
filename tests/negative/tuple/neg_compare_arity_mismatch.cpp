// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
// 1.1.11 N1 依据：C++14 明确禁止/标准行为；GCC 6.4 与宿主 std（`-std=c++14`）同拒，保留并补依据。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

// A 类约束（[tuple.rel]）：比较两个 tuple 要求元素个数相同
// （实现可静态断言或重载不匹配拒绝，语义同）。
// NEG-EXPECT: no match|no matching function|static assertion|ambiguous|not a function template|invalid operands
#include <cxx14/tuple/tuple.hpp>

void case_compare_arity_mismatch()
{
  cxx14::tuple<int, char, int> a(1, 'x', 2);
  cxx14::tuple<int, char, int, int> b(1, 'x', 2, 9);
  (void)(a == b); // NEG-LINE
  (void)(a != b);
  (void)(a < b);
  (void)(a > b);
  (void)(a <= b);
  (void)(a >= b);
}
