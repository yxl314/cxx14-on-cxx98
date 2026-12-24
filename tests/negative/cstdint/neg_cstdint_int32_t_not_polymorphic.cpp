// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// cstdint · 1.1.7 virtual/override/final 审计（无多态类证据，C++14 标准模式）：
// `cxx14::int32_t`（及全部 28 个定宽整型别名）是标量整型 typedef，无类/虚函数/
// 虚析构/基类。C++14 [expr.dynamic.cast]：`dynamic_cast` 的源类型必须为多态
// 类型，因此从 `int32_t *` 做 `dynamic_cast<void *>` 必须编译失败。若未来误把
// 别名实现成带虚函数的类（或引入多态基类），该转换会变为合法，本应编译失败
// 的用例将不再命中 NEG-EXPECT，从而暴露「标量别名无多态面」契约回归。
// 不引用任何内部名（CXX14_DETAIL_* / cxx14::detail::）。
// 注：源类型是标量而非类，GCC 诊断「source is not a pointer to class」、
// Clang 诊断「'int' is not a class type」，两者语义均为「源类型不是类类型
// （因而不可能多态）」；NEG-EXPECT 用语义等价的措辞无关并集。
// 1.1.11 N1 依据：C++14 [cstdint.syn]/C99 7.18.1.1：int32_t 为整型（非类）；[expr.dynamic.cast]/6
// 要求源类型为多态类指针，故 dynamic_cast<void*>(&int32_t) 必 ill-formed。GCC 6.4/宿主下
// int32_t=int；std:: 对拍：对 std::int32_t* 的同一转换同样失败（g++/clang++ -std=c++14）。
// NEG-STD: c++14
// NEG-EXPECT: not a pointer to class|not a class type|not polymorphic
#include <cxx14/cstdint.hpp>

void neg_cstdint_int32_t_not_polymorphic()
{
  cxx14::int32_t value = 0;
  (void)dynamic_cast<void *>(&value); // NEG-LINE: 源类型 int32_t* 非多态，须编译失败
}
