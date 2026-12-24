// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* 1.1.9 B 类边界（move）：无继承关系的 tag<Other> 不得转换为 tag<Base>
 * （is_convertible<Other*, Base*> 为假，转换构造应被 SFINAE 删除）。 */
// 1.1.11 N1 依据：C++14 参照式 `Base&& r(std::move(o))` 对无继承关系类型无匹配（[dcl.init.ref]；宿主对拍 rc=1）；`tag<Other>` 不得转换为 `tag<Base>`（SFINAE 删除）。
// NEG-STD: c++14
#include <cxx14/move/move.hpp>

struct base
{
	int value;
	explicit base(int v = 0) : value(v) { }
};

struct other
{
	int w;
	explicit other(int x = 0) : w(x) { }
};

int main()
{
	other o(3);
	cxx14::tag<other> to(o);
	cxx14::tag<base> t(to);  // NEG-LINE
	return t.get().value;
}
// NEG-EXPECT: no matching function|no matching constructor|no known conversion|cannot convert
