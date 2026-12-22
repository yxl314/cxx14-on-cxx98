// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 负向用例（C++14 [class.derived]/1、[dcl.fct.def]/3）：final 类不可作基类。
// 正向测试 `tests/cxx14/cxx14/umbrella_cxx14_override_final_test.cpp` 用 final
// 用户类做正向夹具；本用例锁定 C++14 档 `final` 语义在「派生自 T0 包裹公开多态类
// 的用户 final 类」上同样生效（final 修饰确实进入类型系统）。
// 不引用任何库内部宏/命名空间（测试侧 R14）。
// NEG-STD: c++14
// NEG-EXPECT: cannot derive from .final.|is marked .final.
#include <cxx14/cxx14.hpp>

struct umbrella_neg_final_nested final : cxx14::nested_exception
{
};

struct umbrella_neg_derived_nested : umbrella_neg_final_nested {}; // NEG-LINE: final 类不可再派生
