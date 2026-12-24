// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
// 1.1.11 N2 依据：C++11 `memory_order` 参数形态在 C++98 兼容面不提供；C++14 合法但载体不提供。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

// neg_store_order_parameter_not_provided.cpp —— 原子操作不接受 order 形参
//
// C 类：单序政策下成员 store/load/exchange 等固定 seq_cst，不带 order 形参；
// 传第二实参必须编译失败（防止用户误以为可用 relaxed/acquire/release）。
// NEG-EXPECT: no matching function|no matching constructor|no viable|cannot convert|too many arguments to function call|no matching member function

#include <cxx14/atomic/atomic.hpp>

int main()
{
	cxx14::atomic<int> a(0);
	a.store(1, 0); // NEG-LINE: store 只有单实参形态（无 order）
	return 0;
}
