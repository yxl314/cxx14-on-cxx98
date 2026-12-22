// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 负向用例（C++14 [class.virtual]/12、[dcl.fct.def]/3）：`override` 只能用于覆盖
// 基类虚函数；基类同签名成员非虚时硬错误。
// 不引用任何内部名（CXX14_DETAIL_* / cxx14::detail::）。
// NEG-STD: c++14
// NEG-EXPECT: marked .override.|does not override|did not override|override specifier
#include <cxx14/type_traits/type_traits.hpp>

struct tt_neg_override_nonvirtual_base
{
  virtual ~tt_neg_override_nonvirtual_base() {}
  int value() const { return 1; }
};

struct tt_neg_override_nonvirtual_derived : tt_neg_override_nonvirtual_base
{
  int value() const override { return 2; } // NEG-LINE: 基类成员非虚，不能 override
};
