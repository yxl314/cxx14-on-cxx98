// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 1.1.11 N1 依据：C++14 [class.virtual]/[except.spec] override 异常规范不得更松；宿主 std 同拒。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

// NEG-EXPECT: looser exception specification|exception specification.*more lax|more lax than base|expected .;. (before|at end of member declaration)|looser throw specifier
//   2.0.0 P5 老措辞矩阵：补 GCC 4.4.7（centos6 实测）诊断形态候选；行号关联由 NEG-ALLOW-LINE 或 NEG-LINE 窗口守护（非工具豁免）。
#include <cxx14/error/error.hpp>

class neg_override_looser_noexcept : public cxx14::error_category
{
 public:
  const char *name() const override // NEG-LINE: 基类 name() noexcept；派生未写 noexcept，异常规范更松
  { return "neg"; }
  ::std::string message(int) const override { return "neg"; }
};

