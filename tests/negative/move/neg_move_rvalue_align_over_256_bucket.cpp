// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 堆壳（只存指针）或静默截断对齐值，本用例将不再失败、NEG-EXPECT 不命中。
#include <cxx14/move/move.hpp>

// NEG-EXPECT: incomplete type|implicit instantiation of undefined template|undefined template

struct alignas(512) Over512
{
	long long value;
	Over512() : value(0) {}
};

int main()
{
	Over512 obj;
	cxx14::rvalue<Over512> holder(obj); // NEG-LINE: 超 256 对齐桶必须在载体实例化期拒绝
	return holder.get().value == 0 ? 0 : 1;
}

