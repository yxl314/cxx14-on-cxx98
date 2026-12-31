// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/algorithm/algorithm.hpp>
#include <cxx14/container/container.hpp>

struct Engine
{
  unsigned long operator()(unsigned long) const { return 0; }
};

int main()
{
  cxx14::vector<int> values(4, 7);
  cxx14::shuffle(values.begin(), values.end(), Engine()); // NEG-LINE: 临时引擎不可绑定非 const 左值引用
  return 0;
}

// NEG-EXPECT: no matching (function|member function)|no match for .call|no matching function for call|cannot bind|invalid initialization of non-const reference
//   // 2.0.0 P5 老措辞矩阵：补 GCC 4.4.7（centos6 实测）诊断形态候选；行号关联由 NEG-ALLOW-LINE 或 NEG-LINE 窗口守护（非工具豁免）。

