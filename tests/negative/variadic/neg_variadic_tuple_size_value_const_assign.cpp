// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/variadic/variadic.hpp>

int main()
{
  typedef CXX14_TYPELIST(int, char) tl;
// NEG-EXPECT: (assignment of read-only variable|cannot assign to variable|read-only variable is not assignable)
//   （v22：c6/c7 clang 3.4.2 措辞="read-only variable is not assignable"，
//   词序与既有两候选不同；拒绝方向正确，g++ 系全过。）
// NEG-LINE: B8：tuple_size::value 为 const 静态常量，赋值必须编译失败
  cxx14::tuple_size<tl>::value = 1;
  return 0;
}

