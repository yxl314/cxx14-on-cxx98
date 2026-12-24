// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* N2（C++98 语言边界，C++11+ 标准设施）：min/max/minmax 的 initializer_list
 * 重载（[alg.min.max]；GCC 6.4 bits/stl_algo.h:3447/3459/3471）需要花括号实参
 * 语法，C++98 无 initializer_list 类型、无法书写/模拟；本库只提供两值版本。
 * 替代写法：两值 min/max/minmax 或手写循环/数组。花括号实参清单下模板推导
 * 失败（no matching function），证明 initializer_list 重载未提供。
 * 宿主 std C++14 对照：std::min({a,b,c}) 合法（编译通过）。 */
#include <cxx14/algorithm/algorithm.hpp>

// NEG-STD: c++14
// NEG-EXPECT: no matching function|no match for

int main()
{
	int a = 1, b = 2, c = 3;
	int v = cxx14::min({a, b, c}); // NEG-LINE: 花括号实参清单（initializer_list 重载）未提供
	(void)cxx14::max({a, b, c});
	(void)cxx14::minmax({a, b, c});
	return v;
}
