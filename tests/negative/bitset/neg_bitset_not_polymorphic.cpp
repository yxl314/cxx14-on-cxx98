// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 1.1.11 N1 依据复核（1.1.7 起因属性审查负向用例；C++14 标准模式）。
//
// 契约点：docs/test-contract/bitset.md §3 #4。
// C++14 依据：[bitset] 的 `bitset<N>` 只声明非虚成员；[member.functions]/1
// 只允许增加非虚成员函数签名，不允许新增虚函数或虚基类，故 bitset 无虚
// 函数、非多态。`dynamic_cast<void*>` 要求源类型为多态类型
// （[expr.dynamic.cast]/6）；`&b` 为 `bitset<8>*`，必须被拒绝。GCC 6.4
// `bitset:746-748` 仅私有继承 `_Base_bitset`（无虚成员）；宿主 g++ 15.2.0 /
// clang++ 22.1.2 `-std=c++14` 同拒（`source type is not polymorphic` /
// `'std::bitset<8>' is not polymorphic`）。若未来误加虚函数/虚基类使转换
// 合法，本用例通过、NEG-EXPECT 不命中。
// N 类：N1（C++14 [bitset] 无虚成员与 [expr.dynamic.cast]/6；GCC 6.4 与宿主
// std 均拒绝）。
#include <cxx14/bitset/bitset.hpp>

// NEG-STD: c++14
// NEG-EXPECT: not polymorphic

int main()
{
	cxx14::bitset<8> b;
	(void)dynamic_cast<void *>(&b); // NEG-LINE
	return 0;
}
