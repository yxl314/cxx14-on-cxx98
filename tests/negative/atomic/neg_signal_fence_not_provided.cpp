// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// C 类：同 thread_fence，[atomics.fences] 的 signal fence 不在本库公开面。
// NEG-EXPECT: not declared|not a member|no member named|undeclared identifier

#include <cxx14/atomic/atomic.hpp>

int main()
{
	cxx14::atomic_signal_fence(); // NEG-LINE: 无 signal fence（C 类）
	return 0;
}
