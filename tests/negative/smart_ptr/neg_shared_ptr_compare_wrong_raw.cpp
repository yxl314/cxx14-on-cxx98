// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// neg_shared_ptr_compare_wrong_raw.cpp —— shared_ptr 比较不接受裸指针（无此重载）
//
// 规格来源：C++14 [util.smartptr.shared.cmp]/1-13 只定义 shared_ptr 与 shared_ptr、
// shared_ptr 与 nullptr_t 的两侧比较；没有 shared_ptr 与裸指针的比较重载
// （GCC 6.4 bits/shared_ptr.h 同；旧注释误引 element_type* 形参）。
// `(double*)0` 也不是空指针常量（C++14 [conv.ptr]/1：仅整数字面量 0 或
// std::nullptr_t 纯右值），故 nullptr_t 重载亦不可用；`p == (double*)0`
// 须无匹配运算符（p 不能转 double*）。
// 1.1.11 判为 N1：C++14 标准明确无此比较重载，裸指针比较非法。
// NEG-STD: c++14
// NEG-EXPECT: no match for 'operator=='|invalid operands
#include <cxx14/smart_ptr/smart_ptr.hpp>
int main()
{
	cxx14::shared_ptr<int> p;
	return p == (double*)0 ? 1 : 0; // NEG-LINE: 不兼容裸指针
}
