// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// NEG-EXPECT: no matching function|no match for .operator-|invalid operands
#include <cxx14/algorithm/algorithm.hpp>
#include <list>

int main()
{
  std::list<int> values(3, 1);
  cxx14::nth_element(values.begin(), values.begin(), values.end()); // NEG-LINE: nth_element 要求随机访问迭代器
  return 0;
}

