// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 负向测试（B 类边界，同 neg_functional_transparent_arithmetic_absent：
// GCC 6.4/C++14 提供透明位运算 `bit_and<void>` 等特化；本库 C++98 载体无法
// 诚实模拟，位运算主模板无 `= void` 默认实参 → `cxx14::bit_and<>` 不可用，
// 属契约 #64 登记的 B 边界）。
// NEG-STD: c++14
#include <cxx14/functional/functional.hpp>

int main()
{
  // NEG-EXPECT: (too few template arguments|wrong number of template arguments)
  // NEG-LINE: 透明位运算函数对象 bit_and<> 不提供（主模板无 `= void` 默认实参）
  cxx14::bit_and<> __transparent_bit_and;
  (void)__transparent_bit_and;
  return 0;
}
