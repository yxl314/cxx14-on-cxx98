// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 1.1.7 属性审查负向证据（C++14）：move 的 tag<void> 占位不可构造。
// tag<void> 是 void 惰性特化占位（无对象可标记），默认构造有意声明为 private，
// 以免被任何“标记 void 对象”的调用点使用。若未来误公开其构造，本用例将不再
// 失败、NEG-EXPECT 不命中。
#include <cxx14/move/move.hpp>

// NEG-STD: c++14
// NEG-EXPECT: is private within this context|calling a private constructor

int main()
{
	cxx14::tag<void> placeholder; // NEG-LINE
	return 0;
}
