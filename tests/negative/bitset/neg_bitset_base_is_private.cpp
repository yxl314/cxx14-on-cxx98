// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 1.1.10 成员/基类访问控制负向：bitset<N> 以 private 方式继承
// _Base_bitset<WORDS(N)>（布局锁 GCC 6.4 bitset:746-751 的私有基类），
// 外部代码不得把 bitset 指针隐式/显式转换为基类指针。若未来误改为公开
// 继承，本用例将不再失败、NEG-EXPECT 不命中。
#include <cxx14/bitset/bitset.hpp>

// NEG-STD: c++14
// NEG-EXPECT: inaccessible|private base|private member|not allowed|cannot cast

int main()
{
	cxx14::bitset<8> b;
	cxx14::_Base_bitset<1> *p = &b; // NEG-LINE: 私有基类不可转换
	(void)p;
	return 0;
}
