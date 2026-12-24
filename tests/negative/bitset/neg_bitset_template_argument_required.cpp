// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 1.1.11 N1 依据复核（1.1.10 起模板属性负向用例；C++14 标准模式）。
//
// 契约点：docs/test-contract/bitset.md §3 #12。
// C++14 依据：[bitset] 的类模板声明为 `template<size_t N> class bitset;`，
// 模板形参 N 没有默认实参（[bitset] 概要）；`bitset<>` 缺模板实参列表
// 必须报错。GCC 6.4 `bitset:746-748` `template<size_t _Nb> class bitset` 同形；
// 宿主 g++ 15.2.0 / clang++ 22.1.2 `-std=c++14` 同拒（`wrong number of
// template arguments (0, should be 1)` / `too few template arguments for
// class template 'bitset'`）。若未来误给 N 加默认实参，本用例通过。
// N 类：N1（C++14 [bitset] 形参 N 无默认实参；GCC 6.4 与宿主 std 均拒绝）。
#include <cxx14/bitset/bitset.hpp>

// NEG-STD: c++14
// NEG-EXPECT: wrong number of template arguments|too few template arguments|template argument

int main()
{
	cxx14::bitset<> b; // NEG-LINE: _Nb 无默认实参，缺少模板实参
	(void)b;
	return 0;
}
