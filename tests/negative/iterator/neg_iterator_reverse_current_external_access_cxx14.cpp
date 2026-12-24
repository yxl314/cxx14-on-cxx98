// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* N1（C++14 档；[reverse.iterator] 24.5.1.1：protected: Iterator current 是标准
 * 成员；GCC 6.4 bits/stl_iterator.h:97 同）：reverse_iterator::current 只对派生
 * 类开放；std/GCC 6.4 在 C++14 同样报 is protected within this context，C++14
 * 严格档下外部访问必须被拒绝。与正向测试
 * IteratorCxx14VirtualFinal.DerivedAdaptersReuseProtectedStateAndStreamsStayUsable
 * （FinalReverseAccess 读取 this->current）成对。
 */
// NEG-STD: c++14
#include <cxx14/iterator/iterator.hpp>
// NEG-EXPECT: is protected|protected member|within this context

int main()
{
	int values[2] = {1, 2};
	cxx14::reverse_iterator<int*> rev(values + 2);
	int* p = rev.current; // NEG-LINE: C++14 档外部访问 protected current 仍被拒绝
	(void)p;
	return 0;
}
