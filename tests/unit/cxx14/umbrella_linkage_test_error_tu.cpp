// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GNU Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include "unit/cxx14/umbrella_linkage_test_shared.hpp"

#include <cxx14/version.hpp>
#include <cxx14/error/error.hpp>
#include <cxx14/functional/functional.hpp>

namespace cxx14_test_umbrella_linkage
{

version_fn_type error_tu_version_function()
{
  return &::cxx14::smart_ptr_module_version;
}

const void *error_tu_placeholder_1_addr()
{
  return static_cast<const void *>(&::cxx14::placeholders::_1);
}

const void *error_tu_placeholder_29_addr()
{
  return static_cast<const void *>(&::cxx14::placeholders::_29);
}

::cxx14::exception_ptr error_tu_make_exception_ptr(int __code)
{
  return ::cxx14::make_exception_ptr(__code);
}

::cxx14::exception_ptr error_tu_current_capture(int __code)
{
  try
    {
      throw __code;
    }
  catch (...)
    {
      return ::cxx14::current_exception();
    }
}

int error_tu_rethrow_code(const ::cxx14::exception_ptr &__ptr)
{
  try
    {
      ::cxx14::rethrow_exception(__ptr);
    }
  catch (int __code)
    {
      return __code;
    }
  catch (...)
    {
      return -1;
    }
}

}
