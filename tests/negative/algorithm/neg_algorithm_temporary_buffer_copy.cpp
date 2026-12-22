// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// C++98 档（A 类访问控制）：内部类 cxx14::_Temporary_buffer 拷贝封印——
// 拷贝构造/拷贝赋值均 private 未定义（GCC 6.4 bits/stl_tempbuf.h 同形）。
// 1.1.3 曾以 tmp 探针验证；1.1.7 内部类/访问控制审计把证据落库，供
// run_negative_tests 复算。公开算法不暴露可拷贝的 _Temporary_buffer。
// NEG-EXPECT: is private|within this context|private constructor|cannot access
#include <cxx14/algorithm/algorithm.hpp>

int main()
{
	int data[2] = {1, 2};
	cxx14::_Temporary_buffer<int*, int> first(data, data + 2);
	cxx14::_Temporary_buffer<int*, int> second(first); // NEG-LINE: 拷贝构造 private
	return second.size() == 2 ? 0 : 1;
}
