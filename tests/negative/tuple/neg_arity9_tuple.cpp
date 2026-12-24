// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
// 1.1.11 N2 依据：B 类边界：C++98 变参模拟上限 0..8 元，9 元 tuple 硬错。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

// B 类边界（docs/cxx14差分-02-STL.md：变参上限 0~8）：9 元 tuple 必须硬错
// （模板形参只有 8 个，超限即编译失败）。
// NEG-EXPECT: wrong number of template arguments|too many template arguments|no type named
#include <cxx14/tuple/tuple.hpp>

typedef cxx14::tuple<int, int, int, int, int, int, int, int, int> bad9; // NEG-LINE
