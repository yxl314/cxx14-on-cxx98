// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* D 类（[iterator] 24.4 / C++17 废弃、C++20 移除）：`cxx14::iterator` 基类
 * 显式不提供（C++17 废弃 API 不实现不转发）。 */
#include <cxx14/iterator/iterator.hpp>
// NEG-EXPECT: expected template-name|unknown template name|no template named|is not a member of|no member named|has not been declared

struct MyIter : cxx14::iterator<cxx14::input_iterator_tag, int> // NEG-LINE: iterator 基类未提供
{
};

int main()
{
	return 0;
}
