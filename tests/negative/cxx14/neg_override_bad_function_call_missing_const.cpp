// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// NEG-EXPECT: marked .override.|does not override|hides virtual member function|expected .;. before
//   2.0.0 P5 老措辞矩阵：补 GCC 4.4.7（centos6 实测）诊断形态候选；行号关联由 NEG-ALLOW-LINE 或 NEG-LINE 窗口守护（非工具豁免）。
#include <cxx14/cxx14.hpp>

struct umbrella_neg_override_bad_function_call : cxx14::bad_function_call
{
  const char *what() override // NEG-LINE: 缺 const，不是对基类 what() const 的覆盖
  { return "neg"; }
};

