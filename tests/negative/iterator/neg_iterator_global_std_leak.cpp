// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* N1（[iterator.synopsis] 24.4：iterator_traits 等名字属于 std 命名空间；宿主
 * std/GCC 6.4 在 C++14 同样报 ‘iterator_traits’ was not declared in this
 * scope）。1.1.9 起 <cxx14/iterator/iterator.hpp> 只以 `using ::std::size_t;` /
 * `using ::std::ptrdiff_t;` 两个指定 using 声明引入 cxx14 别名，不得
 * `using namespace std` 或把其它 std 名字漏进全局命名空间；否则非限定
 * 的 std 名字（iterator_traits 来自 <iterator>）会解析成功（COMPILED →
 * FAIL）。本用例锁定“无 std 命名空间泄漏”的公开可见性口径。 */
// NEG-STD: c++14
#include <cxx14/iterator/iterator.hpp>
// NEG-EXPECT: no template named|was not declared|unknown type name|does not name a type|no member named|not a member of|undeclared identifier

int main()
{
	iterator_traits<int*> __it; // NEG-LINE: 非限定 std 名字不得漏进全局命名空间
	(void)__it;
	return 0;
}
