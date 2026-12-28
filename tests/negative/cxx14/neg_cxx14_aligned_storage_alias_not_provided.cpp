// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GNU Runtime Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/cxx14.hpp>

using umbrella_neg_aligned_storage_alias = cxx14::aligned_storage_t<64, 64>;
using umbrella_neg_aligned_union_alias = cxx14::aligned_union_t<16, int>;
