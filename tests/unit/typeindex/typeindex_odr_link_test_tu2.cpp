// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 1.1.9 typeindex ODR 跨 TU 辅助 TU：链接进 typeindex_odr_link_test.cpp 目标，
// 不单独注册 CTest。只使用公开头，不引用实现细节名（铁面测试规范 R14）。

#include <cxx14/typeindex/typeindex.hpp>

#include <cstddef>
#include <typeinfo>

#include "unit/typeindex/typeindex_odr_link_shared.hpp"

namespace typeindex_odr
{

hash_code_member hash_code_address_tu2()
{
  return &cxx14::type_index::hash_code;
}

name_member name_address_tu2()
{
  return &cxx14::type_index::name;
}

equality_member equality_address_tu2()
{
  return &cxx14::type_index::operator==;
}

hash_fun_member hash_fun_address_tu2()
{
  return &cxx14::hash<cxx14::type_index>::operator();
}

const ::std::type_info* shared_type_info_tu2()
{
  return &typeid(typeindex_odr_shared_type);
}

const cxx14::type_index shared_type_index_tu2()
{
  return cxx14::type_index(typeid(typeindex_odr_shared_type));
}

const ::std::type_info* other_type_info_tu2()
{
  return &typeid(long);
}

} // namespace typeindex_odr
