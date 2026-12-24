// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* C 类（C++98 语言边界）：类临时量（纯右值）不能作为 move 实参。C++98 的
 * T& 绑不上临时对象，本库不提供 T&& 入口；这是“移动必须显式作用于左值”
 * 的负向证明（临时对象本身也不需要 move：直接构造/载体交付）。 */
// 1.1.11 N2 依据：C++14 `std::move(TempType(1))` 合法（宿主 std 对拍 rc=0）；C++98 无右值引用、临时对象直接构造即可；替代写法：`rvalue<T>` 载体或直接构造。
#include <cxx14/move/move.hpp>
// NEG-EXPECT: no matching function|no match for|cannot bind|invalid initialization

struct TempType
{
	int v;
	explicit TempType(int x) : v(x) {}
};

int main()
{
	return (int)cxx14::move(TempType(1)).get().v; // NEG-LINE: 临时对象不能作 move 实参
}
