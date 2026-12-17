// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// neg_unique_ptr_copy_ctor.cpp —— unique_ptr 的拷贝构造必须被拒绝
//
// 规格来源：GCC 6.4 bits/unique_ptr.h
//     unique_ptr(const unique_ptr&) = delete;
// C++98 用「private 声明 + 不定义」替代 = delete，所以这里期望的是
// 「不可访问」类错误（GCC 4.4 / GCC 15 / Clang 都能命中）。
// NEG-EXPECT: private|deleted

#include <cxx14/smart_ptr/smart_ptr.hpp>

int main()
{
	cxx14::unique_ptr<int> a(new int(1));
	cxx14::unique_ptr<int> b(a); // NEG-LINE: 拷贝构造被禁用
	(void)b;
	return 0;
}
