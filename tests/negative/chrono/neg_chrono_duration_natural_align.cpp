// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 1.1.11 N1 依据：C++14 明确禁止/标准行为；GCC 6.4 与宿主 std 同拒，保留并补依据。2.0.0 纯 C++98 收敛：static_assert 改负数组 tripwire、alignof 改 __alignof__，并修正原表达式误加的括号（原 `|| alignof(...)) > alignof(long long)` 右括号位置错误）。

#include <cxx14/chrono/chrono.hpp>

// NEG-EXPECT: is negative|negative size|size of array

typedef char neg_tripwire[((__alignof__(cxx14::chrono::duration<long long>) > __alignof__(long long) || __alignof__(cxx14::chrono::time_point<cxx14::chrono::system_clock, cxx14::chrono::duration<long long> >) > __alignof__(long long)) ? 1 : -1)]; // NEG-LINE: duration<long long>/time_point 保持成员自然对齐（不过对齐），本 tripwire 必触发

int main() { return 0; }
