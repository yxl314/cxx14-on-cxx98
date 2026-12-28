// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/move/move.hpp>
// NEG-EXPECT: forming reference|form a reference|reference to reference|pointer to a reference|no matching function|no match|invalid

int main()
{
	int x = 1;
	(void)cxx14::forward<int&>(x); // NEG-LINE: 引用折叠形态不可表达
	return 0;
}

