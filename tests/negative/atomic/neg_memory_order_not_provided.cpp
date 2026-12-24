// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
// 1.1.11 N2 依据：C++11 `memory_order` 枚举在 C++98 兼容面不提供；C++14 合法但载体不提供。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

// neg_memory_order_not_provided.cpp —— memory_order 枚举/弱序族不提供
//
// C 类：本库单一 seq_cst 强序模型（CXX14_ATOMIC_SEQ_CST_ONLY=1），不提供
// [atomics.order] 的 memory_order 枚举与 memory_order_* 常量；需要弱序的
// 代码必须显式改用其它同步设施（文档化 C 类边界）。
// NEG-EXPECT: not declared|is not a member|no member named|undeclared identifier

#include <cxx14/atomic/atomic.hpp>

int main()
{
	const int order = static_cast<int>(cxx14::memory_order_seq_cst); // NEG-LINE
	(void)order;
	return 0;
}
