// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
// cstddef · 1.1.8 属性审查（对齐，C++14 标准模式负向用例；1.1.11 N1 依据复核）
//
// 契约点：docs/test-contract/cxx14.md #19（`max_align_t` 对齐不得弱于任何受支持
// 标量类型；1.1.8 登记为 B-10）。GCC 6.4 x86_64 口径下 `long double` 对齐 16，
// 为最严格的标量对齐。语义：C++14 [support.types]/8 要求 `max_align_t` 是
// POD 类型且其对齐要求“at least as great as that of every scalar type”；
// `long double` 是标量类型，故 `alignof(max_align_t) >= alignof(long double)`
// 是 C++14 强制要求。若某移植分支误把它退化为弱对齐占位（例如只按 char
// 对齐或按指针 8 对齐），`alignof(cxx14::max_align_t) < alignof(long double)`
// 会变为真并编译通过（COMPILED），从而暴露对齐保证回归。
// N 类：N1（C++14 [support.types]/8 明确禁止弱于任何标量对齐；GCC 6.4
// `stddef.h` 的 `max_align_t` 对齐 16；宿主 `std::max_align_t` 对照亦覆盖）。
// 说明：本断言在正确实现下恒为假，故本 TU 必须编译失败。
// 只 include 公开聚合头；不引用 CXX14_DETAIL_* 或 cxx14::detail::。
// NEG-STD: c++14
// NEG-EXPECT: static assertion failed|static_assert failed|static_assertion<false>
#include <cxx14/cstddef.hpp>

static_assert(alignof(cxx14::max_align_t) < alignof(long double), // NEG-LINE: max_align_t 必须覆盖 long double 对齐，本断言必失败
              "max_align_t must be at least as aligned as long double");
