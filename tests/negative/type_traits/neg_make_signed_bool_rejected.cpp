// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* 负向用例：cxx14::make_signed<bool> 拒绝（B 类边界：bool 无有符号对应型）
 *
 * 契约：C++14 [meta.trans.sign]：make_signed<T> 要求 T 为整型（bool 除外）或枚举；bool 必须拒绝。
 * 做法：实例化 `cxx14::make_signed<bool>::type`；若产出类型则错误。
 * 判据：本 TU 必须编译失败，且 error 诊断命中 NEG-EXPECT（措辞无关正则）。
 */
#include <cxx14/type_traits/type_traits.hpp>

// NEG-EXPECT: does not name a type|no type named .type.|make_signed
typedef cxx14::make_signed<bool>::type tt_neg_use;  // NEG-LINE: make_signed<bool> 必须拒绝
