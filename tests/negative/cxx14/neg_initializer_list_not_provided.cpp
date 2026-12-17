// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 伞头契约：initializer_list 属 C 类（C++98 不可诚实模拟），伞头不得凭空导出
// cxx14::initializer_list（负向锁定“确实没有”，见 docs/cxx14兼容说明.md）。
// NEG-EXPECT: no member named|is not a member|has not been declared|does not name a type
#include <cxx14/cxx14.hpp>

void case_initializer_list()
{
	(void)sizeof(cxx14::initializer_list<int>); // NEG-LINE
}
