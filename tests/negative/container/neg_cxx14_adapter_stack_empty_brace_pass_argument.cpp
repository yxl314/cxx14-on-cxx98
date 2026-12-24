// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GNU Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 1.1.10 P0 修复负向（A-CONTAINER-1.1.10-004，1.1.9 F2 收口；契约
// container-associative.md §1.3 #43 注记 / §14）：`stack` 三种分配器扩展
// 构造的 `{}` 空花括号越权形态（`stack(alloc, {})`、`stack(seq, alloc, {})`、
// `stack(copy, alloc, {})`）均被拒（C++14 / GCC 6.4 `stl_stack.h:152/157/161` 全拒）。
// NEG-STD: c++14
// NEG-EXPECT: private|no matching function|no matching constructor|calling a private|is private
#include <cxx14/container/container.hpp>

int main()
{
  cxx14::container::allocator<int> __a;
  cxx14::deque<int> __d;
  cxx14::stack<int> __s0(__a, {});          // NEG-LINE: (alloc, {}) 越权
  cxx14::stack<int> __s1(__d, __a, {});     // (seq, alloc, {}) 越权
  cxx14::stack<int> __s2(__s0, __a, {});    // (copy, alloc, {}) 越权
  (void)__s0; (void)__s1; (void)__s2;
  return 0;
}
