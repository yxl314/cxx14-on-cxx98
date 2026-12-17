// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* 公开面收缩（1.0.3，extra-audit L8）：构造/转换近似所需 SFINAE 探针只在
 * detail::type_traits 内可见，不在 cxx14 顶层公开。 */
// NEG-EXPECT: no template named|no member named|is not a member|has not been declared
#include <cxx14/type_traits/type_traits.hpp>

void case_constructible_probes_not_at_cxx14_scope()
{
	(void)sizeof(cxx14::constructible1_expr_id<int>); // NEG-LINE
}
