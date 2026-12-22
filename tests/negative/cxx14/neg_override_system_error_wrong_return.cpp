// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 负向用例（C++14 [class.virtual]/7）：覆写虚函数必须返回相同类型（或协变返回型）。
// `system_error::what()` 覆写 `std::runtime_error::what()` 返回 `const char *`
// （[syserr.syserr.members]；1.1.7 T0 为其补标准 override 校验）；用户派生类返回
// `int` 时 `override` 必须失败，从而锁定该公开虚函数的返回型面。
// 不引用任何库内部宏/命名空间（测试侧 R14）。
// NEG-STD: c++14
// NEG-EXPECT: conflicting return type|different return type|not covariant|return type.*differ
#include <cxx14/cxx14.hpp>

struct umbrella_neg_override_system_error : cxx14::system_error
{
  int what() const noexcept override // NEG-LINE: 返回型须为 const char*，而非 int
  { return 0; }
};
