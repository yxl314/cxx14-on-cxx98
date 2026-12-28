// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include "integration/xintegration_error_future_test_shared.hpp"

namespace xintegration_error_future_support
{

cxx14::exception_ptr capture_cross_tu_exception(int code)
{
  try
    {
      throw cross_tu_error(code);
    }
  catch (...)
    {
      return cxx14::current_exception();
    }
}

cxx14::exception_ptr make_cross_tu_exception_ptr(int code)
{
  return cxx14::make_exception_ptr(cross_tu_error(code));
}

}
