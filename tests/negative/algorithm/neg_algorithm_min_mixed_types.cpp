// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// NEG-EXPECT: no matching function|deduced conflicting types|no match for

#include <cxx14/algorithm/algorithm.hpp>

int main()
{
  int __a = 1;
  long __b = 2;
  int __r = cxx14::min(__a, __b); // NEG-LINE: int 与 long 推导冲突
  return __r + static_cast<int>(cxx14::max(__a, __b));
}

