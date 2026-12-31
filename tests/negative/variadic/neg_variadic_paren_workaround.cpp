// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/variadic/variadic.hpp>

int main()
{
// NEG-EXPECT: (template argument|invalid|expected|not a type|no type)
// NEG-LINE: 括号 workaround 不成立（VARIADIC-001），必须 typedef 中转
  typedef CXX14_TYPELIST((cxx14::typelist<int, cxx14::null_type>)) via_parens;
  return static_cast<int>(cxx14::tuple_size<via_parens>::value);
}

