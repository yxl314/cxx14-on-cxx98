// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
// 1.1.11 N1 依据：C++14 明确禁止/标准行为；GCC 6.4 与宿主 std（`-std=c++14`）同拒，保留并补依据。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

// 1.1.7 属性审查负向证据（C++14）：chrono 时钟类型非多态。
// [expr.dynamic.cast] 要求 dynamic_cast 源类型为多态类型；system_clock 派生自
// 仅含静态常量的内部基类、无虚函数/虚析构。若未来误加虚函数使转换合法，
// 本用例将不再失败、NEG-EXPECT 不命中。
#include <cxx14/chrono/chrono.hpp>

// NEG-STD: c++14
// NEG-EXPECT: not polymorphic

int main()
{
	cxx14::chrono::system_clock clk;
	(void)dynamic_cast<void *>(&clk); // NEG-LINE
	return 0;
}
