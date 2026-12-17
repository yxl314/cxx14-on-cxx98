// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* C 类（C++11 新增 initializer_list 重载）：min/max/minmax 的花括号实参形态
 * 需要 initializer_list（C++98 不可书写/模拟），本库只提供两值版本。
 * 证明三值/initializer_list 形态的名字不存在（不是"提供但语义错误"）。 */
#include <cxx14/algorithm/algorithm.hpp>

// NEG-EXPECT: cannot be used as a function|no matching function|no match for|called object type.*is not a function|is not a function or function pointer

int main()
{
	int a = 1, b = 2, c = 3;
	int v = cxx14::min(a, b, c); // NEG-LINE: initializer_list/三值 min 形态未提供
	(void)cxx14::max(a, b, c);
	(void)cxx14::minmax(a, b, c);
	return v;
}
