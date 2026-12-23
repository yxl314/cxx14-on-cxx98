// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GNU Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 1.1.9 P0 负向用例（契约 §1.5 行 43）：`queue(const Sequence&, const Alloc&)`
// 与 `queue(const queue&, const Alloc&)` 各自只接受两个实参；追加的 `0` 不得
// 被旁路 SFINAE 默认实参吸收（C++14 [queue.defn] `_Uses<_Alloc>` 约束）。
// NEG-STD: c++14
// NEG-EXPECT: no matching function|no matching constructor
#include <cxx14/container/container.hpp>
#include <cxx14/memory/memory.hpp>

int main()
{
  cxx14::allocator<int> __a;
  cxx14::deque<int> __s;
  cxx14::queue<int> __q(__s, __a, 0); // NEG-LINE: (seq, alloc, 0)
  cxx14::queue<int> __q2(__q, __a, 0); // 邻近行：copy + alloc + 0
  return 0;
}
