// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/variadic/variadic.hpp>

struct NegNineTarget
{
  int v;
  NegNineTarget(int, int, int, int, int, int, int, int, int) : v(0) {}
};

typedef cxx14::typelist<
    int, cxx14::typelist<
             int, cxx14::typelist<
                      int, cxx14::typelist<
                               int, cxx14::typelist<
                                        int, cxx14::typelist<
                                                 int, cxx14::typelist<
                                                          int, cxx14::typelist<
                                                                   int,
                                                                   cxx14::typelist<
                                                                       int> > > > > > > > >
    nine;

int main()
{
// NEG-EXPECT: (incomplete|no member|invalid use|implicit instantiation|no matching)
// NEG-LINE: 9 元类型表的 construct 无特化，必须编译失败
  cxx14::variadic::construct<NegNineTarget, nine>::apply(1, 2, 3, 4, 5, 6, 7,
                                                         8, 9);
  return 0;
}

