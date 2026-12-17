// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* 负向用例：cxx14::common_type<A, B> 无公共类型时拒绝（B 类边界）
 *
 * 契约：C++14 [meta.trans.other]：common_type 在实参间不存在条件表达式公共类型时无 type（std 侧 SFINAE 友好）；本库 B 类实现为实例化即硬错误（文档化边界）。
 * 做法：实例化 `cxx14::common_type<int, void*>::type`；必须拒绝而非伪造类型。
 * 判据：本 TU 必须编译失败，且 error 诊断命中 NEG-EXPECT（措辞无关正则）。
 */
#include <cxx14/type_traits/type_traits.hpp>

// NEG-EXPECT: have different types|incompatible operand types|conditional expression
typedef cxx14::common_type<int, void *>::type tt_neg_use;  // NEG-LINE: 无公共类型必须硬错误
