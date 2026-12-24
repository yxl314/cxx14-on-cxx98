// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
// 1.1.11 N2 依据：C++11 `kill_dependency` 自由函数在 C++98 兼容面不提供；C++14 合法但载体不提供。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

// neg_kill_dependency_not_provided.cpp —— kill_dependency 不提供
//
// C 类：kill_dependency 只配合 memory_order_consume 有意义，本库无弱序模型，
// 故 [atomics.order] 的 kill_dependency 不提供。
// NEG-EXPECT: not declared|not a member|no member named|undeclared identifier

#include <cxx14/atomic/atomic.hpp>

int main()
{
	int x = 0;
	const int v = cxx14::kill_dependency(x); // NEG-LINE
	(void)v;
	return 0;
}
