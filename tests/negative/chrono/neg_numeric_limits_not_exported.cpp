// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* 公开面收缩（1.0.3，extra-audit A1）：chrono 头不再把
 * std::numeric_limits 注入 cxx14 命名空间；本库没有 <limits> 模块。 */
// NEG-EXPECT: no member named|is not a member|has not been declared|does not name a type|no template named
#include <cxx14/chrono/chrono.hpp>

void case_numeric_limits_not_at_cxx14_scope()
{
	(void)sizeof(cxx14::numeric_limits<int>); // NEG-LINE
}
