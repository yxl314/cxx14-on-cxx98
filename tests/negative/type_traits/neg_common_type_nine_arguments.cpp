// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* 负向用例：cxx14::common_type 元数上限 8（B 类边界）
 *
 * 契约：本库 common_type 为 1~8 元定长实现（C++98 无变长模板）；9 元必须拒绝。
 * 做法：实例化 9 元 common_type；应报模板实参个数错误。
 * 判据：本 TU 必须编译失败，且 error 诊断命中 NEG-EXPECT（措辞无关正则）。
 */
#include <cxx14/type_traits/type_traits.hpp>

// NEG-EXPECT: wrong number of template arguments|too many template arguments
typedef cxx14::common_type<int, long, char, short, unsigned int, float, double,
                          long double, bool>::type tt_neg_use;  // NEG-LINE: 9 元超出上限
