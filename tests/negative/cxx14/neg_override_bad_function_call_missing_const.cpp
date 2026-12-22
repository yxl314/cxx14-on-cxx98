// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 负向用例（C++14 [class.virtual]/12、[dcl.fct.def]/3）：`override` 要求被覆写
// 虚函数与基类虚函数的签名（含 cv 限定）严格一致。`bad_function_call::what()`
// 是 1.1.7 T0 包裹的公开多态类虚函数（C++14 档带编译器 override 校验）；用户派生
// 类漏写 `const` 时 `override` 必须导致编译失败，从而锁定该公开虚函数的签名面。
// 不引用任何库内部宏/命名空间（测试侧 R14）。
// NEG-STD: c++14
// NEG-EXPECT: marked .override.|does not override|hides virtual member function
#include <cxx14/cxx14.hpp>

struct umbrella_neg_override_bad_function_call : cxx14::bad_function_call
{
  const char *what() override // NEG-LINE: 缺 const，不是对基类 what() const 的覆盖
  { return "neg"; }
};
