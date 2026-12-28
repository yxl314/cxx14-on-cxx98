// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 本用例将不再失败、NEG-EXPECT 不命中。
#include <cxx14/type_traits/type_traits.hpp>

struct alignas(512) OverAligned512
{
  long long value;
};

// NEG-EXPECT: incomplete type|no type named .type.|implicit instantiation of undefined template|undefined template
typedef cxx14::aligned_storage<sizeof(OverAligned512), alignof(OverAligned512)>::type tt_neg_over_256; // NEG-LINE: 512 对齐超 256 桶必须拒绝
int main() { return 0; }

