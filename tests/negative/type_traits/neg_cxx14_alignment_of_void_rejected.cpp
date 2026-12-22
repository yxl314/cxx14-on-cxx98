// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 1.1.8 对齐边界负向（C++14）：alignment_of<void> 必须拒绝（契约 B33）。
// C++14 标准模式下 std::alignment_of<void> 为硬错误（alignof(void) 非法），
// 本库同样不返回伪造值（空特化无 value 成员）；若未来为 void 给出 1 之类
// 假值，本用例将不再失败、NEG-EXPECT 不命中。
#include <cxx14/type_traits/type_traits.hpp>

// NEG-STD: c++14
// NEG-EXPECT: is not a member|no member named|incomplete type
int tt_neg_void_alignment = cxx14::alignment_of<void>::value; // NEG-LINE: alignment_of<void> 必须拒绝
int main() { return 0; }
