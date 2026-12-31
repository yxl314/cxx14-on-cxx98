// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 1.1.11 N1 依据：对齐 >256 无 aligned_storage 特化，必须落到未定义主模板而被拒；若放行则该约束失效。2.0.0 纯 C++98 收敛：alignas 探针非 C++98，改以字面 512 实参直接触发主模板未定义。
#include <cxx14/type_traits/type_traits.hpp>

// NEG-EXPECT: invalid use of incomplete type|incomplete type|no type named .type.|implicit instantiation of undefined template|undefined template
typedef cxx14::aligned_storage<sizeof(long long) * 8, 512>::type tt_neg_over_256; // NEG-LINE: 512 对齐超 256 桶必须拒绝
int main() { return 0; }
