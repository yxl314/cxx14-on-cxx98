// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* B 类边界（1.1.10 泛型入口的标签排除）：tag/rvalue 新值不得被泛型入口
 * 当作普通 U&& 实参吸收，必须仍由载体入口 `exchange(T&, const tag<T>&)`
 * 处理；新值标签类型与目标不匹配（tag<int> 配 Mv&）时，泛型入口按
 * `exchange_is_tag_arg<U>` SFINAE 淘汰、载体入口类型不符，最终无匹配。
 * 若未来泛型入口吞下任意 tag 实参，本用例将不再失败。 */
#include <cxx14/move/move.hpp>

// 1.1.11 N1 依据：C++14 `std::exchange` 要求新值可赋给目标（[utility.exchange]；宿主对拍 rc=1）；tag/rvalue 新值被泛型入口排除、错配标签无匹配。
// NEG-STD: c++14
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
