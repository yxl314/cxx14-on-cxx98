// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 负向测试（A 类约束，C++14 [class.virtual]/8、[except.spec]；1.1.7 属性族）：
// 覆盖 cxx14::bad_function_call::what() 的虚函数被声明为 noexcept（与 GCC 6.4
// `const char* what() const noexcept` 及 1.1.6 noexcept 口径一致）；派生类以
// override 覆盖时不得声明更松的异常规范。若 what() 失去 noexcept 或不再是虚
// 函数，本用例会编译通过（COMPILED → FAIL），从而锁定该属性不回退。
// 与正向 tests/cxx14/functional/functional_cxx14_override_test.cpp 成对。
// 不引用任何内部名（CXX14_DETAIL_* / cxx14::detail::）。
// NEG-STD: c++14
// NEG-EXPECT: (looser exception specification|exception specification of overriding function is more lax)
#include <cxx14/functional/functional.hpp>

struct neg_functional_bad_call_looser_noexcept : cxx14::bad_function_call
{
  const char* what() const override { return "looser"; } // NEG-LINE: 覆盖 noexcept 虚函数不得声明更松的异常规范
};

int main() { return 0; }
