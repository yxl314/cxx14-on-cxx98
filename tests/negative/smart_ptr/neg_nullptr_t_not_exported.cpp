// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* 公开面收缩（1.0.3，extra-audit L10 / H1）；1.1.11 负向修订：N2（保留）
 * C++98 无 nullptr_t；C++11+ 标准设施 `std::nullptr_t` 由宿主 <cstddef> 提供，
 * 本库公开面不导出 `cxx14::nullptr_t`（cstddef 契约 #20）；smart_ptr 的空指针
 * marker 收进 detail::smart_ptr。shared_ptr/unique_ptr 的空指针构造语义不变
 * （0/NULL 仍可构造）。替代写法：需要空指针类型时用 `decltype(nullptr)` 或
 * 宿主 `std::nullptr_t`；本库智能指针以 `0`/`NULL` 或空构造表达空指针。 */
// NEG-STD: c++14
// NEG-EXPECT: no member named|is not a member|has not been declared|does not name a type|no type named
#include <cxx14/smart_ptr/smart_ptr.hpp>

void case_nullptr_t_not_at_cxx14_scope()
{
	cxx14::nullptr_t __p = 0; // NEG-LINE
	(void)__p;
}
