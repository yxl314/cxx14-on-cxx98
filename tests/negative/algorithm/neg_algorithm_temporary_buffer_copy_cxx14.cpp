// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// C++14 档（A 类访问控制，1.1.7 复核）：内部类 cxx14::_Temporary_buffer 的
// 拷贝构造/拷贝赋值在 C++14 模式仍为 private 未定义（GCC 6.4 同形），
// C++14 新语言特性（右值引用/移动语义）不改变该访问控制边界。
// 与 C++98 档 neg_algorithm_temporary_buffer_copy.cpp 成对，锁定 NEG-STD: c++14
// 机制下内部类访问控制不回退。
// NEG-STD: c++14
// NEG-EXPECT: is private|within this context|private constructor|cannot access
#include <cxx14/algorithm/algorithm.hpp>

int main()
{
	int data[2] = {1, 2};
	cxx14::_Temporary_buffer<int*, int> first(data, data + 2);
	cxx14::_Temporary_buffer<int*, int> second(first); // NEG-LINE: 拷贝构造 private
	return second.size() == 2 ? 0 : 1;
}
