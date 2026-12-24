// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
// 1.1.11 N1 依据：C++14 明确禁止/标准行为；GCC 6.4 与宿主 std（`-std=c++14`）同拒，保留并补依据。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

// 序列越界：tuple_element<I, 序列> 当 I >= size 时必须无匹配（与标准侧
// “序列没有第 I 个元素”的硬错一致），不得静默产出假值。
// NEG-EXPECT: incomplete (type|template)|undefined template|no type named
#include <cxx14/utility/utility.hpp>

typedef cxx14::make_index_sequence<3>::type seq3;
typedef cxx14::tuple_element<3, seq3>::type out_of_range; // NEG-LINE
