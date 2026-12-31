// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 1.1.11 N1 依据：C++14 明确禁止/标准行为；GCC 6.4 与宿主 std 同拒，保留并补依据。2.0.0 纯 C++98 收敛：static_assert 改负数组 tripwire、alignof 改 __alignof__。

#include <cxx14/chrono/chrono.hpp>

// NEG-EXPECT: is negative|negative size|size of array

typedef char neg_tripwire[((sizeof(cxx14::chrono::system_clock) != 1 || sizeof(cxx14::chrono::steady_clock) != 1 || __alignof__(cxx14::chrono::system_clock) != 1 || __alignof__(cxx14::chrono::steady_clock) != 1) ? 1 : -1)]; // NEG-LINE: chrono system_clock/steady_clock 是无状态空类型（size=1、align=1，GCC 6.4 基线），本 tripwire 必触发

int main() { return 0; }
