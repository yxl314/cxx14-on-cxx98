// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* B 类边界（docs/cxx14模拟-02-STL.md §3）：算法版 move 用 tag<T> 载体搬运元素，
 * 只支持实现了 tag 移动赋值的类类型；普通可拷贝类类型没有 tag 入口 → 诚实编译
 * 失败（标准 C++14 的 move 对任意类类型合法，本库文档化差异）。 */
#include <cxx14/algorithm/algorithm.hpp>

// NEG-EXPECT: no matching function|no match for .operator=|no viable overloaded

struct PlainCopyable
{
	int v;
};

int main()
{
	PlainCopyable src[1];
	PlainCopyable dst[1];
	cxx14::move(src, src + 1, dst); // NEG-LINE: 无 tag 移动赋值的类类型不可 move
	return 0;
}
