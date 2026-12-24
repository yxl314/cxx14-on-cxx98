// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 负向用例（N1：C++14 [alg.nth.element] 要求 RandomAccessIterator；1.1.11 负向修订）：
// nth_element 形参为 _RandomAccessIterator（GCC 6.4 bits/stl_algo.h:4621/4660）；
// 前向迭代器 std::list 必须诚实编译失败，不得静默编译通过。
// 宿主 std 对照：std::nth_element(list.begin(), list.begin(), list.end()) 同样失败。
// NEG-STD: c++14
// NEG-EXPECT: no matching function|no match for .operator-|invalid operands
#include <cxx14/algorithm/algorithm.hpp>
#include <list>

int main()
{
  std::list<int> values(3, 1);
  cxx14::nth_element(values.begin(), values.begin(), values.end()); // NEG-LINE: nth_element 要求随机访问迭代器
  return 0;
}
