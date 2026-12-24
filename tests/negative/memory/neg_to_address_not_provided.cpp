// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// D 类：C++20 std::to_address 不提供（C++14 无此接口；pointer_traits 只到
// pointer_to/rebind，见 pointer_traits 契约）。
// NEG-EXPECT: is not a member|has not been declared|no member named|no matching
// 1.1.11 N1 依据：to_address 是 C++20 新增名（[pointer.conversion]），C++14 无此名；std C++14 对拍 p05 rc=1；本库 D 类不提供。
#include <cxx14/memory/memory.hpp>

void case_to_address()
{
  int x = 1;
  int *p = &x;
  (void)cxx14::to_address(p); // NEG-LINE
}
