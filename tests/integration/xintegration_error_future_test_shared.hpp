// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#ifndef CXX14_TEST_INTEGRATION_XINTEGRATION_ERROR_FUTURE_TEST_SHARED_HPP
#define CXX14_TEST_INTEGRATION_XINTEGRATION_ERROR_FUTURE_TEST_SHARED_HPP 1

#include <cxx14/error/error.hpp>

namespace xintegration_error_future_support
{

struct cross_tu_error
{
  int code;

  explicit cross_tu_error(int __code) : code(__code) { }
};

cxx14::exception_ptr capture_cross_tu_exception(int code);

cxx14::exception_ptr make_cross_tu_exception_ptr(int code);

}

#endif
