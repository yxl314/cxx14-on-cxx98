// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
// 契约点：docs/test-contract/bitset.md §1.2 B1（对齐与布局；1.1.8 登记）。
// GCC 6.4 中 bitset<N> 私有继承 `_Base_bitset<WORDS(N)>`，后者以
// `unsigned long _M_w[...]` 为唯一数据成员（third_party/gcc-6.4/include/c++/6/bitset:73-76、:746-751），
// 故 N≥1 时 `alignof(bitset<N>) == alignof(unsigned long)`。若实现误改存储字
// 类型（如退化为 char 数组或弱对齐包装）使 bitset 对齐弱于 unsigned long，
// 本断言将变为真并编译通过（COMPILED），暴露布局/ABI 回归。
// 说明：本断言在正确实现下恒为假，故本 TU 必须编译失败。
// 只 include 公开聚合头；不引用 CXX14_DETAIL_* 或 cxx14::detail::。
// NEG-STD: c++14
// NEG-EXPECT: static assertion failed|static_assert failed|static_assertion<false>
#include <cxx14/bitset/bitset.hpp>

static_assert(alignof(cxx14::bitset<64>) < alignof(unsigned long), // NEG-LINE: bitset 对齐不得弱于存储字 unsigned long，本断言必失败
              "bitset<N> alignment must not be weaker than its storage word");
