// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// std::rel_ops 是 C++20 移除的废弃接口（[function.objects] rel_ops），
// 本库按 D 类“显式不提供”：命名空间不存在，而不是提供半套。
// NEG-EXPECT: has not been declared|is not a member|no member named
#include <cxx14/utility/utility.hpp>

void case_rel_ops()
{
	cxx14::pair<int, int> a(1, 2), b(3, 4);
	(void)cxx14::rel_ops::operator!=(a, b); // NEG-LINE
}
