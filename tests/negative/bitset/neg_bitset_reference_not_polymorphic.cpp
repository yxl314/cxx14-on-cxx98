// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 转换合法，本用例通过、NEG-EXPECT 不命中。
#include <cxx14/bitset/bitset.hpp>

// NEG-EXPECT: not polymorphic

int main()
{
	cxx14::bitset<8> b;
	cxx14::bitset<8>::reference r = b[0];
	(void)dynamic_cast<void *>(&r); // NEG-LINE
	return 0;
}

