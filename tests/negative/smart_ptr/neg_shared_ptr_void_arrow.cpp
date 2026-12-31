// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// NEG-EXPECT: not a pointer-to-object|member reference base type|is not a structure or union
#include <cxx14/smart_ptr/smart_ptr.hpp>
struct A { int m; };
int main()
{
	cxx14::shared_ptr<void> p;
	return p->m; // NEG-LINE: void* 不能用于成员访问
}

