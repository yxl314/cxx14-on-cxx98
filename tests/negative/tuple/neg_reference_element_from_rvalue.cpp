// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
// 1.1.11 N1 依据：C++14 明确禁止/标准行为；GCC 6.4 与宿主 std（`-std=c++14`）同拒，保留并补依据。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

// A 类约束（[tuple.tuple] 引用元素）：tuple<int&> 不能从右值绑定
// （非 const 左值引用不能绑定临时量）。
// NEG-EXPECT: cannot bind non-const lvalue reference|no matching function|no matching constructor
#include <cxx14/tuple/tuple.hpp>

void case_ref_from_rvalue()
{
  cxx14::tuple<int &> t(1); // NEG-LINE
  (void)t;
}
