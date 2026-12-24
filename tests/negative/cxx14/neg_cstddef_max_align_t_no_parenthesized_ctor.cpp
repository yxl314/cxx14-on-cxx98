// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* cstddef · 1.1.10 类型属性审查（max_align_t 为聚合、无用户构造函数，C++14 负向用例）
 *
 * 契约点：docs/test-contract/cxx14.md #19（`cxx14::max_align_t` 为平凡聚合
 * POD 载体，锁 GCC 6.4 口径：4 个公开标量成员、无用户声明构造函数；
 * 1.1.10 类型属性族 / B-11）。C++14 [dcl.init.aggr] 下聚合只能用花括号
 * 初始化；若某次改动给 `max_align_t` 加上匹配的 4 参用户构造函数（或改成带
 * 构造函数的类），下面的括号四参初始化会变为合法并编译通过（COMPILED），
 * 从而暴露「保持聚合/无用户构造函数」属性回归。
 * 说明：本断言在正确实现下必编译失败，故本 TU 必须编译失败。
 * 只 include 公开聚合头；不引用 CXX14_DETAIL_* 或 cxx14::detail::。
 */
// NEG-STD: c++14
// NEG-EXPECT: no matching function|no matching constructor|no overloaded function takes|no suitable constructor|cannot convert|C2661|C2664|C2440
#include <cxx14/cstddef.hpp>

void neg_cstddef_max_align_t_no_parenthesized_ctor()
{
	cxx14::max_align_t value(1.0L, 2LL, static_cast<void *>(0), static_cast<void (*)()>(0)); // NEG-LINE: 聚合无用户构造函数，括号四参初始化须编译失败
	(void)value;
}
