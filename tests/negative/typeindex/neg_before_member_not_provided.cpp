// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/typeindex/typeindex.hpp>

#include <typeinfo>

// NEG-EXPECT: no member named .before.|has no member named .before.
void ti_neg_before_member()
{
	cxx14::type_index a(typeid(int));
	cxx14::type_index b(typeid(double));
	bool result = a.before(b); // NEG-LINE: type_index 无 before 成员（应使用 operator<）
	(void)result;
}

