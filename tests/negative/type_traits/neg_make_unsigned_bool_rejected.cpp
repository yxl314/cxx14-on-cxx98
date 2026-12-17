// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* 负向用例：cxx14::make_unsigned<bool> 拒绝（B 类边界）
 * 契约：C++14 [meta.trans.sign]：make_unsigned<T> 要求 T 为整型（bool 除外）或枚举；bool 必须拒绝。
 */
#include <cxx14/type_traits/type_traits.hpp>

// NEG-EXPECT: does not name a type|no type named .type.|make_unsigned
typedef cxx14::make_unsigned<bool>::type tt_neg_use;  // NEG-LINE: make_unsigned<bool> 必须拒绝
