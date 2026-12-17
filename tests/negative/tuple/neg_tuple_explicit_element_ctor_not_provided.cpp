// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// B 类边界：C++14 [tuple.cnstr]/8 的转换构造以 is_constructible 为准——元素仅可
// **显式**转换（如 explicit E(int)）时 std 合法；本库 C++98 无条件 explicit，
// 逐元素初始化要求隐式转换 → 该形态硬错（已知差异，需 C++98 不可表达的语义）。
// NEG-EXPECT: no matching function|no known conversion|not a function|no matching constructor
#include <cxx14/tuple/tuple.hpp>

struct ExplicitOnly
{
  int v;
  explicit ExplicitOnly(int __x) : v(__x) {}
};

void case_tuple_explicit_element_ctor()
{
  cxx14::tuple<ExplicitOnly> t(cxx14::make_tuple(1));  // NEG-LINE
  (void)t;
}
