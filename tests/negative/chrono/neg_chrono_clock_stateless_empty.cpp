// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
// 1.1.11 N1 依据：C++14 明确禁止/标准行为；GCC 6.4 与宿主 std（`-std=c++14`）同拒，保留并补依据。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

// 1.1.8 对齐/TLS 审查负向证据（C++14）：chrono 时钟保持无状态空类型。
// GCC 6.4 基准与 1.1.6/1.1.7 既有结论：system_clock/steady_clock 无数据成员
// （空基类仅承载静态 is_steady），size=1/align=1，不携带 mutex、TLS key、缓存
// 或任何内部运行时载体；此刻画也是“chrono 无内部 TLS/同步状态”的可观察证据。
// 若未来为时钟加入数据成员/同步对象/TLS 载体，本 static_assert 不再失败
// （COMPILED），契约点即回归。只 include 公开聚合头；不引用内部宏/命名空间。
#include <cxx14/chrono/chrono.hpp>

// NEG-STD: c++14
// NEG-EXPECT: static assertion failed|static_assert failed|static_assertion<false>

static_assert(sizeof(cxx14::chrono::system_clock) != 1 || sizeof(cxx14::chrono::steady_clock) != 1 || alignof(cxx14::chrono::system_clock) != 1 || alignof(cxx14::chrono::steady_clock) != 1, "chrono system_clock/steady_clock are stateless empty types (size=1, align=1; GCC 6.4 baseline)"); // NEG-LINE

int main() { return 0; }
