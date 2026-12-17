// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 负向用例：list 无 operator[]（C++14 [list] 未提供；随机访问不是链表契约）。
#include <cxx14/container/container.hpp>

int main()
{
  cxx14::list<int> l;
  l.push_back(1);
  (void)l[0]; // NEG-LINE: list 标准无 operator[]
  return 0;
}

// NEG-EXPECT: no match for .operator\[\]|has no member named .operator|invalid types|no matching function|does not provide a subscript operator
