// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* 公开面收缩（1.1.4 报告 C 类 + 1.1.5 异常规范审计）：C++17 的 std::byte
 * 超出 C++14 目标范围，C++98/C++14 均不提供 cxx14::byte（cstddef 契约行 20）。
 * C++14 [support.types]/1 Table 30 的宏/类型清单中没有 byte（C++17 才在
 * [cstddef.syn] 把 std::byte 加入 <cstddef>，C++14 无该名）；本库按 C++
 * 14 基线不提供。
 * N 类：N1（C++17 新增设施，C++14 明确不提供）。本负向用例在 C++14 标准
 * 模式（`NEG-STD: c++14`）下把「不导出 byte」固化为编译失败，防止误把
 * C++17 名引入公开面。 */
// NEG-STD: c++14
// NEG-EXPECT: no member named|is not a member|has not been declared|does not name a type|not declared in this scope|no type named
#include <cxx14/cstddef.hpp>

void case_cstddef_byte_not_at_cxx14_scope()
{
	cxx14::byte __b = 0; // NEG-LINE
	(void)__b;
}
