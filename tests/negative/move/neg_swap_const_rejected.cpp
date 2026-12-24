// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* A 类约束（[utility.swap]）：const 对象不可交换。cxx14::swap 的泛型重载用
 * enable_if 排除 const/volatile，与 std::swap 一样“无匹配”拒绝。 */
// 1.1.11 N1 依据：C++14 `std::swap(const T&, const T&)` 同样无匹配（[swappable.requirements]/[utility.swap]；宿主对拍 rc=1），const 对象不可交换。
#include <cxx14/move/move.hpp>
// NEG-EXPECT: no matching function|no match for|cannot bind|discards qualifiers

struct ConstSwapType
{
	int v;
	explicit ConstSwapType(int x) : v(x) {}
	ConstSwapType(const ConstSwapType &o) : v(o.v) {}
};

int main()
{
	const ConstSwapType a(1);
	const ConstSwapType b(2);
	cxx14::swap(a, b); // NEG-LINE: const 对象不参与 swap 重载
	return 0;
}
