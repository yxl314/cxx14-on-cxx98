// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// C++98 档（A 类访问控制，1.1.10 复核）：内部类 cxx14::_Temporary_buffer 的
// 拷贝赋值运算符在 C++98 模式仍为 private 未定义（GCC 6.4 bits/stl_tempbuf.h
// 同形；本库返回 _Temporary_buffer& 而非 void，但访问级一致）。
// 与 neg_algorithm_temporary_buffer_copy.cpp（拷贝构造）互补，锁定赋值入口
// 同样被封印，算法实现只能经构造/析构使用缓冲。
// NEG-EXPECT: is private|private member|within this context|cannot access
#include <cxx14/algorithm/algorithm.hpp>

int main()
{
	int data[2] = {1, 2};
	cxx14::_Temporary_buffer<int*, int> first(data, data + 2);
	cxx14::_Temporary_buffer<int*, int> second(data, data + 2);
	second = first; // NEG-LINE: 拷贝赋值 private
	return second.size() == 2 ? 0 : 1;
}
