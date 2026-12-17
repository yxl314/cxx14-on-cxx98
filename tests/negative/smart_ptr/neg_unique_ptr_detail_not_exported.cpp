// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* 公开面收缩（1.0.3，extra-audit L6）：unique_ptr 存储 helper 只在
 * detail::smart_ptr 内可见，不再以 cxx14 顶层命名空间公开。 */
// NEG-EXPECT: no template named|no member named|is not a member|has not been declared
#include <cxx14/smart_ptr/smart_ptr.hpp>

void case_unique_ptr_detail_not_at_cxx14_scope()
{
	(void)sizeof(cxx14::unique_ptr_detail::_Ref_tuple<int, int>); // NEG-LINE
}
