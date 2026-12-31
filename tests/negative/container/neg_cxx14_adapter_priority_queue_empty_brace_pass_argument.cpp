// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GNU Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// NEG-EXPECT: private|no matching function|no matching constructor|calling a private|is private|no type named .iterator_category.|expected expression
//   2.0.0 P5 老措辞矩阵：补 Apple clang/libc++（macarm 实测）诊断形态候选。
#include <cxx14/container/container.hpp>

int main()
{
  cxx14::container::allocator<int> __a;
  cxx14::vector<int> __v;
  cxx14::priority_queue<int> __q0(cxx14::less<int>(), __a, {}); // NEG-LINE: (cmp, alloc, {}) 越权
  cxx14::priority_queue<int> __q1(cxx14::less<int>(), __v, __a, {});
  cxx14::priority_queue<int> __q2(__q0, __a, {});
  (void)__q0; (void)__q1; (void)__q2;
  return 0;
}

