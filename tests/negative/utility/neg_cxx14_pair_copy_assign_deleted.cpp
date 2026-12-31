// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 1.1.11 N1 依据：C++14 明确禁止/标准行为；GCC 6.4 与宿主 std（-std=c++14）同拒，保留并补依据。措辞按本库 C++98 载体的真实诊断收敛：const 成员令默认拷贝赋值不可用。

// NEG-EXPECT: cannot use default assignment|non-static const member|implicitly deleted|use of deleted function
#include <cxx14/utility/utility.hpp>

void case_const_pair_copy_assign()
{
	cxx14::pair<const int, int> a(1, 2);
	cxx14::pair<const int, int> b(3, 4);
	a = b; // NEG-LINE: first 为 const，pair 拷贝赋值必须被拒
}
