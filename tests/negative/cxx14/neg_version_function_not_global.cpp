// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GNU Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* 版本函数命名空间归属（1.1.10 契约行 27）：
 *
 * 版本函数 `smart_ptr_module_version` 位于 `cxx14` 命名空间，不在全局命名空间；
 * 以 `::smart_ptr_module_version` 直接调用必须失败，锁定公开面归属不漂移。
 */
// NEG-STD: c++14
// NEG-EXPECT: has not been declared|no member named

#include <cxx14/cxx14.hpp>

void probe()
{
  (void)::smart_ptr_module_version(); // NEG-LINE: 版本函数不在全局命名空间
}
