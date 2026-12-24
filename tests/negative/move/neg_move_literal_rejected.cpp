// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* C 类（C++98 语言边界）：裸字面量/临时量不能作为 move 实参 —— C++98 的 T&
 * 无法绑定右值，本库不提供 move(T&&) 重载（B 类边界“移动必须显式”的负向面）。
 * std::move(42) 在 C++14 合法，本库明确拒绝；需要搬临时对象时用载体
 * rvalue<T> 或直接构造。 */
// 1.1.11 N2 依据：C++14 `std::move(42)` 合法（宿主 std 对拍 rc=0），C++98 `T&` 无法绑定右值、本库不提供 `T&&` 入口；替代写法：载体 `rvalue<T>` 或直接构造。
#include <cxx14/move/move.hpp>
// NEG-EXPECT: no matching function|no match for|cannot bind|invalid initialization

int main()
{
	return (int)cxx14::move(42); // NEG-LINE: 字面量不能作 move 实参（C++98 无右值引用）
}
