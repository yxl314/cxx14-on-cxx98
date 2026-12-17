// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* 负向用例：cxx14::aligned_storage<L, A> 非法对齐拒绝（B 类边界）
 *
 * 契约：对齐桶为 1/2/4/8/16/32/64/128/256；A=3 不是合法对齐，必须编译期拒绝。
 * 做法：实例化 `cxx14::aligned_storage<1, 3>::type`；若静默给出类型则对齐契约失效。
 * 判据：本 TU 必须编译失败，且 error 诊断命中 NEG-EXPECT（措辞无关正则）。
 */
#include <cxx14/type_traits/type_traits.hpp>

// NEG-EXPECT: incomplete type|does not name a type|no type named .type.|alignment|implicit instantiation of undefined template
typedef cxx14::aligned_storage<1, 3>::type tt_neg_use;  // NEG-LINE: 非法对齐 3 必须拒绝
