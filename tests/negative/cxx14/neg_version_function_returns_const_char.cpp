// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GNU Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* 版本函数返回类型（1.1.10 契约行 27）：
 *
 * `cxx14::smart_ptr_module_version()` 返回 `const char*`（字符串字面量，
 * 只读语义）；返回的字符串若被当成可写 `char*` 使用必须失败，防止实现把
 * 返回类型改成非 const 或调用方误写只读存储。
 */
// NEG-STD: c++14
// NEG-EXPECT: invalid conversion|cannot initialize

#include <cxx14/cxx14.hpp>

void probe()
{
  char* mutable_version = cxx14::smart_ptr_module_version(); // NEG-LINE: const char* 不可隐式转 char*
  (void)mutable_version;
}
