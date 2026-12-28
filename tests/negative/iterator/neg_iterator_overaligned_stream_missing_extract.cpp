// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/iterator/iterator.hpp>
#include <sstream>
// NEG-EXPECT: no match for|no viable|invalid operands|no operator|cannot convert

struct PinnedNoExtract
{
	int value;

	PinnedNoExtract() : value(0) {}
};

int main()
{
	std::istringstream in("1");
	cxx14::istream_iterator<PinnedNoExtract> it(in); // NEG-LINE: 无 operator>> 的元素类型，istream_iterator 流构造必须失败（2.0.0：去 alignas/constexpr 探针，缺提取运算判定不变）
	(void)it;
	return 0;
}
