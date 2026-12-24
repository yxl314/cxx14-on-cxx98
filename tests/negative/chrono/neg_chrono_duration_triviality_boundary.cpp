// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
// 1.1.11 N1 依据：C++14 明确禁止/标准行为；GCC 6.4 与宿主 std（`-std=c++14`）同拒，保留并补依据。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

// 1.1.10 标准属性（类型属性）审查负向证据（C++14）：duration 的默认构造保持
// 「用户提供 `duration() : __r()`」形态（B #11 兼容 C++98 零初始化 rep），
// 因此 `is_trivial<duration>` 为 false。GCC 6.4 基准的 `constexpr duration()
// = default;` 在 C++14 表现为平凡默认构造；若未来把本库 duration 默认构造改回
// `= default`（向 std 形态靠拢，`is_trivial` 变 true），下面的 static_assert
// 将不再报错（COMPILED，本用例 FAIL），B #11 边界即回归、需同步修订契约与
// 对拍测试。只 include 公开聚合头；不引用内部宏。
#include <cxx14/chrono/chrono.hpp>
#include <cxx14/type_traits/type_traits.hpp>

// NEG-STD: c++14
// NEG-EXPECT: static assertion failed|static_assert failed|static_assertion<false>

static_assert(cxx14::is_trivial<cxx14::chrono::seconds>::value, "B #11: duration default ctor must stay user-provided (non-trivial); trivializing it trips this tripwire"); // NEG-LINE

int main() { return 0; }
