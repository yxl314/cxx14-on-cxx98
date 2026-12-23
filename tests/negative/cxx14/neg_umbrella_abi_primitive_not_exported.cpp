// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GNU Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 负向用例（C 类，契约 §1 #26）：异常 ABI 分发原语不经伞头泄漏到公开命名空间。
// 公开面只暴露 cxx14::exception_ptr 壳与 current_exception / rethrow_exception；
// 异常 ABI 原语（exception_ptr_abi_*）留在平台层内部，不属于 cxx14 命名空间，
// 也不随 `<cxx14/cxx14.hpp>` 可见。本用例锁定 `cxx14::exception_ptr_abi_create`
// 不可经伞头访问；若未来误把内部原语提升到公开面，本用例将失败。
// 不引用任何库内部宏/命名空间（测试侧 R14）。
// NEG-STD: c++14
// NEG-EXPECT: is not a member|no member named|has not been declared|does not name

#include <cxx14/cxx14.hpp>

void probe()
{
  (void)&::cxx14::exception_ptr_abi_create; // NEG-LINE: 公开命名空间不导出异常 ABI 原语
}
