// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 伞头契约：C++17 名字（optional/any/variant/string_view）不提供 —— 伞头只聚合
// C++14 兼容层的 17 个模块（C 类：C++17 接口不实现）。
// NEG-EXPECT: no member named|is not a member|has not been declared|does not name a type
#include <cxx14/cxx14.hpp>

void case_cxx17_optional()
{
	(void)sizeof(cxx14::optional<int>); // NEG-LINE
}
