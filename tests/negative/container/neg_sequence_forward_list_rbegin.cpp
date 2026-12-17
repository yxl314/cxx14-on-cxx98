// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 负向用例：forward_list 无 rbegin()/rend()（单向链表标准无反向迭代器；
// 与参考实现一致）。
#include <cxx14/container/container.hpp>

int main()
{
  cxx14::forward_list<int> fl;
  fl.push_front(1);
  (void)fl.rbegin(); // NEG-LINE: forward_list 标准无 rbegin
  return 0;
}

// NEG-EXPECT: has no member named .rbegin.|no member named .rbegin.|no matching function
