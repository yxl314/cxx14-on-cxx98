// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* 负向测试（A 类访问控制约束；C++14 档）：流迭代器内部状态与 GCC 6.4
 * bits/stream_iterator.h / bits/streambuf_iterator.h 一致为 private
 * （istream_iterator::_M_stream、istreambuf_iterator::_M_sbuf），外部代码不得
 * 直接访问；用户只能经 *、++、==/!=、equal 等公开面操作。若状态被放宽为 public，
 * 本用例编译通过（COMPILED → FAIL），从而锁定封装口径。 */
// NEG-STD: c++14
#include <cxx14/iterator/iterator.hpp>
// NEG-EXPECT: is private|private member|within this context

int main()
{
	cxx14::istream_iterator<int> first;
	cxx14::istream_iterator<int> second;
	(void)first;
	int* p = second._M_stream; // NEG-LINE: private 状态不得被外部代码访问
	(void)p;
	return 0;
}
