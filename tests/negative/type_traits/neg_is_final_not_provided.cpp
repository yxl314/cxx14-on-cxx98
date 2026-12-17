// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* 负向用例：cxx14::is_final<T> 不提供（C 类：C++98 无 final 语义）。
 * 契约：C++14 [meta.unary.prop] 的 is_final 依赖 C++11 final 类语义，C++98 无法判定。 */
#include <cxx14/type_traits/type_traits.hpp>

// NEG-EXPECT: is not a member|no member named
int tt_neg_use = cxx14::is_final<int>::value;  // NEG-LINE: is_final 不提供
