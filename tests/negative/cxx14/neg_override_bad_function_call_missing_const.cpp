// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// NEG-EXPECT: marked .override.|does not override|hides virtual member function
#include <cxx14/cxx14.hpp>

struct umbrella_neg_override_bad_function_call : cxx14::bad_function_call
{
  const char *what() override // NEG-LINE: 缺 const，不是对基类 what() const 的覆盖
  { return "neg"; }
};

