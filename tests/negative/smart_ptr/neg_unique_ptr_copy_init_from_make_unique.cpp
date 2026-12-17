// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// neg_unique_ptr_copy_init_from_make_unique.cpp —— 工厂结果的 copy-init 形态
// 必须是编译错误（这是 C++98 的固有限制，不是实现缺陷）
//
// 规格来源：C++98 8.5/14：copy-initialization 允许至多一次用户定义转换，
// 但转换得到的 T 纯右值仍要求 T 的拷贝构造可访问（即便拷贝被省略）。
// unique_ptr 的拷贝构造私有，因此
//     unique_ptr<X> p = make_unique<X>(...)      // 必须失败
//     unique_ptr<X> p(make_unique<X>(...));      // 合法（直接初始化）
//     rvalue<unique_ptr<X> > w = make_unique<X>(); // 合法（存包装）
// 三种形态在 docs/cxx14兼容说明.md 里有完整矩阵。
// NEG-EXPECT: private|deleted|no viable conversion|cannot convert

#include <cxx14/smart_ptr/smart_ptr.hpp>

int main()
{
	cxx14::unique_ptr<int> p = cxx14::make_unique<int>(1); // NEG-LINE
	(void)p;
	return 0;
}
