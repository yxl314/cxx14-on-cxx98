// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
// 1.1.11 N1 依据：C++14 明确禁止/标准行为；GCC 6.4 与宿主 std（`-std=c++14`）同拒。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

// atomic · 1.1.7 virtual/override/final 审计（final 语言语义，C++14 标准模式）：
// C++14 [class.derived]/1、[dcl.fct.def]/3：final 类不可作基类。含 atomic 成员的
// 用户 final 类在原子类型可用后保持标准 final 语义（atomic 成员不改变类属性），
// 派生必须被 C++14 编译器拒绝。不引用任何内部名（CXX14_DETAIL_* / cxx14::detail::）。
// NEG-STD: c++14
// NEG-EXPECT: cannot derive from .final.|is marked .final.
#include <cxx14/atomic/atomic.hpp>

struct atomic_neg_final_holder final
{
  cxx14::atomic<int> value;
};

struct atomic_neg_final_derived : atomic_neg_final_holder {}; // NEG-LINE: final 类不可作基类
