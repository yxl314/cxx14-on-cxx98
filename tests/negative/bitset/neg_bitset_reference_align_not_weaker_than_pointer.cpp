// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
// 契约点：docs/test-contract/bitset.md §1.2 B1（对齐与布局；1.1.8 登记）。
// GCC 6.4 `bitset<N>::reference` 含 `_WordT* _M_wp; size_t _M_bpos;`
// （third_party/gcc-6.4/include/c++/6/bitset:798-803），对齐等于指针对齐，
// 大小等于指针 + size_t。若实现把 reference 误改为弱对齐/压缩存储（如
// 位域或 char 数组），其对齐将弱于 `unsigned long *`，本断言变为真并编译
// 通过（COMPILED），暴露 reference 布局/ABI 回归（reference 取址与类型为
// 实现定义项，但 GCC 6.4 基线必须锁定）。
// 说明：本断言在正确实现下恒为假，故本 TU 必须编译失败。
// 只 include 公开聚合头；不引用 CXX14_DETAIL_* 或 cxx14::detail::。
// NEG-STD: c++14
// NEG-EXPECT: static assertion failed|static_assert failed|static_assertion<false>
#include <cxx14/bitset/bitset.hpp>

static_assert(alignof(cxx14::bitset<64>::reference) < alignof(unsigned long *), // NEG-LINE: reference 对齐不得弱于存储字指针，本断言必失败
              "bitset<N>::reference alignment must equal pointer alignment");
