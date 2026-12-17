// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* 公开面收缩（1.0.3，extra-audit L9）：aligned_union 标准公开成员只有
 * alignment_value/type；内部尺寸成员 size_value 降为 private。 */
// NEG-EXPECT: is private|within this context|is not a member|no member named
#include <cxx14/type_traits/type_traits.hpp>

void case_aligned_union_size_value_not_public()
{
	(void)cxx14::aligned_union<0, int>::size_value; // NEG-LINE
}
