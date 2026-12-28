// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 1.1.11 N1 依据：C++14 [class.virtual] override 返回型不协变，ill-formed；宿主 std 同拒。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

// NEG-EXPECT: conflicting return type|different return type|not covariant|return type.*differ|expected .;. (before|at end of member declaration)|exception specification of overriding function is more lax
//   2.0.0 P5 老措辞矩阵：补 Apple clang/libc++（macarm 实测）诊断形态候选。
//   2.0.0 P5 老措辞矩阵：补 GCC 4.4.7（centos6 实测）诊断形态候选；行号关联由 NEG-ALLOW-LINE 或 NEG-LINE 窗口守护（非工具豁免）。
#include <cxx14/error/error.hpp>

class neg_override_wrong_return : public cxx14::error_category
{
 public:
  const char *name() const noexcept override { return "neg"; }
  int message(int) const override // NEG-LINE: 返回型须为 ::std::string，而非 int
  { return 0; }
};

