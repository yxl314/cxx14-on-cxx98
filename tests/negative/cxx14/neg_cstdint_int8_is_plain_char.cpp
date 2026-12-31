// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// NEG-EXPECT: is negative|negative size|size of array
#include <cxx14/cstdint.hpp>
#include <cxx14/type_traits/type_traits.hpp>

typedef char neg_tripwire[((cxx14::is_same<cxx14::int8_t, char>::value) ? 1 : -1)]; // NEG-LINE: int8_t 必须与 plain char 不同型，本 tripwire 必触发
