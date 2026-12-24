// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* cstddef · 1.1.10 类型属性审查（max_align_t 对齐上界，C++14 标准模式负向用例；
 * 1.1.11 N1 依据复核）
 *
 * 契约点：docs/test-contract/cxx14.md #19（`cxx14::max_align_t` 对齐不得弱于
 * 任何受支持标量类型；1.1.10 类型属性族 / B-11）。`long long` 是最严格
 * 标量对齐候选之一。C++14 [support.types]/8 要求 `max_align_t` 是 POD 类型
 * 且其对齐要求“at least as great as that of every scalar type”；`long long`
 * 是标量类型，故 `alignof(max_align_t) >= alignof(long long)` 是 C++14 强制
 * 要求。若某次改动把 `max_align_t` 退化为弱对齐占位（如 char 对齐或指针
 * 对齐），`alignof(cxx14::max_align_t) < alignof(long long)` 会变为真并编译
 * 通过（COMPILED），从而暴露对齐上界回归。
 * N 类：N1（C++14 [support.types]/8；GCC 6.4 x86_64 标量对齐 <= 16，宿主
 * `std::max_align_t` 对照亦覆盖）。
 * 说明：本断言在正确实现下恒为假，故本 TU 必须编译失败。
 * 只 include 公开聚合头；不引用 CXX14_DETAIL_* 或 cxx14::detail::。
 */
// NEG-STD: c++14
// NEG-EXPECT: static assertion failed|static_assert failed|static_assertion<false>
#include <cxx14/cstddef.hpp>

static_assert(alignof(cxx14::max_align_t) < alignof(long long), // NEG-LINE: max_align_t 必须覆盖 long long 对齐，本断言必失败
              "max_align_t must be at least as aligned as long long");
