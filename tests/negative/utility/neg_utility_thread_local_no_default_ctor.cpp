// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 1.1.11 N2 依据：B3/K1 边界：TLS 载体不豁免 pair 元素默认构造；C++14 合法 TLS 用法但本库 C++98 载体限制，保留 B。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。
// NEG-EXPECT: no matching function for call|no matching constructor|no default constructor|use of deleted function
#include <cxx14/utility/utility.hpp>

struct no_default_element {
  explicit no_default_element(int value) : value(value) {}
  int value;
};

void neg_utility_thread_local_no_default_ctor()
{
  thread_local cxx14::pair<no_default_element, int> value; // NEG-LINE: thread_local 不豁免元素默认构造要求
  (void)value;
}

