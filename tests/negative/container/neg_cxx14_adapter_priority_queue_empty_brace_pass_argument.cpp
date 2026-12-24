// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GNU Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 1.1.10 P0 修复负向（A-CONTAINER-1.1.10-004，1.1.9 F2 收口；契约
// container-associative.md §1.3 #43 注记 / §14）：`priority_queue` 分配器
// 扩展构造的 `{}` 越权形态（`(cmp, alloc, {})`、`(cmp, cont, alloc, {})`、
// `(pq, alloc, {})`）均被拒（C++14 / GCC 6.4 `stl_queue.h:570/575/580/605` 全拒）；
// `(alloc, {})` 另经范围构造误匹配/深层迭代器错误拒绝（1.1.9 起即为硬错）。
// NEG-STD: c++14
// NEG-EXPECT: private|no matching function|no matching constructor|calling a private|is private|no type named .iterator_category.
#include <cxx14/container/container.hpp>

int main()
{
  cxx14::container::allocator<int> __a;
  cxx14::vector<int> __v;
  cxx14::priority_queue<int> __q0(cxx14::less<int>(), __a, {});           // NEG-LINE: (cmp, alloc, {}) 越权
  cxx14::priority_queue<int> __q1(cxx14::less<int>(), __v, __a, {});      // (cmp, cont, alloc, {}) 越权
  cxx14::priority_queue<int> __q2(__q0, __a, {});                         // (pq, alloc, {}) 越权
  (void)__q0; (void)__q1; (void)__q2;
  return 0;
}
