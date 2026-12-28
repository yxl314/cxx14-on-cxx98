// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// NEG-EXPECT: conflicts with a previous declaration|typedef redefinition with different types|redefinition of
#include <cxx14/cstdint.hpp>

namespace cxx14
{

typedef long int32_t; // NEG-LINE: cxx14::int32_t 已是宿主 int32_t 的 using 转发，不得重声明为 long

}

