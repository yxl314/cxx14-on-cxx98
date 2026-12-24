// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
// 1.1.11 N2 依据：B 类边界：C++98 无右值引用，`forward_as_tuple` 形参为 `T&`，右值实参硬错。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

// B 类边界（C++98 无右值引用）：forward_as_tuple 的形参是 T&，
// 右值实参（std C++14 合法：tuple<int&&>）在本库必须硬错。
// NEG-EXPECT: cannot bind non-const lvalue reference|no matching function
#include <cxx14/tuple/tuple.hpp>

void case_fwd_rvalue()
{
  (void)cxx14::forward_as_tuple(1); // NEG-LINE
}
