// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 伞头契约：模块聚合头**只**导出本模块公开面，不越界聚合其它模块。只 include
// move 聚合头时，cxx14::vector（container 模块）必须不可用 —— 否则「两层公开面
// + 单头自足」契约退化为「每个头都是伞头」。
// NEG-EXPECT: no member named|is not a member|has not been declared|does not name a type|no template named
#include <cxx14/move/move.hpp>

void case_move_head_does_not_export_container()
{
	(void)sizeof(cxx14::vector<int>); // NEG-LINE
}
