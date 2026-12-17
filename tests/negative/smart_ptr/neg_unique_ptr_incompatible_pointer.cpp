// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// neg_unique_ptr_incompatible_pointer.cpp —— unique_ptr<A> 不能从 B* 构造
//
// 规格来源：GCC 6.4 bits/unique_ptr.h
//   explicit unique_ptr(pointer __p) noexcept;  // pointer = A*
// 要求 B* 能隐式转 A*；无关类型必须编译失败。
// NEG-EXPECT: no matching function|no matching constructor
#include <cxx14/smart_ptr/smart_ptr.hpp>
struct A { int a; };
struct B { int b; };
int main()
{
	cxx14::unique_ptr<A> p(new B); // NEG-LINE: 不兼容裸指针
	return 0;
}
