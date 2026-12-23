// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// type_traits · C++14 负向（契约 A31 / B39）：`integral_constant::value` 的类外
// 定义是只读常量对象（与 GCC 6.4 `integral_constant::value` 同语义），用户代码
// 不得赋值；C++14 标准模式必须给出诊断（负向只要求可观察的编译期拒绝）。
//
// 负向驱动：python3 tools/run_negative_tests.py --repo . --module type_traits

#include <cxx14/type_traits/type_traits.hpp>

// NEG-STD: c++14
// NEG-EXPECT: assignment of read-only|cannot assign to variable|read-only variable
int main()
{
  cxx14::integral_constant<int, 1>::value = 2; // NEG-LINE: 只读静态成员不可赋值
  return 0;
}
