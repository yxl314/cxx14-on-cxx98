// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 1.1.10 成员访问控制负向：bitset<N>::reference 的 (bitset&, size_t)
// 构造函数为 private（1.1.3 修复；GCC 6.4 bitset:809 为公开历史扩展，
// 本库按标准代理语义不对外暴露），外部代码不得直接构造位代理；代理只能
// 经 operator[] 产生（既有 neg_bitset_reference_default_ctor 覆盖默认构造）。
#include <cxx14/bitset/bitset.hpp>

// NEG-STD: c++14
// NEG-EXPECT: private|inaccessible|protected|cannot access|within this context

int main()
{
	cxx14::bitset<8> b;
	cxx14::bitset<8>::reference r(b, 0); // NEG-LINE: reference(bitset&, size_t) 私有
	(void)r;
	return 0;
}
