// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// shared_ptr 原子函数不提供 volatile 重载（1.1.11 由 D 类误判纠正为 N1）
//
// 规格来源：C++14 [util.smartptr.shared.atomic] 的原子自由函数只取
// `const shared_ptr<T>*` / `shared_ptr<T>*`，不含 volatile 重载；
// GCC 6.4 bits/shared_ptr_atomic.h 与宿主 libstdc++ 5.4/6.4/7/9/11/15 同。
// volatile shared_ptr<T>* 无法转成 const shared_ptr<T>*，调用必须编译失败。
// 原注释误称「C++20 废弃形态不模拟」；实际上 C++14 本就不存在 volatile 重载。
// NEG-STD: c++14
// NEG-EXPECT: no matching function|invalid conversion|discards qualifiers

#include <cxx14/smart_ptr/smart_ptr.hpp>

int main()
{
	cxx14::shared_ptr<int> p(new int(1));
	volatile cxx14::shared_ptr<int>* vp = &p;
	cxx14::shared_ptr<int> q = cxx14::atomic_load(vp); // NEG-LINE: 无 volatile 重载
	(void)q;
	return 0;
}
