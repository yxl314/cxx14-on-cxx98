// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// NEG-EXPECT: does not override|hides virtual member function|expected initializer before
//   2.0.0 P5 老措辞矩阵：补 GCC 4.4.7（centos6 实测）诊断形态候选；行号关联由 NEG-ALLOW-LINE 或 NEG-LINE 窗口守护（非工具豁免）。
// NEG-ALLOW-LINE: 10  // GCC 4.4.7 指关键词/声明行（同源关联，非豁免）
#include <cxx14/smart_ptr/smart_ptr.hpp>

struct BadWeakBadOverride final : cxx14::bad_weak_ptr
{
  char const* what() override { return "bad"; } // NEG-LINE: 缺 const，不是覆盖
};

int main()
{
  BadWeakBadOverride object;
  return object.what() != 0 ? 0 : 1;
}

