// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
// 1.1.11 N2 依据：C++11 `atomic_init` 自由函数在 C++98 兼容面不提供；替代为构造/赋值。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

// neg_atomic_init_not_provided.cpp —— atomic_init 不提供
//
// D 类：C++20 移除 atomic_init/ATOMIC_VAR_INIT；本库默认构造给出确定值，
// 初始化直接走构造函数。
// NEG-EXPECT: not declared|not a member|no member named|undeclared identifier

#include <cxx14/atomic/atomic.hpp>

int main()
{
	cxx14::atomic<int> a;
	cxx14::atomic_init(&a, 1); // NEG-LINE: C++20 已移除（D 类不提供）
	return 0;
}
