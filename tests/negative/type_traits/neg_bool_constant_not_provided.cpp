// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* 负向用例：cxx14::bool_constant<B> 不提供（C++17 设施）。
 * 契约：C++17 [meta.help] 引入 `bool_constant`；本库口径为 C++14，且 C++98 无变量模板/别名模板，故不提供。 */
#include <cxx14/type_traits/type_traits.hpp>

// NEG-EXPECT: does not name a template type|is not a member|no member named|expected initializer before|no template named
typedef cxx14::bool_constant<true> tt_neg_use;  // NEG-LINE: bool_constant（C++17）不提供
