// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/iterator/iterator.hpp>
// NEG-EXPECT: no matching function|no type named|no member named|is not a member|has no member

struct BeginOnlyRange
{
	int data[2];
	int* begin() { return data; }
};

int main()
{
	BeginOnlyRange r;
	int* last = cxx14::end(r); // NEG-LINE: 成员-only range 缺 end 成员 → end 无匹配重载
	(void)last;
	return 0;
}

