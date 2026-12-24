// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
// 1.1.11 N2 依据：C++11 `piecewise_construct` 的 pair 构造属 utility 边界；C++98 不可表达，D 类不提供。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

// D 类（piecewise pair 构造属 utility 模块边界，不实现：
// docs/cxx14模拟-02-STL.md 记录；piecewise_construct_t 类型本身可见）。
// NEG-EXPECT: no matching function|no viable|no matching constructor
#include <cxx14/tuple/tuple.hpp>

void case_piecewise()
{
  cxx14::tuple<int, int> t(cxx14::piecewise_construct, cxx14::tuple<int>(1),
                           cxx14::tuple<int>(2)); // NEG-LINE
  (void)t;
}
