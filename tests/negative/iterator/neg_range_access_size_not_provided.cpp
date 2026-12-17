// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* C 类（C++17 [iterator.range]）：非成员 size/empty/data 超出 C++14 目标范围，
 * 本库不提供。本用例证明 cxx14::size 名字不存在（负向：真的没有）。 */
#include <cxx14/iterator/iterator.hpp>
#include <vector>
// NEG-EXPECT: is not a member of|no member named|has not been declared

int main()
{
	std::vector<int> v(3, 1);
	return (int)cxx14::size(v); // NEG-LINE: C++17 非成员 size 未提供
}
