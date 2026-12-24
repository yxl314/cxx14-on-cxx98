// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
// 1.1.11 N2 依据：C++20 泛型 `atomic<T>` 接口；C++14 不要求、C++98 不可表达。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

// atomic<long double> 必须拒绝：[atomics.types.generic] 的通用特化未提供
// （C 类：C++98 无 trivially-copyable 判定）；且长双精度原子在各平台无统一
// 无锁保证。
// NEG-EXPECT: incomplete type|undefined template|invalid use of incomplete

#include <cxx14/atomic/atomic.hpp>

int main()
{
	cxx14::atomic<long double> a; // NEG-LINE: long double 泛型特化未提供
	(void)a;
	return 0;
}
