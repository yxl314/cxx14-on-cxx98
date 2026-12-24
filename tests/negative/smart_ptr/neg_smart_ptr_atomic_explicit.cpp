// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 规格来源：C++14 [util.smartptr.shared.atomic] 提供 atomic_load_explicit 等
// `*_explicit` 函数；本库按单序政策不提供 memory_order 类型与全部 `*_explicit`
// 版本（C 类）。
// 1.1.11 判为 N2：C++14 合法接口，但属库政策不提供面（非标准要求拒绝）；
// 替代写法：非 explicit 形态（恒 seq_cst），如 `cxx14::atomic_load(&p)`。
// NEG-STD: c++14
// NEG-EXPECT: is not a member|no member named|no matching function

#include <cxx14/smart_ptr/smart_ptr.hpp>

int main()
{
	cxx14::shared_ptr<int> p(new int(1));
	cxx14::shared_ptr<int> q =
		cxx14::atomic_load_explicit(&p, 0); // NEG-LINE: *_explicit 面已删除
	(void)q;
	return 0;
}
