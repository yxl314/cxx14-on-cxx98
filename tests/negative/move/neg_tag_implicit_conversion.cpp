// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/move/move.hpp>
// NEG-EXPECT: no match for|cannot convert|no viable conversion|invalid initialization|explicit|conversion from

struct ImplicitType
{
	int v;
	explicit ImplicitType(int x) : v(x) {}
	ImplicitType(const cxx14::tag<ImplicitType> &o) : v(o.get().v) {}
};

int main()
{
	ImplicitType x(1);
	cxx14::tag<ImplicitType> t = x; // NEG-LINE: tag 构造 explicit，普通左值不能隐式转换
	(void)t;
	return 0;
}

