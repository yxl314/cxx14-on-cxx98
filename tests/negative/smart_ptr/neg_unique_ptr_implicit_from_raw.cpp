// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// neg_unique_ptr_implicit_from_raw.cpp —— unique_ptr 的裸指针构造是 explicit，
// 不允许从裸指针隐式转换（否则 shared_ptr/unique_ptr 重载会互相偷换）
//
// 规格来源：GCC 6.4 bits/unique_ptr.h
//     explicit unique_ptr(pointer __p) noexcept;
// NEG-EXPECT: no viable conversion|non-scalar type .*unique_ptr|conversion from .*int

#include <cxx14/smart_ptr/smart_ptr.hpp>

int main()
{
	cxx14::unique_ptr<int> p = new int(1); // NEG-LINE: 拷贝初始化拒绝 explicit 构造
	(void)p;
	return 0;
}
