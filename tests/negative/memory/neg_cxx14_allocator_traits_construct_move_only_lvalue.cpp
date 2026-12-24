// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 1.1.9 A 约束（契约 #21）：`allocator_traits::construct` 按实参值类别转发；把
// move-only 类型以左值形式传入时按左值语义走拷贝构造，拷贝被删除必须编译失败——
// 不得静默改走移动构造（右值形态另有正向用例
// `tests/cxx14/memory/memory_cxx14_allocator_construct_test.cpp`）。
// 1.1.11 N1 依据：C++14 [allocator.traits.members] construct 以 forward<Args>(args)... 转发；左值 move-only 实参按左值走删除的拷贝构造，ill-formed；std C++14 对拍 p22 rc=1；契约 #21。
// NEG-STD: c++14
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
