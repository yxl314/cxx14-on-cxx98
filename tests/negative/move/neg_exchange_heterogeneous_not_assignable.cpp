// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* B 类边界（C++14 [utility.exchange]）：泛型入口把新值按 `U&&` 转发给
 * `obj = static_cast<U&&>(new_value)`；目标不可由该新值赋值时，实例化期必须
 * 编译失败（与 std::exchange 要求 MoveAssignable 的失败面一致）。若未来改成
 * 无条件拷贝/丢弃赋值结果，本用例将不再失败。 */
#include <cxx14/move/move.hpp>

// 1.1.11 N1 依据：C++14 `std::exchange(target, 5)` 同样失败（`obj = static_cast<U&&>(new_value)` 不可赋值；宿主对拍 rc=1），泛型转发不解救不可赋值目标。
// NEG-STD: c++14
// NEG-EXPECT: no match for|no viable overloaded|no matching function

struct copy_only_target
{
	int value;
	copy_only_target() : value(0) { }
	copy_only_target(const copy_only_target& other) : value(other.value) { }
	copy_only_target& operator=(const copy_only_target& other)
	{ value = other.value; return *this; }
};

int main()
{
	copy_only_target target;
	cxx14::exchange(target, 5); // NEG-LINE: 5 不能赋给纯拷贝目标
	return target.value;
}
