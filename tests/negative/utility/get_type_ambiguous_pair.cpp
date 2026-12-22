// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 按类型 get(pair)：T 在 pair 中出现两次时两个重载都匹配 → 必须二义失败
// （C++14 [pair.astuple]/4-7；std::get<int>(pair<int,int>) 同为编译期错误）。
// NEG-EXPECT: ambiguous|no matching (function|constructor)|no match for
#include <cxx14/utility/utility.hpp>

void case_get_type_ambiguous()
{
	cxx14::pair<int, int> p(1, 2);
	(void)cxx14::get<int>(p); // NEG-LINE
}
