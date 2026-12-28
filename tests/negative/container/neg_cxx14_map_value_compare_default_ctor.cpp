// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GNU Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// NEG-EXPECT: no matching function|no matching constructor
#include <cxx14/container/container.hpp>

int main()
{
  cxx14::map<int, int>::value_compare __vc; // NEG-LINE: value_compare 不可默认构造
  (void)__vc;
  return 0;
}

