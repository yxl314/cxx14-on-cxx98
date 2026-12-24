// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* 负向用例：type_index 不提供默认构造（C 类：标准 [type.index] 无默认构造）——只能由
 * const std::type_info& 构造，否则会出现"没有目标类型的空 type_index"这种标准里不存在的状态。 */
// 1.1.11 N1 依据：C++14 [type.index] 仅 type_index(const type_info&)，无默认构造；GCC 6.4 typeindex:52-55 仅该构造；宿主 std 同无（探针 s02）。
#include <cxx14/typeindex/typeindex.hpp>

// NEG-EXPECT: no matching function for call|cannot be default-constructed|no default constructor|no matching constructor
void ti_neg_default_ctor()
{
	cxx14::type_index ti;  // NEG-LINE: 标准 type_index 无默认构造
	(void)ti;
}
