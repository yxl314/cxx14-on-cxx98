// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// NEG-EXPECT: unable to deduce|overloaded function type|couldn.t deduce|incompatible initializer|unable to resolve

#include <cxx14/variadic/variadic.hpp>

struct target_probe {
  target_probe(int) {}
};

typedef cxx14::typelist<int> one_arg_list;

void neg_variadic_apply_address_ambiguous()
{
  auto p = &cxx14::variadic::construct<target_probe, one_arg_list>::apply; // NEG-LINE: 重载族取址须函数指针类型消歧，auto 推导必失败
  (void)p;
}

