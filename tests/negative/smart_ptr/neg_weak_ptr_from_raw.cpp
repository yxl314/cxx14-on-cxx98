// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// weak_ptr 不能从裸指针构造：libstdc++ 的 weak_ptr 只有接收
// shared_ptr/weak_ptr 的构造，没有 T* 构造（观察裸指针前须先变成
// shared_ptr，所有权语义才明确）。
// NEG-EXPECT: no matching function|no matching constructor
#include <cxx14/smart_ptr/smart_ptr.hpp>
int main()
{
	int* raw = new int(1);
	cxx14::weak_ptr<int> w(raw); // NEG-LINE: weak_ptr 没有裸指针构造
	delete raw;
	return 0;
}
