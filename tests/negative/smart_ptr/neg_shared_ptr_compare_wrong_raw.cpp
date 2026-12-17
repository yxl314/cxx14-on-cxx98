// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// neg_shared_ptr_compare_wrong_raw.cpp —— shared_ptr<T> 只能与可转换为
// element_type* 的裸指针比较，不兼容指针必须拒绝
//
// 规格来源：GCC 6.4 bits/shared_ptr.h 的比较运算符
//   template<typename _Tp, typename _Lp> bool operator==(const shared_ptr<_Tp, _Lp>&, typename shared_ptr<_Tp>::element_type*);
// 形参类型固定为 element_type*，double* 不能隐式转 int*。
// NEG-EXPECT: no match for 'operator=='|invalid operands
#include <cxx14/smart_ptr/smart_ptr.hpp>
int main()
{
	cxx14::shared_ptr<int> p;
	return p == (double*)0 ? 1 : 0; // NEG-LINE: 不兼容裸指针
}
