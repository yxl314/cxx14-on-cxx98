// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 负向测试（C 类：C++14 透明特化 bit_not<void> 不提供 —— 泛化 operator()
// 需要 decltype/完美转发，C++98 无法诚实模拟；非透明 bit_not<T> 是 A 类，
// 见契约 functional.md #58）。
#include <cxx14/functional/functional.hpp>

int main()
{
  // NEG-EXPECT: (forming reference to void|invalid parameter type|no matching function|not declared|no member|cannot form a reference to 'void')
  // NEG-LINE: 透明特化 cxx14::bit_not<void> 不可实例化（C 类不提供）
  cxx14::bit_not<void> __transparent;
  (void)__transparent;
  return 0;
}
