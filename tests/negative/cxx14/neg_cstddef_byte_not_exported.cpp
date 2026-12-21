// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* 公开面收缩（1.1.4 报告 C 类 + 1.1.5 异常规范审计）：C++17 的 std::byte
 * 超出 C++14 目标范围，C++98/C++14 均不提供 cxx14::byte（cstddef 契约行 20）。
 * 本负向用例把「不导出 byte」固化为编译失败，防止误把 C++17 名引入公开面。 */
// NEG-EXPECT: no member named|is not a member|has not been declared|does not name a type|not declared in this scope|no type named
#include <cxx14/cstddef.hpp>

void case_cstddef_byte_not_at_cxx14_scope()
{
	cxx14::byte __b = 0; // NEG-LINE
	(void)__b;
}
