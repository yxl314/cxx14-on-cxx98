// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/variadic/variadic.hpp>

struct NegTwoArgTarget
{
  int v;
  NegTwoArgTarget(int, int) : v(0) {}
};

int main()
{
  typedef CXX14_TYPELIST(int) one;
// NEG-EXPECT: (no matching|no member|invalid|too few|candidate)
// NEG-LINE: 类型表 1 元而 apply 传 2 个实参必须编译失败
  cxx14::variadic::construct<NegTwoArgTarget, one>::apply(1, 2);
  return 0;
}

