// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
// 契约点：docs/test-contract/bitset.md §1.2 B1（对齐与布局；1.1.8 登记）。
// GCC 6.4 bitset 的自然对齐等于 unsigned long 对齐（见
// third_party/gcc-6.4/include/c++/6/bitset:73-76、:746-751），不超过
// `max_align_t` 对齐 → 非 over-aligned，普通 operator new 即满足对齐。
// 若实现误给 bitset 加过强 `alignas` 使其超过 max_align_t（over-aligned），
// 本断言将变为真并编译通过（COMPILED），暴露 over-aligned 回归与
// 普通 operator new 分配不再满足对齐的风险。max_align_t 对齐为 ABI 实现定义项，
// 按本机 ABI 与 GCC 6.4 平台口径判定；标准意义上「超过 max_align_t」即
// over-aligned（[basic.align]）。以本库 `cxx14::max_align_t`（对齐保证上界）
// 为比较对象，不使用宿主 std oracle（测试纯度 R10）。
// 说明：本断言在正确实现下恒为假，故本 TU 必须编译失败。
// 只 include 公开聚合头；不引用 CXX14_DETAIL_* 或 cxx14::detail::。
// NEG-STD: c++14
// NEG-EXPECT: static assertion failed|static_assert failed|static_assertion<false>
#include <cxx14/cstddef.hpp>
#include <cxx14/bitset/bitset.hpp>

static_assert(alignof(cxx14::bitset<64>) > alignof(cxx14::max_align_t), // NEG-LINE: bitset 不得 over-aligned（不得超过 max_align_t 对齐），本断言必失败
              "bitset<N> must not be over-aligned beyond max_align_t");
