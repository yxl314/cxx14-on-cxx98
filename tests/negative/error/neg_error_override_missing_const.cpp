// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
// 1.1.11 N1 依据：C++14 [class.virtual] override 缺 const 不覆盖基类虚函数，ill-formed；宿主 std 同拒。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

// A 类约束（C++14 [class.virtual]/12）：`override` 要求被覆写函数与基类虚函数
// 签名完全一致。`error_category::name()` 按标准 [syserr.errcat.virtuals]/1 与 GCC 6.4
// 基线（system_error:76）为 `const ... noexcept` 成员；派生类别漏写 `const` 时
// `override` 必须导致编译失败。本用例锁定 1.1.7 契约 #19 的 `name() const noexcept`
// 签名面（库头若误改签名，本用例不再失败，从而暴露回归）。
// 不引用任何内部名（CXX14_DETAIL_* / cxx14::detail::）。
// NEG-STD: c++14
// NEG-EXPECT: marked .override|does not override|hides virtual member|did not override
#include <cxx14/error/error.hpp>

class neg_override_missing_const : public cxx14::error_category
{
 public:
  const char *name() noexcept override // NEG-LINE: 缺 const，与基类 name() const 不一致
  { return "neg"; }
  ::std::string message(int) const override { return "neg"; }
};
