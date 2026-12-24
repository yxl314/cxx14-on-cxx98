// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* N1（C++17 [iterator.range] 非成员 size/empty/data）：C++14 目标基线无
 * std::size（宿主 std 与 GCC 6.4 在 -std=c++14 同样报 not a member of 'std'），
 * 本库 C 类不提供 → 锁定 cxx14::size 名字不存在。替代写法：成员 v.size() 或
 * 迭代器差 c.end() - c.begin()。 */
// NEG-STD: c++14
#include <cxx14/iterator/iterator.hpp>
#include <vector>
// NEG-EXPECT: is not a member of|no member named|has not been declared

int main()
{
	std::vector<int> v(3, 1);
	return (int)cxx14::size(v); // NEG-LINE: C++17 非成员 size 未提供
}
