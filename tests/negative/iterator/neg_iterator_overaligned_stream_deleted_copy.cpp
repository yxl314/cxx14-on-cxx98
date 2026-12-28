// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/iterator/iterator.hpp>
#include <sstream>
// NEG-EXPECT: deleted|call to deleted constructor

struct alignas(64) PinnedNoCopy
{
	int value;

	constexpr PinnedNoCopy() : value(0) {}
	PinnedNoCopy(const PinnedNoCopy &) = delete;
	PinnedNoCopy &operator=(const PinnedNoCopy &) = delete;
};

std::istream &operator>>(std::istream &in, PinnedNoCopy &value)
{
	return in >> value.value;
}

int main()
{
	std::istringstream in("1");
	cxx14::istream_iterator<PinnedNoCopy> it(in);
// NEG-LINE: 删除拷贝构造的 over-aligned 字面类型不可复制 istream_iterator
	cxx14::istream_iterator<PinnedNoCopy> copy(it);
	(void)copy;
	return 0;
}

