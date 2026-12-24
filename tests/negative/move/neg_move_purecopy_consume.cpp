// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* B 类边界：纯拷贝类型（无 tag 移动构造）没有消费 tag 的入口，
 * `T d(cxx14::move(x))` 编译失败而不会静默拷贝 —— 这类类型请直接传左值。 */
// 1.1.11 N2 依据：C++14 `T y(std::move(x))` 对纯拷贝类型走拷贝构造合法（宿主对拍 rc=0）；本库 `tag` 消费端要求 tag 构造入口，纯拷贝类型无入口；替代写法：直接传左值拷贝。
#include <cxx14/move/move.hpp>
// NEG-EXPECT: no matching function|no match for|no viable conversion|cannot convert|no matching constructor

struct PureCopy
{
	int v;
	explicit PureCopy(int x) : v(x) {}
	PureCopy(const PureCopy &o) : v(o.v) {}
};

int main()
{
	PureCopy x(1);
	PureCopy y(cxx14::move(x)); // NEG-LINE: 纯拷贝类型无 tag 消费入口（不会静默拷贝）
	return y.v;
}
