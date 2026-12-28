// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 1.1.11 N1 依据：C++14 [except.handle]/[syserr] `rethrow_exception` 为 `[[noreturn]]` 但非 `noexcept`；GCC 6.4 `bits/exception_ptr.h:67` 同形；反命题必败。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。
// NEG-EXPECT: static assertion failed|static_assert failed|static_assertion<false>
#include <cxx14/error/error.hpp>

static_assert(noexcept(cxx14::rethrow_exception(cxx14::exception_ptr())), // NEG-LINE: rethrow_exception 为 [[noreturn]] 非 noexcept，本断言必失败
              "rethrow_exception must remain [[noreturn]] without noexcept (GCC 6.4 bits/exception_ptr.h:67)");

