// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 不能从「不兼容类型的裸指针」构造 shared_ptr：GCC 6.4 bits/shared_ptr.h 的模板
// 构造函数 `template<typename _Yp, ...> explicit shared_ptr(_Yp* __p)`
// 要求 _Yp* 能隐式转换到 element_type*；double* 到 int* 不成立。
// NEG-EXPECT: cannot convert .*double\s*\*|lvalue of type 'double\s*\*'

#include <cxx14/smart_ptr/smart_ptr.hpp>

int main()
{
	cxx14::shared_ptr<int> p(new double(1.5)); // NEG-LINE: 指针类型不兼容
	(void)p;
	return 0;
}
