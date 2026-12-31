// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#ifndef CXX14_TESTS_TYPEINDEX_ODR_LINK_SHARED_HPP
#define CXX14_TESTS_TYPEINDEX_ODR_LINK_SHARED_HPP 1

#include <cxx14/typeindex/typeindex.hpp>

#include <cstddef>
#include <typeinfo>

struct typeindex_odr_shared_type
{
  int value;
};

namespace typeindex_odr
{

typedef ::std::size_t (cxx14::type_index::*hash_code_member)() const;
typedef const char* (cxx14::type_index::*name_member)() const;
typedef bool (cxx14::type_index::*equality_member)(const cxx14::type_index&) const;
typedef ::std::size_t (cxx14::hash<cxx14::type_index>::*hash_fun_member)(
  const cxx14::type_index&) const;

hash_code_member hash_code_address_tu2();
name_member name_address_tu2();
equality_member equality_address_tu2();
hash_fun_member hash_fun_address_tu2();

const ::std::type_info* shared_type_info_tu2();
const cxx14::type_index shared_type_index_tu2();
const ::std::type_info* other_type_info_tu2();

}

#endif
