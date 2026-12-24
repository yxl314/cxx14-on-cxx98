// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// D 类：C++17 std::destroy_at 不提供（memory 公开头只提供 C++98 口径的
// destroy(first,last)/destroy_n；C++17 新接口整体不做，见 memory.hpp 头注释）。
// NEG-EXPECT: is not a member|has not been declared|no member named|no matching|no type named
// 1.1.11 N1 依据：destroy_at 是 C++17 新增名（[specialized.destroy]），C++14 无此名；std C++14 对拍 p02 rc=1；本库 D 类不提供。
#include <cxx14/memory/memory.hpp>

void case_destroy_at()
{
  int x = 1;
  cxx14::destroy_at(&x); // NEG-LINE
}
