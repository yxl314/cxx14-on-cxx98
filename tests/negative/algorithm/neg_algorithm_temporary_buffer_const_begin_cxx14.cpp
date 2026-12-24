// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// C++14 档（A 类成员函数限定，1.1.10 复核）：内部类 cxx14::_Temporary_buffer 的
// begin()/end() 保持非 const 成员（GCC 6.4 bits/stl_tempbuf.h 同形；只读成员
// size()/requested_size() 才是 const）。const 对象上调用 begin() 必须编译失败，
// 防止未来误加 const 重载/误改限定而扩大接口。
// NEG-STD: c++14
// NEG-EXPECT: discards qualifiers|not viable|not marked const|passing .* as .*this. argument
#include <cxx14/algorithm/algorithm.hpp>

int main()
{
	int data[2] = {1, 2};
	const cxx14::_Temporary_buffer<int*, int> buf(data, data + 2);
	int* first = buf.begin(); // NEG-LINE: begin() 非 const，const 对象不可调用
	return first == 0 ? 0 : (buf.size() == 2 ? 0 : 1);
}
