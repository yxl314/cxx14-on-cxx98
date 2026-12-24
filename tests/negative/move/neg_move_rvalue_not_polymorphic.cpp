// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 1.1.7 属性审查负向证据（C++14）：move 的 rvalue 持有式载体非多态。
// [expr.dynamic.cast] 要求 dynamic_cast 源类型为多态类型；rvalue<T> 公开继承
// tag<T>（无虚函数/虚析构），整体非多态。若未来误加虚函数使转换合法，本用例
// 将不再失败、NEG-EXPECT 不命中。
#include <cxx14/move/move.hpp>

// 1.1.11 N1 依据：C++14 `dynamic_cast` 源类型须多态（[expr.dynamic.cast]/6；宿主非多态类对拍 rc=1）；`rvalue<T>` 公开继承 `tag<T>`、无虚函数（1.1.7 设计），故转换 ill-formed。
// NEG-STD: c++14
// NEG-EXPECT: not polymorphic

int main()
{
	int value = 0;
	cxx14::rvalue<int> holder(value);
	(void)dynamic_cast<void *>(&holder); // NEG-LINE
	return 0;
}
