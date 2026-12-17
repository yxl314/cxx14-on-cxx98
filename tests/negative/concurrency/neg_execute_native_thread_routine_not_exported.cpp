// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* 公开面收缩（1.0.3，extra-audit L4）：线程启动例程是 thread 的内部实现，
 * 收进 detail::concurrency，不在 cxx14 顶层可见。 */
// NEG-EXPECT: no member named|is not a member|has not been declared|does not name a type
#include <cxx14/concurrency/concurrency.hpp>

void case_execute_routine_not_at_cxx14_scope()
{
	void *(*__routine)(void *) = &cxx14::execute_native_thread_routine; // NEG-LINE
	(void)__routine;
}
