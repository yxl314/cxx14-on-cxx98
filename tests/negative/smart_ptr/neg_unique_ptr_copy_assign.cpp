// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// neg_unique_ptr_copy_assign.cpp —— unique_ptr 的拷贝赋值必须被拒绝
//
// 规格来源：GCC 6.4 bits/unique_ptr.h
//     unique_ptr& operator=(const unique_ptr&) = delete;
// NEG-EXPECT: private|deleted

#include <cxx14/smart_ptr/smart_ptr.hpp>

int main()
{
	cxx14::unique_ptr<int> a(new int(1));
	cxx14::unique_ptr<int> b(new int(2));
	b = a; // NEG-LINE: 拷贝赋值被禁用
	return 0;
}
