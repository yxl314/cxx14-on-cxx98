// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// NEG-EXPECT: no member named|is not a member|has not been declared|does not name a type|not declared in this scope|no type named
#include <cxx14/cstddef.hpp>

void case_cstddef_nullptr_t_not_at_cxx14_scope()
{
	cxx14::nullptr_t __p = 0; // NEG-LINE
	(void)__p;
}

