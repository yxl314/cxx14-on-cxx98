// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/move/move.hpp>

// NEG-EXPECT: no matching function|no match for|no type named

struct movable_marker
{
	int value;
	movable_marker(int v = 0) : value(v) { }
	movable_marker(const movable_marker& other) : value(other.value) { }
	movable_marker& operator=(const movable_marker& other)
	{ value = other.value; return *this; }
};

int main()
{
	movable_marker target(1);
	int other = 2;
	cxx14::tag<int> mismatched_tag(other);
	cxx14::exchange(target, mismatched_tag); // NEG-LINE: 新值标签类型与目标不匹配
	return target.value;
}

