// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// neg_unique_ptr_known_bound_array.cpp —— make_unique<T[N]>（已知长度数组）必须
// 被编译期拒绝
//
// 规格来源：GCC 6.4 bits/unique_ptr.h
//     template<typename _Tp, typename... _Args>
//       typename _MakeUniq<_Tp>::__invalid_type
//       make_unique(_Args&&...) = delete;
// C++98 写成 C 省略号重载 + 依赖型静态断言（有明确错误名便于定位）。
// NEG-EXPECT: static_assertion<false>

#include <cxx14/smart_ptr/smart_ptr.hpp>

int main()
{
	cxx14::rvalue<cxx14::unique_ptr<int> > p =
		cxx14::make_unique<int[3]>(); // NEG-LINE: 已知长度数组被禁用
	(void)p;
	return 0;
}
