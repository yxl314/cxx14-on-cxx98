// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/iterator/iterator.hpp>
// NEG-EXPECT: no template named|was not declared|unknown type name|does not name a type|no member named|not a member of|undeclared identifier

int main()
{
	iterator_traits<int*> __it; // NEG-LINE: 非限定 std 名字不得漏进全局命名空间
	(void)__it;
	return 0;
}

