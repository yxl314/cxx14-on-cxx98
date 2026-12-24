// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* 公开面收缩（1.1.4 报告 C 类 + 1.1.5 异常规范审计）：C++98 不提供
 * cxx14::nullptr_t（cstddef 契约 #20；C++14 [support.types]/9 定义
 * `nullptr_t` 为 `decltype(nullptr)`，但 `nullptr` 关键字与 `decltype`
 * 均为 C++11 起才可用，纯 C++98 无法表达，超出 C++98 基线；本库 C class
 * 明确不提供，C++11+ 用户直接使用宿主 `std::nullptr_t` / `decltype(nullptr)`）。
 * N 类：N2（C++98 语言边界：C++14 合法但纯 C++98 不可表达，库明确不提供；
 * 替代写法 `decltype(nullptr)` 或宿主 `std::nullptr_t`；C class 登记保留）。
 * 本负向用例在默认 C++98 标准模式（无 `NEG-STD` 标记）下把「不导出该名」
 * 固化为编译失败。 */
// NEG-EXPECT: no member named|is not a member|has not been declared|does not name a type|not declared in this scope|no type named
#include <cxx14/cstddef.hpp>

void case_cstddef_nullptr_t_not_at_cxx14_scope()
{
	cxx14::nullptr_t __p = 0; // NEG-LINE
	(void)__p;
}
