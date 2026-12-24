// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GNU Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* 版本函数无参（1.1.10 契约行 27）：
 *
 * `smart_ptr_module_version()` 是零参自由函数（返回版本串，不接收参数）；
 * 传参调用必须失败，防止实现意外增加形参/默认实参而破坏既有调用面。
 */
// NEG-STD: c++14
// NEG-EXPECT: too many arguments

#include <cxx14/cxx14.hpp>

void probe()
{
  (void)cxx14::smart_ptr_module_version(1); // NEG-LINE: 零参函数传 1 个实参须编译失败
}
