// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* C 类（本库移动载体契约）：rvalue<T&> 显式不提供 —— 持有式载体要求对象类型
 * （T& 无法在载体内部就地对齐存储），引用用 tag<T&> 表达，见 tag 契约。
 * 负向证明 cxx14::rvalue<int&> 真的不存在（实例化即编译失败）。 */
// 1.1.11 N2 依据：C++14 无 `rvalue<T&>` 载体；C++98 载体就地 `aligned_storage` 不能持有引用类型；替代写法：`tag<T&>` 表达引用。
#include <cxx14/move/move.hpp>
// NEG-EXPECT: no matching function|no match for|invalid|cannot bind|reference

int main()
{
	int x = 1;
	cxx14::rvalue<int &> bad(x); // NEG-LINE: rvalue<T&> 不提供（载体要求对象类型）
	return bad.empty() ? 0 : 1;
}
