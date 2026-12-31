// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 该转换会变为合法，本应失败的用例将不再命中 NEG-EXPECT，从而暴露“无多态类”
// NEG-EXPECT: not polymorphic
#include <cxx14/typeindex/typeindex.hpp>

#include <typeinfo>

void neg_typeindex_not_polymorphic()
{
  cxx14::type_index value(typeid(int));
  (void)dynamic_cast<void *>(&value); // NEG-LINE: 源类型非多态，须编译失败
}

