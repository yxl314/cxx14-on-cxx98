// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/chrono/chrono.hpp>

static_assert(alignof(cxx14::chrono::duration<long long>) > alignof(long long) || alignof(cxx14::chrono::time_point<cxx14::chrono::system_clock, cxx14::chrono::duration<long long> >) > alignof(long long), "duration<long long>/time_point<system_clock, duration<long long>> keep natural member alignment (not over-aligned)");

int main() { return 0; }
