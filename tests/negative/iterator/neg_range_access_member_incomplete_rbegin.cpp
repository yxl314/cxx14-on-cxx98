// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* N1/A 类（[iterator.range] 24.7 / [expr.call]：按值返回不完整类型不可调用）：
 * 成员 rbegin()/rend() 按值返回不完整类型时，cxx14::rbegin/rend 同样必须在
 * 访问器调用处编译失败（GCC 6.4 bits/range_access.h:48 报 return type is
 * incomplete，宿主 std::rbegin 同；与 begin/end、cbegin/cend、crbegin/crend
 * 四组对称；不支持反向访问的 range 不应因不完整类型而「假命中」后产生另一
 * 形态硬错误）。与正向 IteratorCxx14RangeMemberTypes.
 * NonRangeAndMissingMembersStaySfinaeFriendly 的缺失成员 SFINAE 语义成对
 * （缺成员可被探测为 0，不完整返回类型不可）。
 */
// NEG-STD: c++14
#include <cxx14/iterator/iterator.hpp>
// NEG-EXPECT: incomplete

struct incomplete_element;

struct IncompleteReverseRange
{
	int* begin();
	int* end();
	incomplete_element rbegin();
	incomplete_element rend();
};

int main()
{
	IncompleteReverseRange r;
	(void)cxx14::rbegin(r); // NEG-LINE: rbegin() 按值返回不完整类型 → 不可求值
	return 0;
}
