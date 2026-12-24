// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GNU Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 1.1.10 P0 修复负向（A-CONTAINER-1.1.10-004，1.1.9 F2 收口；契约
// container-associative.md §1.3 #43 注记 / §14）：`__adaptor_ctor_pass`
// 默认构造私有后，`queue` 三种分配器扩展构造的 `{}` 空花括号越权形态
// （`queue(alloc, {})`、`queue(seq, alloc, {})`、`queue(copy, alloc, {})`）
// 均被拒（C++14 / GCC 6.4 `stl_queue.h:154/159/163` 全拒）。
// 1.1.9 时默认构造 public，`{}` 可值初始化空类，9 种形态仍被接受。
// NEG-STD: c++14
// NEG-EXPECT: private|no matching function|no matching constructor|calling a private|is private
#include <cxx14/container/container.hpp>

int main()
{
  cxx14::container::allocator<int> __a;
  cxx14::deque<int> __d;
  cxx14::queue<int> __q0(__a, {});          // NEG-LINE: (alloc, {}) 越权
  cxx14::queue<int> __q1(__d, __a, {});     // (seq, alloc, {}) 越权
  cxx14::queue<int> __q2(__q0, __a, {});    // (copy, alloc, {}) 越权
  (void)__q0; (void)__q1; (void)__q2;
  return 0;
}
