// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GNU Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 1.1.9 P0 负向用例（契约 §1.5 行 43）：适配器分配器扩展构造的 SFINAE 旁路
// 参数必须是类类型（`__adaptor_ctor_pass`），不能再用 `void* = 0` 吸收调用点
// 多余的 `0`/指针实参。`queue(const Alloc&)` 只有一个实参形态；`queue(alloc, 0)`
// 在 C++14 [queue.defn]（`_Uses<_Alloc>` 默认模板实参）与 GCC 6.4 基线均不可构造。
// NEG-STD: c++14
// NEG-EXPECT: no matching function|no matching constructor
#include <cxx14/container/container.hpp>
#include <cxx14/memory/memory.hpp>

int main()
{
  cxx14::allocator<int> __a;
  cxx14::queue<int> __q(__a, 0); // NEG-LINE: 多余实参 0 必须被拒绝
  (void)__q;
  return 0;
}
