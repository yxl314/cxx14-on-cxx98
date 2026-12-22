// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// cstddef · 1.1.7 virtual/override/final 审计（无多态类证据，C++14 标准模式）：
// `cxx14::max_align_t` 是聚合 POD（4 个公开标量成员），无虚函数/虚析构/基类。
// C++14 [expr.dynamic.cast]：`dynamic_cast` 的源类型必须为多态类型，因此从
// `max_align_t *` 做 `dynamic_cast<void *>` 必须编译失败。若未来误给
// `max_align_t` 加虚函数（或引入多态基类），该转换会变为合法，本应编译失败
// 的用例将不再命中 NEG-EXPECT，从而暴露“无多态类”契约回归。
// 不引用任何内部名（CXX14_DETAIL_* / cxx14::detail::）。
// NEG-STD: c++14
// NEG-EXPECT: not polymorphic
#include <cxx14/cstddef.hpp>

void neg_cstddef_max_align_t_not_polymorphic()
{
  cxx14::max_align_t value = {};
  (void)dynamic_cast<void *>(&value); // NEG-LINE: 源类型 max_align_t* 非多态，须编译失败
}
