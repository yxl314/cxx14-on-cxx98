// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 1.1.11 N1 依据：C++14 明确禁止/标准行为；GCC 6.4 与宿主 std（`-std=c++14`）同拒，保留并补依据。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

#include <cxx14/chrono/chrono.hpp>

namespace
{
const cxx14::chrono::system_clock::time_point g_probe_time_point;
}

// NEG-EXPECT: static assertion failed|static_assert failed|static_assertion<false>

static_assert(!(noexcept(cxx14::chrono::system_clock::now()) && noexcept(cxx14::chrono::steady_clock::now()) && noexcept(cxx14::chrono::system_clock::to_time_t(g_probe_time_point)) && noexcept(cxx14::chrono::system_clock::from_time_t(0))), "chrono clock entry points (now/to_time_t/from_time_t) are unconditionally noexcept"); // NEG-LINE

int main() { return 0; }

