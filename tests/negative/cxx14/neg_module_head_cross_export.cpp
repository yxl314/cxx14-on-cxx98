// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// NEG-EXPECT: no member named|is not a member|has not been declared|does not name a type|no template named
#include <cxx14/move/move.hpp>

void case_move_head_does_not_export_container()
{
	(void)sizeof(cxx14::vector<int>); // NEG-LINE
}

