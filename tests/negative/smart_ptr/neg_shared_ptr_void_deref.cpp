// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// neg_shared_ptr_void_deref.cpp —— shared_ptr<void> 不能解引用
//
// 规格来源：GCC 6.4 bits/shared_ptr.h
//   element_type& operator*() const noexcept;
// 对 void 形成 void& 是非法的；C++11 标准里 shared_ptr<void> 只用于持有
// 类型擦除的所有权，不提供解引用语义。
// NEG-EXPECT: void value not ignored|not a pointer-to-object|cannot initialize a variable of type 'int' with an rvalue of type
#include <cxx14/smart_ptr/smart_ptr.hpp>
int main()
{
	cxx14::shared_ptr<void> p;
	int x = *p; // NEG-LINE: void 不能被解引用
	return x;
}
