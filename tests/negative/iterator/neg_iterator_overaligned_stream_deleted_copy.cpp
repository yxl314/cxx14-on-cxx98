// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* N1（A 类语义约束；[istream.iterator] 24.6.1 / GCC 6.4 stream_iterator.h:73）：
 * istream_iterator 的拷贝构造复制 _M_value，要求 T 可复制构造；std/GCC 6.4 对
 * std::istream_iterator 同样在删除拷贝构造时报 use of deleted function。
 * over-aligned 或字面类型并不豁免该要求：alignas(64) 字面类型删除拷贝构造后，
 * 复制 istream_iterator 必须被拒绝。与正向 iterator_cxx14_align_tls_test 的
 * PinnedRead 平凡拷贝断言成对（对齐不改变 CopyConstructible 契约）。
 */
// NEG-STD: c++14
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
