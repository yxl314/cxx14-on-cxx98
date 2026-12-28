// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/iterator/iterator.hpp>
// NEG-EXPECT: no matching function|too few arguments|candidate expects|requires [0-9]+ argument|not enough arguments

int main()
{
	int __a[4] = {1, 2, 3, 4};
	int* __p = __a;
	cxx14::advance(__p); // NEG-LINE: advance 的 n 无默认实参，单参调用必须失败
	return 0;
}

