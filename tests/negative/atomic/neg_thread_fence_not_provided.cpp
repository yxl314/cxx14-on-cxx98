// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// atomic_thread_fence 不提供（C 类：无 memory_order 模型，也就没有
// [atomics.fences] 的独立栅栏接口；原子操作自身即 seq_cst 全栅栏）。
// 需要栅栏语义时使用原子 RMW 操作。
// NEG-EXPECT: not declared|not a member|no member named|undeclared identifier

#include <cxx14/atomic/atomic.hpp>

int main()
{
	cxx14::atomic_thread_fence(); // NEG-LINE: 无独立栅栏接口（C 类）
	return 0;
}
