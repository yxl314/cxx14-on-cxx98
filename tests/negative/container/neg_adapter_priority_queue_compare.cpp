// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// C++14 不为 priority_queue 提供比较运算符（不得提供 C++14 没有的接口）。
// NEG-EXPECT: operator==|no match for|invalid operands to binary expression
#include <cxx14/container/container.hpp>

int main()
{
  cxx14::priority_queue<int> a, b;
  return (a == b) ? 1 : 0; // NEG-LINE
}
