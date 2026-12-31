// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// NEG-EXPECT: cannot derive from .final.|is marked .final.|expected initializer before
//   2.0.0 P5 老措辞矩阵：补 GCC 4.4.7（centos6 实测）诊断形态候选；行号关联由 NEG-ALLOW-LINE 或 NEG-LINE 窗口守护（非工具豁免）。
// NEG-ALLOW-LINE: 10
#include <cxx14/cxx14.hpp>

struct umbrella_neg_final_nested final : cxx14::nested_exception
{
};

struct umbrella_neg_derived_nested : umbrella_neg_final_nested {}; // NEG-LINE: final 类不可再派生

