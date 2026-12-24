// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* N1（[iterator.traits] 24.4.1）：SparseIter 缺 pointer 成员时
 * `iterator_traits<SparseIter>::pointer` 不存在可命名类型，直接取用该 typedef
 * 本身在 C++14 即 ill-formed（std/GCC 6.4 同样失败：DR2408 下 traits 为空集，
 * 报 no type named 'pointer'；本库 C++98 回退在实例化时硬错误）。SFINAE 友好度
 * 差异属 B 边界（P4），非本负向依据。替代写法：为迭代器补齐五件套 typedef，
 * 或特化 iterator_traits 显式提供。 */
// NEG-STD: c++14
#include <cxx14/iterator/iterator.hpp>
// NEG-EXPECT: no type named|is not a member of|has no member

struct SparseIter
{
	typedef int value_type;
	typedef long difference_type;
};

int main()
{
	typedef cxx14::iterator_traits<SparseIter>::pointer P; // NEG-LINE: 缺 pointer 成员 → 硬错误
	P p = 0;
	(void)p;
	return 0;
}
