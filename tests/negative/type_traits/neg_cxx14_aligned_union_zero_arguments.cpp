// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 放行 0 元形态（例如伪造缺省实参），本用例将不再失败、NEG-EXPECT 不命中。
#include <cxx14/type_traits/type_traits.hpp>

// NEG-EXPECT: incomplete type|implicit instantiation of undefined template|undefined template|no type named .type.|does not name a type
//   2.0.0 P5 老措辞矩阵：补 GCC 4.4.7（centos6 实测）诊断形态候选；行号关联由 NEG-ALLOW-LINE 或 NEG-LINE 窗口守护（非工具豁免）。
typedef cxx14::aligned_union<16>::type tt_neg_union_zero; // NEG-LINE: 0 元 aligned_union 必须拒绝
int main() { return 0; }

