// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/variadic/variadic.hpp>

int main()
{
// NEG-EXPECT: (CXX14_TYPELIST_ARITY|template argument|invalid|expected|not declared|primary-expression)
// NEG-LINE: CXX14_TYPELIST() 空调用必须编译失败（空表写 null_type）
  typedef CXX14_TYPELIST() empty_list;
  return static_cast<int>(cxx14::tuple_size<empty_list>::value);
}

