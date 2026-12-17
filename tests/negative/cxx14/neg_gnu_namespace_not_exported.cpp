// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 伞头契约：GNU libstdc++ 专有的 __gnu_cxx::new_allocator 名字不进入公开面
// （本库公开分配器是 C++11 的 cxx14::allocator；README 声明零 GNU 专有扩展依赖）。
// NEG-EXPECT: is not a member|no member named|has not been declared|no type named|no template named
#include <cxx14/cxx14.hpp>

void case_gnu_cxx_new_allocator()
{
	(void)sizeof(cxx14::__gnu_cxx::new_allocator<int>); // NEG-LINE
}
