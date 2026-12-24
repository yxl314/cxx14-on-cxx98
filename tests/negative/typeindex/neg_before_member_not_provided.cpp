// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* 负向用例：type_index 不提供 before() 成员（C/D 类：before 属 type_info，
* C++11 起弃用、C++20 移除；std::type_index 从未提供）。
* 契约：正确写法是 `a < b`（operator< 已委托 type_info::before）。 */
// 1.1.11 N1 依据：C++14 [type.index] 未提供 type_index::before()（before 属 type_info，C++11 起弃用、C++20 移除）；GCC 6.4 include/c++/6/typeindex:52-105 无 before；宿主 std::type_index 同无（探针 s01）。
#include <cxx14/typeindex/typeindex.hpp>

#include <typeinfo>

// NEG-EXPECT: no member named .before.|has no member named .before.
void ti_neg_before_member()
{
	cxx14::type_index a(typeid(int));
	cxx14::type_index b(typeid(double));
	bool result = a.before(b);  // NEG-LINE: type_index 无 before 成员（应使用 operator<）
	(void)result;
}
