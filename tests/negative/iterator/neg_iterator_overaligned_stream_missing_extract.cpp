// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* N1（A 类语义约束；[istream.iterator] 24.6.1 / GCC 6.4 stream_iterator.h:121）：
 * 流构造经 _M_read 执行 `in >> value`，要求 T 的流提取可用；std/GCC 6.4 对
 * std::istream_iterator 同样报 no match for 'operator>>'。over-aligned 字面
 * 类型不豁免该要求：无 operator>> 时实例化必须失败。与正向 PinnedRead 流读取
 * 用例成对（对齐只影响地址/布局，不改变流提取约束）。
 */
// NEG-STD: c++14
#include <cxx14/iterator/iterator.hpp>
#include <sstream>
// NEG-EXPECT: no match for|no viable|invalid operands|no operator|cannot convert

struct alignas(64) PinnedNoExtract
{
	int value;

	constexpr PinnedNoExtract() : value(0) {}
};

int main()
{
	std::istringstream in("1");
	// NEG-LINE: over-aligned 字面类型无 operator>>，istream_iterator 流构造必须失败
	cxx14::istream_iterator<PinnedNoExtract> it(in);
	(void)it;
	return 0;
}
