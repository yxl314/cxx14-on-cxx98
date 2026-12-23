// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GNU Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 1.1.9 P0 负向用例（契约 §1.5 行 43）：priority_queue 的四个分配器扩展构造
// 形态（`(alloc)`、`(cmp, alloc)`、`(cmp, seq, alloc)`、`(pq, alloc)`）各只接受
// 其形参表列出的实参；末尾追加 `0` 不得被旁路 SFINAE 参数吸收。C++14
// [priority.queue] `_Uses<_Alloc>` 约束与 GCC 6.4 基线均拒绝这些调用。
// NEG-STD: c++14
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
