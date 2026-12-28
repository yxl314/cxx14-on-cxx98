// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#ifndef CXX14_TESTS_TYPEINDEX_CROSS_TU_SHARED_HPP
#define CXX14_TESTS_TYPEINDEX_CROSS_TU_SHARED_HPP 1

#include <cstddef>
#include <typeinfo>

struct cross_tu_shared_type
{
  int value;
};

const std::type_info* cross_tu_hidden_type_tu1();
const std::type_info* cross_tu_local_class_type_tu2();
const std::type_info* cross_tu_shared_type_tu1();
const char* cross_tu_shared_type_name_tu1();
std::size_t cross_tu_shared_type_hash_tu1();
std::size_t cross_tu_shared_type_hash_tu2();
void namespace_helper_hidden_type();

#endif
