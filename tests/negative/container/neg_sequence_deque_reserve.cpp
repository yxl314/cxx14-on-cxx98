// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 负向用例：deque 无 reserve()（C++14 [deque] 未提供；与参考实现一致）。
#include <cxx14/container/container.hpp>

int main()
{
  cxx14::deque<int> d;
  d.reserve(10); // NEG-LINE: deque 标准无 reserve()
  return 0;
}

// NEG-EXPECT: has no member named .reserve.|no member named .reserve.|no matching function
