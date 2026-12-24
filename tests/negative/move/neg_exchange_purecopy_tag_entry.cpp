// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* B 类边界：纯拷贝类型不能用 exchange 的 tag 入口
 * （`exchange(a, cxx14::move(b))`）—— 该入口要求 T 有 tag 移动赋值；纯拷贝
 * 类型请用 `exchange(a, b)` 拷贝入口。 */
// 1.1.11 N2 依据：C++14 `std::exchange(a, std::move(b))` 对纯拷贝类型可行（宿主对拍 rc=0）；本库 `exchange(T&, const tag<T>&)` 要求 tag 移动赋值；替代写法：拷贝入口 `exchange(a, b)`。
#include <cxx14/move/move.hpp>
// NEG-EXPECT: no matching function|no match for|no viable conversion|cannot convert|no viable overloaded

struct PureCopy2
{
	int v;
	explicit PureCopy2(int x) : v(x) {}
	PureCopy2(const PureCopy2 &o) : v(o.v) {}
	PureCopy2 &operator=(const PureCopy2 &o)
	{
		v = o.v;
		return *this;
	}
};

int main()
{
	PureCopy2 a(1);
	PureCopy2 b(2);
	cxx14::rvalue<PureCopy2> old = cxx14::exchange(a, cxx14::move(b)); // NEG-LINE: tag 入口要求 tag 移动赋值
	(void)old;
	return 0;
}
