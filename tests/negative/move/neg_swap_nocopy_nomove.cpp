// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/move/move.hpp>
// NEG-EXPECT: is (private|protected)|within this context|no matching function|no match for|deleted|calling a private constructor

struct NoCopyNoMove
{
	int v;
	explicit NoCopyNoMove(int x) : v(x) {}

private:
	NoCopyNoMove(const NoCopyNoMove &);
	NoCopyNoMove &operator=(const NoCopyNoMove &);
};

int main()
{
	NoCopyNoMove a(1);
	NoCopyNoMove b(2);
	cxx14::swap(a, b); // NEG-LINE: 无可访问拷贝构造/无 tag 移动入口 -> 实例化失败
	return 0;
}

