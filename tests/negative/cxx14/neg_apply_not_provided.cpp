// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 伞头契约：std::apply 是 C++17 接口（[tuple.apply]），GCC 6.4 C++14 也没有；
// 伞头不得导出 cxx14::apply（tuple 契约登记为 D 类）。
// NEG-EXPECT: no member named|is not a member|has not been declared
#include <cxx14/cxx14.hpp>

void case_cxx17_apply()
{
	(void)&cxx14::apply; // NEG-LINE
}
