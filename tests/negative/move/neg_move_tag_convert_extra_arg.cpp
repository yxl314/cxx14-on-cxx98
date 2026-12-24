// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* 1.1.9 P0（move）：tag<Base> 的转换构造把约束写在模板默认实参上；C++14 对应式
 * `Base&& r(std::move(d), 0)` 被标准拒绝，越权第二实参 `(tag<Derived>(d), 0)`
 * 不得被默认实参吸收。 */
// 1.1.11 N1 依据：C++14 参照式 `Base&& r(std::move(d), 0)` 被标准拒绝（[dcl.init.ref]；宿主对拍 rc=1）；`tag` 转换构造不得借默认实参吸收越权第二实参（1.1.9 P0）。
// NEG-STD: c++14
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
	cxx14::tag<base> t(td, 0);  // NEG-LINE
	return t.get().value;
}
// NEG-EXPECT: no matching function|no matching constructor|no known conversion|cannot convert
