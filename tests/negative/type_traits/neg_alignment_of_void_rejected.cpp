// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* 负向用例：cxx14::alignment_of<void> 拒绝（B 类边界：std 对 void 无定义）。
 * 契约：`std::alignment_of<void>` 在 std 侧即硬错误（alignof(void) 非法），不得返回伪造值。 */
#include <cxx14/type_traits/type_traits.hpp>

// NEG-EXPECT: is not a member|no member named|invalid|incomplete type|alignof
int tt_neg_use = cxx14::alignment_of<void>::value;  // NEG-LINE: alignment_of<void> 必须拒绝
