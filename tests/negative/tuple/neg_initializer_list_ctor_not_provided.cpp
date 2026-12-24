// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
// 1.1.11 N2 依据：C++11 `initializer_list` 设施；C++98 不可表达，D 类不提供。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

// D 类（initializer_list 是 C++11 设施，C++98 侧不提供；[tuple.cnstr] 的
// initializer_list 构造函数不存在）。
// NEG-EXPECT: must be initialized by constructor|no matching function|no viable|expected primary-expression|cannot be initialized with an initializer list
#include <cxx14/tuple/tuple.hpp>

void case_init_list()
{
  cxx14::tuple<int> t = {1}; // NEG-LINE
  (void)t;
}
