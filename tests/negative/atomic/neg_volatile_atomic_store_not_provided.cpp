// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// volatile 原子操作不提供（D 类）：C++20 起 volatile 原子操作被弃用/移除；本库成员
// 函数无 volatile 版本，volatile atomic<T> 上调用 store 必须编译失败（防止误用无同步
// 保证的访问）。
// NEG-EXPECT: no matching function|discards.*qualifier|no viable|cannot convert|is not marked const|is not marked volatile

#include <cxx14/atomic/atomic.hpp>

int main()
{
	volatile cxx14::atomic<int> a(0);
	a.store(1); // NEG-LINE: 成员非 volatile（volatile 原子操作不提供）
	return 0;
}
