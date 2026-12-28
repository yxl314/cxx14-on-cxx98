// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// NEG-EXPECT: discards qualifiers|not marked volatile
#include <cxx14/typeindex/typeindex.hpp>

#include <typeinfo>

void neg_typeindex_volatile_member_not_callable()
{
  volatile cxx14::type_index value(typeid(int));
  const char *name = value.name(); // NEG-LINE: volatile 对象不能调用非 volatile 成员
  (void)name;
}

