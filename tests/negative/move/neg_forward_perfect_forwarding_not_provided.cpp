// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* C 类边界（契约 move#26）：`cxx14::forward<T>` 只提供 tag/rvalue/裸左值三个
 * 受限入口（契约 #19），不提供 C++14 任意 cv/引用组合的完美转发。显式
 * `forward<int&>(x)` 需要引用折叠（const P& 且 P=int&）→ C++98 语言不可表达
 * （forming reference to reference）。本负向用例锁定“任意类型完美转发确实不提供”。 */
// 1.1.11 N2 依据：C++14 `std::forward<int&>(x)` 合法（[forward]；宿主对拍 rc=0）；C++98 无引用折叠，本库只提供 tag/rvalue/裸左值单跳入口（C 类 #26）；替代写法：`tag<T>`/`rvalue<T>`/裸左值入口。
#include <cxx14/move/move.hpp>
// NEG-EXPECT: forming reference|form a reference|reference to reference|pointer to a reference|no matching function|no match|invalid

int main()
{
	int x = 1;
	(void)cxx14::forward<int&>(x); // NEG-LINE: 引用折叠形态不可表达
	return 0;
}
