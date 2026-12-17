// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// neg_shared_ptr_implicit_from_raw.cpp —— shared_ptr 的裸指针构造是 explicit
//
// 规格来源：GCC 6.4 bits/shared_ptr.h
//     template<typename _Yp> explicit shared_ptr(_Yp* __p);
// NEG-EXPECT: no viable conversion|non-scalar type .*shared_ptr|conversion from .*int

#include <cxx14/smart_ptr/smart_ptr.hpp>

int main()
{
	cxx14::shared_ptr<int> p = new int(1); // NEG-LINE: 拷贝初始化拒绝 explicit 构造
	(void)p;
	return 0;
}
