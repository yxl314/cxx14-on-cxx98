// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// NEG-EXPECT: conflicting return type|different return type|not covariant|return type.*differ
#include <cxx14/cxx14.hpp>

struct umbrella_neg_override_system_error : cxx14::system_error
{
  int what() const noexcept override // NEG-LINE: 返回型须为 const char*，而非 int
  { return 0; }
};

