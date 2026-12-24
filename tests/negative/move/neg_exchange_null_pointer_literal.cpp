// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* B 类边界（C++14 [utility.exchange] 语义）：泛型 exchange 以 `U&&` 转发新值，
 * 不把整数 0 特判成空指针常量。`std::exchange(p, 0)` 在 C++14 同样因 0 被
 * 推为 int、无法赋给 int* 而编译失败；空指针须写 `nullptr`（正例见
 * tests/cxx14/move/move_cxx14_type_member_attrs_test.cpp）。若未来退化为把 0
 * 吸成默认实参/空指针，本用例将不再失败、NEG-EXPECT 不命中。 */
#include <cxx14/move/move.hpp>

// 1.1.11 N1 依据：C++14 `std::exchange(p, 0)` 同样失败（U 推为 int、无法赋给 int*；GCC 6.4 `bits/move.h:139-148`；宿主对拍 rc=1），0 不冒充空指针常量。
// NEG-STD: c++14
// NEG-EXPECT: invalid conversion|incompatible integer|no matching function|no viable conversion

int main()
{
	int value = 1;
	int* pointer = &value;
	cxx14::exchange(pointer, 0); // NEG-LINE: 0 是 int 新值，不能冒充空指针常量
	return pointer == 0 ? 0 : 1;
}
