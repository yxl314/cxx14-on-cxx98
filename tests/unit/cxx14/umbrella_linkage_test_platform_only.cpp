// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GNU Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/version.hpp>
#include <cxx14/algorithm/algorithm.hpp>

namespace cxx14_test_umbrella_linkage
{

typedef const char *(*version_fn_type)(void);

version_fn_type platform_only_version_function()
{
  return &::cxx14::smart_ptr_module_version;
}

const char *platform_only_version_string()
{
  return CXX14_VERSION_STRING;
}

int platform_only_reverse_first()
{
  int __values[3] = { 1, 2, 3 };
  ::cxx14::reverse(__values, __values + 3);
  return __values[0] * 100 + __values[1] * 10 + __values[2];
}

}
