// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
// 1.1.11 N1 依据：C++14 明确禁止/标准行为；GCC 6.4 与宿主 std（`-std=c++14`）同拒，保留并补依据。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

// 1.1.9 P0-1：piecewise_construct_t 默认构造在 C++11+ 为 explicit（C++14
// [pair.piecewise] / GCC 6.4 stl_pair.h:76），拷贝列表初始化必须被拒绝。
// NEG-STD: c++14
// NEG-EXPECT: explicit constructor|explicit in copy-initialization|converting to .*piecewise_construct_t
#include <cxx14/utility/utility.hpp>

void case_piecewise_copy_list_init()
{
	cxx14::piecewise_construct_t tag = {}; // NEG-LINE
	(void)tag;
}
