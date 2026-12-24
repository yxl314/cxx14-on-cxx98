// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GNU Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 1.1.10 B 类边界负向用例（契约 container-associative.md #46 注记）：
// `map/multimap::value_compare(_Compare)` 构造按 GCC 6.4 `stl_map.h:114-127`
// 为 protected，只有 `map` 自身（`value_comp()`）可构造；外部直接以比较器
// 构造应被 access control 拒绝。本库不引入 C++17 移除的 `binary_function`
// 基类，但保持同样的 protected 构造面；P0-1 补三个实参/结果别名不改变它。
// NEG-STD: c++14
// NEG-EXPECT: is protected within this context|calling a protected constructor|is protected
#include <cxx14/container/container.hpp>

int main()
{
  cxx14::less<int> __cmp;
  cxx14::map<int, int>::value_compare __vc(__cmp); // NEG-LINE: value_compare 构造受保护
  (void)__vc;
  return 0;
}
