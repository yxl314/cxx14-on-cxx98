// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* 负向用例：cxx14::enable_if<false, T> 没有 ::type（B 类 SFINAE 契约）。
* C++14 [meta.trans.other]：enable_if<B,T>::type 仅当 B 为 true 时存在。 */
#include <cxx14/type_traits/type_traits.hpp>

// NEG-EXPECT: does not name a type|no type named .type.
typedef cxx14::enable_if<false, int>::type tt_neg_use;  // NEG-LINE: enable_if<false> 不得有 type
