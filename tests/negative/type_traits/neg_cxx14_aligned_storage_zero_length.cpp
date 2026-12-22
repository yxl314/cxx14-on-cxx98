// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 1.1.8 对齐边界负向（C++14）：aligned_storage<0, Align> 必须拒绝（契约 B31）。
// 本库 Len 须 >= 1：以负数组尺寸在实例化期拒绝；GCC 6.4 非严格档以零长数组
// 扩展接受、严格档 -pedantic-errors 同拒。C++14 模式下若未来把 Len=0 静默
// 改成 1 或放行零长数组，本用例将不再失败、NEG-EXPECT 不命中。
#include <cxx14/type_traits/type_traits.hpp>

// NEG-STD: c++14
// NEG-EXPECT: negative size|narrowing|size of array|incomplete type|no type named .type.|undefined template
typedef cxx14::aligned_storage<0, 8>::type tt_neg_zero_length; // NEG-LINE: Len=0 必须拒绝
int main() { return 0; }
