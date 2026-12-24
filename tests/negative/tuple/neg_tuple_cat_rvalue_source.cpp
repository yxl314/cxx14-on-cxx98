// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
// 1.1.11 N2 依据：B 类边界：C++98 无右值引用，`tuple_cat` 仅接受 const tuple&，右值源硬错。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

// B 类边界（C++98 无右值引用）：tuple_cat 只接受 const tuple<...>&，
// 右值源（std C++14 合法）在本库必须硬错（tag 载体未提供 tuple_cat 重载）。
// NEG-EXPECT: no matching function|cannot bind non-const lvalue reference
#include <cxx14/tuple/tuple.hpp>

void case_cat_rvalue()
{
  cxx14::tuple<int> t(1);
  (void)cxx14::tuple_cat(cxx14::move(t)); // NEG-LINE
}
