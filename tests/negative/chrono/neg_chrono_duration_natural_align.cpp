// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
// 1.1.11 N1 依据：C++14 明确禁止/标准行为；GCC 6.4 与宿主 std（`-std=c++14`）同拒，保留并补依据。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

// 1.1.8 对齐审查负向证据（C++14）：duration/time_point 保持自然对齐、无隐藏
// 过度对齐。GCC 6.4 基准：duration 仅存 rep 单成员、time_point 仅存 duration
// 单成员，对齐随成员自然传播（GCC 6.4/本库不套 aligned_storage 桶、不加
// alignas 成员、不加 padding）。若未来引入对齐桶/额外成员把 alignof 抬高到
// 大于 long long 的自然对齐（如对齐上限桶或内部同步对象），本 static_assert
// 不再失败（COMPILED），契约点即回归。只 include 公开聚合头；不引用内部宏。
#include <cxx14/chrono/chrono.hpp>

// NEG-STD: c++14
// NEG-EXPECT: static assertion failed|static_assert failed|static_assertion<false>

static_assert(alignof(cxx14::chrono::duration<long long>) > alignof(long long) || alignof(cxx14::chrono::time_point<cxx14::chrono::system_clock, cxx14::chrono::duration<long long> >) > alignof(long long), "duration<long long>/time_point<system_clock, duration<long long>> keep natural member alignment (not over-aligned)"); // NEG-LINE

int main() { return 0; }
