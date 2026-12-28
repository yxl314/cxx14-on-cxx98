// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// NEG-EXPECT: use of deleted function|call to deleted constructor|deleted function
#include <cxx14/memory/memory.hpp>

struct move_only
{
  int v;
  move_only() : v(0) { }
  explicit move_only(int x) : v(x) { }
  move_only(const move_only &) = delete;
  move_only &operator=(const move_only &) = delete;
  move_only(move_only &&o) noexcept : v(o.v) { o.v = -1; }
  move_only &operator=(move_only &&o) noexcept
  {
    v = o.v;
    o.v = -1;
    return *this;
  }
};

void case_move_only_lvalue()
{
  cxx14::allocator<move_only> a;
  move_only *p = a.allocate(1);
  move_only x(5);
  cxx14::allocator_traits<cxx14::allocator<move_only> >::construct(a, p, x); // NEG-LINE
}

