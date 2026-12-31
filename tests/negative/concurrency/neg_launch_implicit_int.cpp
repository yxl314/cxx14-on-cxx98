// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/concurrency/concurrency.hpp>

// NEG-EXPECT: invalid conversion|no viable conversion|no matching|cannot convert

cxx14::launch make_launch()
{
  return 1; // NEG-LINE: int 不隐式转换到 launch
}

int main()
{
  return static_cast<int>(make_launch());
}

