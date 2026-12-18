// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 负向用例：容器适配器的底层容器成员 c 是 protected（C++14 [stack.defn] /
// [queue.defn]：`protected: Container c;`），外部代码不可直接访问；
// 只允许经 top/front/back/push/pop 等公开接口操作。
#include <cxx14/container/container.hpp>

int main()
{
  cxx14::stack<int> s;
  (void)s.c; // NEG-LINE: 适配器底层容器 protected，外部不可访问
  return 0;
}

// NEG-EXPECT: inaccessible|protected|private|within this context|cannot access
