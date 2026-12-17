// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 负向用例：shared_ptr 只能接管 unique_ptr 右值，不能从左值“拷贝”所有权。
// C++98 移植用 rvalue<unique_ptr<T> > 表示右值来源；左值必须编译失败，
// 否则两个智能指针会同时认为自己拥有对象。
// NEG-EXPECT: no matching function|no matching constructor
#include <cxx14/smart_ptr/smart_ptr.hpp>
int main()
{
	cxx14::unique_ptr<int> u(new int(1));
	cxx14::shared_ptr<int> sp(u); // NEG-LINE: 左值 unique_ptr 不能被接管
	return sp.use_count();
}
