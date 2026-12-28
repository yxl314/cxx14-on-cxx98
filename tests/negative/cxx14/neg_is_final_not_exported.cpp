// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// NEG-EXPECT: is not a member|no member named|no template named|does not name a template type
#include <cxx14/cxx14.hpp>

int umbrella_neg_is_final_use = cxx14::is_final<int>::value; // NEG-LINE: C++14 档同样不提供公开 is_final

