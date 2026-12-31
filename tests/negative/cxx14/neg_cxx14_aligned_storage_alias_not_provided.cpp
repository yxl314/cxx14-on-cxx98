// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// NEG-EXPECT: does not name a template type|no template named|is not a member|no member named|has not been declared|expected initializer before|does not name a type
//   2.0.0 P5 老措辞矩阵：补 GCC 4.4.7（centos6 实测）诊断形态候选；行号关联由 NEG-ALLOW-LINE 或 NEG-LINE 窗口守护（非工具豁免）。
#include <cxx14/cxx14.hpp>

typedef cxx14::aligned_storage_t<64, 64> umbrella_neg_aligned_storage_alias; // NEG-LINE: C++14 档不提供公开 aligned_storage_t（契约 §1 #25）
typedef cxx14::aligned_union_t<16, int> umbrella_neg_aligned_union_alias; // 同一 C 类，邻近行同属 NEG-LINE 容差内
