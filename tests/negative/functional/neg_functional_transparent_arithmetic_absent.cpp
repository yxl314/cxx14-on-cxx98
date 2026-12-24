// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 负向测试（B 类边界，1.1.6 P1-B-2 / 1.1.10 契约 #64 登记：GCC 6.4 与 C++14
// [arithmetic.operations] 提供透明的 `plus<void>` 等特化；本库 C++98 载体无法
// 用 decltype/完美转发诚实模拟，且算术主模板未声明 `= void` 默认实参 →
// `cxx14::plus<>` 不可用，属已登记 B 边界，不是静默错误结果）。
// NEG-STD: c++14
#include <cxx14/functional/functional.hpp>

int main()
{
  // NEG-EXPECT: (too few template arguments|wrong number of template arguments)
  // NEG-LINE: 透明算术函数对象 plus<> 不提供（主模板无 `= void` 默认实参）
  cxx14::plus<> __transparent_plus;
  (void)__transparent_plus;
  return 0;
}
