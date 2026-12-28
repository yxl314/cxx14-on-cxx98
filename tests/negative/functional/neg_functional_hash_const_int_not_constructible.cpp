// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/functional/functional.hpp>

int main()
{
// NEG-EXPECT: (deleted|no matching function|no match for|no matching constructor|implicitly-deleted)|must explicitly initialize
//   2.0.0 P5 老措辞矩阵：补 Apple clang/libc++（macarm 实测）诊断形态候选。
// NEG-LINE: hash<const int> 不得启用（非 cv 显式特化才提供整型哈希）
  cxx14::hash<const int> __h;
  return static_cast<int>(__h(1));
}

