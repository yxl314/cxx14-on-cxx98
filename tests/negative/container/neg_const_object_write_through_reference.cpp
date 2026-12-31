// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/container/container.hpp>

int main()
{
  cxx14::vector<int> v(3, 1);
  const cxx14::vector<int> &cv = v;
  cv[0] = 7; // NEG-LINE: const 重载必须返回 const_reference，不得写穿
  return 0;
}

// NEG-EXPECT: read-only|cannot assign|discards qualifiers|assignment of read-only

