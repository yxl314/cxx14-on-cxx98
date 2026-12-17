// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* 负向用例：conditional_t 不提供（C 类：C++98 无 alias template）——C++14 的 23 个 `_t` 别名
 * 模板不可诚实模拟；等价写法是 typename X<T>::type，若被静默提供则约束失效。 */
#include <cxx14/type_traits/type_traits.hpp>

// NEG-EXPECT: does not name a template type|is not a member|no member named|expected initializer before|no template named
typedef cxx14::conditional_t<true, int, long> tt_neg_use;  // NEG-LINE: conditional_t 别名不提供
