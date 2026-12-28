// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/iterator/iterator.hpp>
#include <sstream>
// NEG-EXPECT: is private|call to deleted constructor|use of deleted function|has private copy constructor
//   2.0.0 P5 老措辞矩阵：补 Apple clang/libc++（macarm 实测）诊断形态候选。
// NEG-ALLOW-LINE: 18  // GCC 4.4.7 指关键词/声明行（同源关联，非豁免）

struct PinnedNoCopy
{
	int value;

	PinnedNoCopy() : value(0) {}

private:
	PinnedNoCopy(const PinnedNoCopy&);
	PinnedNoCopy& operator=(const PinnedNoCopy&);
};

std::istream &operator>>(std::istream &in, PinnedNoCopy &value)
{
	return in >> value.value;
}

int main()
{
	std::istringstream in("1");
	cxx14::istream_iterator<PinnedNoCopy> it(in);
	cxx14::istream_iterator<PinnedNoCopy> copy(it); // NEG-LINE: 拷贝构造私有的元素类型不可复制 istream_iterator（2.0.0：原 alignas/=delete 非 C++98，改私有拷贝构造表达同一约束）
	(void)copy;
	return 0;
}
