// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
// 1.1.11 N1 依据：C++14 [class.virtual] override 返回型不协变，ill-formed；宿主 std 同拒。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

// A 类约束（C++14 [class.virtual]/7）：覆写虚函数必须返回相同类型（或协变返回型）。
// `error_category::message(int) const` 按 [syserr.errcat.virtuals]/1 与 GCC 6.4 基线
// （system_error:90）返回 `std::string`；派生类别返回 `int` 时 `override` 必须失败。
// 本用例锁定 1.1.7 契约 #19 的 `message(int) const` 返回型面。
// 不引用任何内部名（CXX14_DETAIL_* / cxx14::detail::）。
// NEG-STD: c++14
// NEG-EXPECT: conflicting return type|different return type|not covariant|return type.*differ
#include <cxx14/error/error.hpp>

class neg_override_wrong_return : public cxx14::error_category
{
 public:
  const char *name() const noexcept override { return "neg"; }
  int message(int) const override // NEG-LINE: 返回型须为 ::std::string，而非 int
  { return 0; }
};
