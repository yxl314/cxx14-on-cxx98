// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* N2（C++98 语言边界；C 类 [iterator.range] 24.7）：`begin/end({...})` 等
 * initializer_list 重载依赖 C++11 的 std::initializer_list 类型与花括号语法，
 * 纯 C++98 不可表达，本库 C 类明确不提供；GCC 6.4 bits/range_access.h 在
 * C++11+ 提供该组重载（C++14 合法）→ 负向锁定 cxx14::initializer_list 与对应
 * range access 重载确实不存在（与伞头 neg_initializer_list_not_provided 同结论）。
 * 替代写法：数组/容器迭代器（cxx14::begin(arr)、v.begin()）；需要花括号初值时
 * 先构造数组或容器再取 range；C++14 代码可用宿主 std::begin({...})。 */
// NEG-STD: c++98
#include <cxx14/iterator/iterator.hpp>

// NEG-EXPECT: initializer_list|has not been declared|is not a member

int main()
{
	// NEG-LINE: C++98 无 initializer_list 类型
	cxx14::initializer_list<int> init;
	return (int)cxx14::begin(init);
}
