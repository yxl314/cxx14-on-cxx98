// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 1.1.11 N1 依据复核（1.1.10 起类型属性负向用例；C++14 标准模式）。
//
// 契约点：docs/test-contract/bitset.md §3 #11。
// C++14 依据：[bitset.cons] 要求 `constexpr bitset() noexcept;` 与
// `constexpr bitset(unsigned long long) noexcept;` 等用户提供构造函数
// （非拷贝/移动/默认的特殊成员不能默认定义）；[dcl.init.aggr]/1 的聚合
// 定义要求“无用户提供、显式或继承的构造函数、无私有/保护基类”。GCC 6.4
// `bitset:746-752` 私有继承 `_Base_bitset` 且有 `private:` 成员与用户声明构造
//（`:861/:866`），故非聚合，
// `{1UL, 2UL}` 聚合初始化必须被拒绝；宿主 g++ 15.2.0 / clang++ 22.1.2
// `-std=c++14` 同拒（`could not convert '{1, 2}' ... to 'std::bitset<8>'` /
// `no matching constructor for initialization`）。若未来退化为聚合，本用例
// 通过、NEG-EXPECT 不命中。
// N 类：N1（C++14 [bitset.cons]/[dcl.init.aggr]/1；GCC 6.4 与宿主 std 均
// 拒绝）。
#include <cxx14/bitset/bitset.hpp>

// NEG-STD: c++14
// NEG-EXPECT: no matching|too many initializers|excess elements|could not convert|cannot convert|conversion

int main()
{
	cxx14::bitset<8> b = {1UL, 2UL}; // NEG-LINE: bitset 非聚合且无二参构造
	(void)b;
	return 0;
}
