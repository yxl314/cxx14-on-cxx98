// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* 负向用例：cxx14::aligned_storage<L, A> 超对齐桶拒绝（B 类边界）。
 * 契约：对齐桶上限 256；A=512 超出支持范围，必须编译期拒绝（文档化边界）。
 */
#include <cxx14/type_traits/type_traits.hpp>

// NEG-EXPECT: incomplete type|does not name a type|no type named .type.|alignment|implicit instantiation of undefined template
typedef cxx14::aligned_storage<1, 512>::type tt_neg_use;  // NEG-LINE: 超 256 对齐桶必须拒绝
