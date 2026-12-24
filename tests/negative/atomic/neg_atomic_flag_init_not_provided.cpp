// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
// 1.1.11 N2 依据：C++20 `atomic_flag::init` 接口；C++14 不要求、C++98 不可表达。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

// ATOMIC_FLAG_INIT 不提供（D 类：C++20 移除该宏；本库 atomic_flag 默认构造
// 即 clear，属文档化差异）。
// NEG-EXPECT: not declared|no member named|undeclared identifier|ATOMIC_FLAG_INIT

#include <cxx14/atomic/atomic.hpp>

int main()
{
	cxx14::atomic_flag f = ATOMIC_FLAG_INIT; // NEG-LINE: 宏不存在（D 类）
	(void)f;
	return 0;
}
