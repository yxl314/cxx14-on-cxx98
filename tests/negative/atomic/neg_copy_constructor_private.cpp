// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
// 1.1.11 N2 依据：C++98 错误形态边界：拷贝构造私有未定义（C++11+ 为 deleted，C++98 无 `=delete`）。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

// neg_copy_constructor_private.cpp —— atomic 不可拷贝构造
//
// [atomics.types.operations]：atomic<T> 既不可拷贝构造也不可拷贝赋值；
// 本库以私有未定义函数封印（C++98 无 = delete，形制差异、可见行为等价）。
// NEG-EXPECT: private|within this context|no matching constructor|cannot convert

#include <cxx14/atomic/atomic.hpp>

int main()
{
	cxx14::atomic<int> a(1);
	cxx14::atomic<int> b(a); // NEG-LINE: 拷贝构造被封印
	(void)b;
	return 0;
}
