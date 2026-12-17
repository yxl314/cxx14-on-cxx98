// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* C 类（C++11 [iterator.range] initializer_list 重载）：C++98 无 initializer_list
 * 语法/类型，本库不提供 → 负向锁定该组 range access 重载确实不存在
 * （与伞头 neg_initializer_list_not_provided 同一结论，此处聚焦 iterator 模块）。 */
#include <cxx14/iterator/iterator.hpp>

// NEG-EXPECT: initializer_list|has not been declared|is not a member

int main()
{
	// NEG-LINE: C++98 无 initializer_list 类型
	cxx14::initializer_list<int> init;
	return (int)cxx14::begin(init);
}
