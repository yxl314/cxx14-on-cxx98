// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 的用例将不再命中 NEG-EXPECT，从而暴露「标量别名无多态面」契约回归。
// （因而不可能多态）」；NEG-EXPECT 用语义等价的措辞无关并集。
// NEG-EXPECT: not a pointer to class|not a class type|not polymorphic
#include <cxx14/cstdint.hpp>

void neg_cstdint_int32_t_not_polymorphic()
{
  cxx14::int32_t value = 0;
  (void)dynamic_cast<void *>(&value); // NEG-LINE: 源类型 int32_t* 非多态，须编译失败
}

