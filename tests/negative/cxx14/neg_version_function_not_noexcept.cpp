// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GNU Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* 版本函数异常规格（1.1.10 契约行 27；函数型属性）：
 *
 * `smart_ptr_module_version()` 未声明 `noexcept`（与 `src/libs.cpp` 定义及
 * 1.1.8/1.1.9 契约一致）。若未来实现给函数加上 `noexcept`，`noexcept(...)`
 * 会变成 true，本静态断言随之失败，从而暴露函数型属性漂移。
 */
// NEG-STD: c++14
// NEG-EXPECT: static assertion failed|static_assert failed|static_assertion<false>

#include <cxx14/cxx14.hpp>

static_assert(noexcept(cxx14::smart_ptr_module_version()), // NEG-LINE: 版本函数不应声明 noexcept
              "smart_ptr_module_version must not be declared noexcept");
