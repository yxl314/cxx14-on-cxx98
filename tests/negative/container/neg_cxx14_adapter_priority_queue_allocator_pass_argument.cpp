// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GNU Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// NEG-EXPECT: no matching function|no matching constructor
#include <cxx14/container/container.hpp>
#include <cxx14/memory/memory.hpp>

int main()
{
  cxx14::allocator<int> __a;
  cxx14::deque<int> __s;
  cxx14::less<int> __cmp;
  cxx14::priority_queue<int> __q1(__a, 0); // NEG-LINE: (alloc, 0)
  cxx14::priority_queue<int> __q2(__cmp, __a, 0);
  cxx14::priority_queue<int> __q3(__cmp, __s, __a, 0);
  cxx14::priority_queue<int> __q4(__q3, __a, 0);
  return 0;
}

