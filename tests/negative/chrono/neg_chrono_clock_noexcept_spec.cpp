// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
// 1.1.11 N1 依据：C++14 明确禁止/标准行为；GCC 6.4 与宿主 std（`-std=c++14`）同拒，保留并补依据。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

// 1.1.8 属性审查负向证据（C++14）：chrono 时钟入口 noexcept 规格不可削弱。
// N4140 [time.clock.system]/[time.clock.steady] 强制 now()/to_time_t()/from_time_t()
// 为无条件 noexcept；本库在 C++14 档经 noexcept_spec 映射为真实 noexcept。
// 若未来任一入口丢失 noexcept（或异常规范被改弱），本 static_assert 将不再
// 失败（COMPILED），契约点即回归。只 include 公开聚合头；不引用内部宏/命名空间。
#include <cxx14/chrono/chrono.hpp>

namespace
{
const cxx14::chrono::system_clock::time_point g_probe_time_point;
}

// NEG-STD: c++14
// NEG-EXPECT: static assertion failed|static_assert failed|static_assertion<false>

static_assert(!(noexcept(cxx14::chrono::system_clock::now()) && noexcept(cxx14::chrono::steady_clock::now()) && noexcept(cxx14::chrono::system_clock::to_time_t(g_probe_time_point)) && noexcept(cxx14::chrono::system_clock::from_time_t(0))), "chrono clock entry points (now/to_time_t/from_time_t) are unconditionally noexcept"); // NEG-LINE

int main() { return 0; }
