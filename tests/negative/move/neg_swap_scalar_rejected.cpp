// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* B 类边界（文档“已知局限”）：cxx14::swap 的泛型重载只覆盖类/联合类型；
 * 标量请用 std::swap（智能指针内部的 `using std::swap; swap(指针,指针)` 依赖
 * 这一点，若本重载覆盖标量会与 std::swap 二义）。 */
// 1.1.11 N2 依据：C++14 `std::swap(int&, int&)` 合法（宿主对拍 rc=0）；本库 `swap` 只覆盖类/联合类型以避免与 `std::swap` 二义（C 类边界）；替代写法：`std::swap(a, b)` 或手写临时变量。
#include <cxx14/move/move.hpp>
// NEG-EXPECT: no matching function|no match for

int main()
{
	int a = 1;
	int b = 2;
	cxx14::swap(a, b); // NEG-LINE: 标量不在 cxx14::swap 重载面内（用 std::swap）
	return a + b;
}
