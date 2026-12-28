// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 将不再失败、NEG-EXPECT 不命中。
#include <cxx14/move/move.hpp>

// NEG-EXPECT: not polymorphic

int main()
{
	int value = 0;
	cxx14::rvalue<int> holder(value);
	(void)dynamic_cast<void *>(&holder); // NEG-LINE
	return 0;
}

