// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 1.1.11 N1 依据：C++14 [class.virtual] override 缺 const 不覆盖基类虚函数，ill-formed；宿主 std 同拒。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

// NEG-EXPECT: marked .override|does not override|hides virtual member|did not override
#include <cxx14/error/error.hpp>

class neg_override_missing_const : public cxx14::error_category
{
 public:
  const char *name() noexcept override // NEG-LINE: 缺 const，与基类 name() const 不一致
  { return "neg"; }
  ::std::string message(int) const override { return "neg"; }
};

