// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* 负向用例：cxx14::result_of<F> 不提供（D 类：C++17 废弃/C++20 移除）。
 * 契约：本库明确不模拟（替代：显式返回类型/自定义 trait）。
 */
#include <cxx14/type_traits/type_traits.hpp>

// NEG-EXPECT: is not a member|no member named|does not name a template type|expected initializer before|no template named|no type named
typedef cxx14::result_of<int(int)>::type tt_neg_use;  // NEG-LINE: result_of（D 类）不提供
