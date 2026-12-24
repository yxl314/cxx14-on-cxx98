// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
// 1.1.11 N2 依据：B 类边界：`get<T>(tag<tuple>)` 未提供，替代 `get<I>` + move。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

// B 类边界：get<T>(tag<tuple>) 未提供（文档化：用 get<I> + move 表达）
// —— C++14 std 的 get<T>(tuple&&) 形态在本库不存在。
// NEG-EXPECT: no matching function|no type named
#include <cxx14/tuple/tuple.hpp>

void case_get_type_tag()
{
  cxx14::tuple<int> t(1);
  (void)cxx14::get<int>(cxx14::move(t)); // NEG-LINE
}
