// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// NEG-EXPECT: no matching function|no matching constructor|no known conversion|cannot convert
#include <cxx14/move/move.hpp>

struct base
{
	int value;
	explicit base(int v = 0) : value(v) { }
};

struct derived : base
{
	int extra;
	explicit derived(int v = 0, int e = 0) : base(v), extra(e) { }
};

int main()
{
	derived d(3, 1);
	cxx14::tag<derived> td(d);
	cxx14::tag<base> t(td, 0); // NEG-LINE: tag 无「附加实参转换构造」重载，多余实参必须无匹配（2.0.0：nullptr_t 实参改整型 0，判定不变）
	return t.get().value;
}
