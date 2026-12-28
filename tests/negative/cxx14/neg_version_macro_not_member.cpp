// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GNU Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// NEG-EXPECT: is not a member of|no member named

#include <cxx14/cxx14.hpp>

void probe()
{
  (void)&::cxx14::CXX14_VERSION_ATLEAST; // NEG-LINE: 版本宏不是 cxx14 命名空间成员，取址必须编译失败
}

