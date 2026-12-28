// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GNU Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#ifndef CXX14_TEST_UNIT_CXX14_SUPPORT_UMBRELLA_LINKAGE_HPP
#define CXX14_TEST_UNIT_CXX14_SUPPORT_UMBRELLA_LINKAGE_HPP 1

#include <cxx14/error/error.hpp>

namespace cxx14_test_umbrella_linkage
{

typedef const char *(*version_fn_type)(void);

version_fn_type platform_only_version_function();
const char *platform_only_version_string();
int platform_only_reverse_first();

version_fn_type error_tu_version_function();
const void *error_tu_placeholder_1_addr();
const void *error_tu_placeholder_29_addr();
::cxx14::exception_ptr error_tu_make_exception_ptr(int __code);
::cxx14::exception_ptr error_tu_current_capture(int __code);
int error_tu_rethrow_code(const ::cxx14::exception_ptr &__ptr);

}

#endif
