// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
// 1.1.11 N1 依据：C++14 [class.virtual]/[except.spec] override 异常规范不得更松；宿主 std 同拒。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

// A 类约束（C++14 [except.spec]/6、[class.virtual]）：覆写函数的异常规范不得比基类
// 更宽松。`error_category::name()` 按标准 [syserr.errcat.virtuals]/1 与 GCC 6.4 基线
// （system_error:76）为 `const noexcept`；派生类别漏写 `noexcept` 时 `override` 必须
// 导致编译失败。本用例锁定 1.1.7 契约 #19 的 `name() const noexcept` 异常规范面
// （C++98 档对应 `throw()`，由既有 `tests/unit/error/error_exception_spec*` 锁定）。
// 不引用任何内部名（CXX14_DETAIL_* / cxx14::detail::）。
// NEG-STD: c++14
// NEG-EXPECT: looser exception specification|exception specification.*more lax|more lax than base
#include <cxx14/error/error.hpp>

class neg_override_looser_noexcept : public cxx14::error_category
{
 public:
  const char *name() const override // NEG-LINE: 基类 name() noexcept；派生未写 noexcept，异常规范更松
  { return "neg"; }
  ::std::string message(int) const override { return "neg"; }
};
