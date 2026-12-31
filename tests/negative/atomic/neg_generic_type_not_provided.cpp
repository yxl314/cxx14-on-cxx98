// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 1.1.11 N2 依据：C++20 泛型 `atomic<T>` 接口；C++14 不要求、C++98 不可表达。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

// NEG-EXPECT: incomplete type|undefined template|invalid use of incomplete

#include <cxx14/atomic/atomic.hpp>

struct NotTrivial
{
	NotTrivial() { }
	NotTrivial(const NotTrivial &) { }
	int value;
};

int main()
{
	cxx14::atomic<NotTrivial> a; // NEG-LINE: 泛型 atomic<T> 未提供
	(void)a;
	return 0;
}

