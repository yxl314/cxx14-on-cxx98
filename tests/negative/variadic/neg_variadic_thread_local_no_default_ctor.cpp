// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// NEG-EXPECT: no matching function for call|no matching constructor|no default constructor|use of deleted function

#include <cxx14/variadic/variadic.hpp>

struct no_default_target {
  explicit no_default_target(int value) : value(value) {}
  int value;
};

void neg_variadic_thread_local_no_default_ctor()
{
  thread_local no_default_target *value =
      cxx14::variadic::construct<no_default_target, cxx14::null_type>::apply(); // NEG-LINE: TLS 不豁免 0 元 apply 的默认构造要求
  (void)value;
}

