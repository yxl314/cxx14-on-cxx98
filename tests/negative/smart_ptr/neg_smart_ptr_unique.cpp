// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// shared_ptr::unique() 属 D 类（不提供）——1.1.11 负向修订：N2（保留）
//
// 规格来源：C++14 [util.smartptr.shared.obs]/1 确有 `bool unique() const noexcept`
// （C++17 弃用、C++20 移除）；本库按「D 类不提供废弃/移除接口」政策删除该成员。
// 1.1.11 判为 N2：C++14 合法接口，但属库明确的 D 类政策不提供面（非标准要求拒绝）；
// 替代写法：`p.use_count() == 1`。对 unique() 的任何调用必须编译失败。
// NEG-STD: c++14
// NEG-EXPECT: no member named|has no member|is not a member

#include <cxx14/smart_ptr/smart_ptr.hpp>

int main()
{
	cxx14::shared_ptr<int> p(new int(1));
	bool u = p.unique(); // NEG-LINE: shared_ptr::unique() 不提供
	(void)u;
	(void)p;
	return 0;
}
