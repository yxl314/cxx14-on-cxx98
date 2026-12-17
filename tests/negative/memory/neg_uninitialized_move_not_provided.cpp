// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// D 类：C++17 std::uninitialized_move 不提供（C++14 只有 copy/copy_n/fill/fill_n）。
// NEG-EXPECT: is not a member|has not been declared|no member named|no matching
#include <cxx14/memory/memory.hpp>

void case_uninitialized_move()
{
  int src[1];
  src[0] = 7;
  int dst[1];
  cxx14::uninitialized_move(src, src + 1, dst); // NEG-LINE
}
