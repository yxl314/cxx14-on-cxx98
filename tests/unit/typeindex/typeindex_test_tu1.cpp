// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// typeindex 跨 TU 契约辅助 TU 1（链接进 typeindex_test.cpp 目标，不单独注册）。

#include "unit/typeindex/typeindex_cross_tu_shared.hpp"

#include <cstddef>
#include <typeinfo>

#include <cxx14/typeindex/typeindex.hpp>

namespace
{
  struct hidden_type { int x; };

  const char* hidden_name()
  {
    return typeid(hidden_type).name();
  }
}

void namespace_helper_hidden_type()
{
  (void)hidden_name();
}

const std::type_info* cross_tu_hidden_type_tu1()
{
  return &typeid(hidden_type);
}

const std::type_info* cross_tu_shared_type_tu1()
{
  return &typeid(cross_tu_shared_type);
}

const char* cross_tu_shared_type_name_tu1()
{
  return typeid(cross_tu_shared_type).name();
}

std::size_t cross_tu_shared_type_hash_tu1()
{
  return cxx14::type_index(typeid(cross_tu_shared_type)).hash_code();
}
