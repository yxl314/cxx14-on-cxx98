// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/error/error.hpp>

static_assert(noexcept(cxx14::rethrow_exception(cxx14::exception_ptr())),
              "rethrow_exception must remain [[noreturn]] without noexcept (GCC 6.4 bits/exception_ptr.h:67)");
