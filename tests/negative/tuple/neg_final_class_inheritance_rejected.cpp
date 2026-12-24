// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
// 1.1.11 N1 依据：C++14 明确禁止/标准行为；GCC 6.4 与宿主 std（`-std=c++14`）同拒，保留并补依据。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

// A 类约束（C++14 [class.derived]/1、[dcl.fct.def]/3）：final 类不可作基类。
// 与 tuple 1.1.7 P0 同源——EBO 曾直接继承用户 final 空类导致库头硬错误；
// 本用例锁定 C++14 档 final 语言语义生效，并验证 NEG-STD: c++14 机制。
// 不引用任何内部名（CXX14_DETAIL_* / cxx14::detail::）。
// NEG-STD: c++14
// NEG-EXPECT: cannot derive from .final.|is marked .final.
#include <cxx14/tuple/tuple.hpp>

struct tuple_neg_final_base final {};
struct tuple_neg_final_derived : tuple_neg_final_base {}; // NEG-LINE: final 类不可作基类
