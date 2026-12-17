// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 伞头契约：GCC 6.4 源内部实现名（_Rb_tree/_Hashtable 一族）不得 alias 到
// cxx14:: 顶层 —— 容器支撑层只在 detail::container 与文档化的
// cxx14::container::* 内部契约面暴露（container.hpp「owner 内部契约」）。
// NEG-EXPECT: is not a member|no member named|has not been declared|no template named
#include <cxx14/cxx14.hpp>

void case_detail_toplevel_alias()
{
	(void)sizeof(cxx14::_Rb_tree<int, int, int *, int>); // NEG-LINE
}
