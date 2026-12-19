// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// type_traits 单元测试 · cv 变换 + 引用变换
//
// 契约行：A32–A37（[meta.trans.cv]：remove_const / remove_volatile /
// remove_cv / add_const / add_volatile / add_cv）、A38–A39（[meta.trans.ref]：
// remove_reference / add_lvalue_reference）、B34（add_rvalue_reference 的
// C++98 语言边界：与 add_lvalue_reference 同值，契约 §2.1 #1 / §7 #2）。
// 只使用公开聚合头；类型同一性一律经 cxx14::is_same 断言。

#include <gtest/gtest.h>

#include <cxx14/type_traits/type_traits.hpp>

#include "unit/type_traits/support_type_traits_fixtures.hpp"

// CONTRACT: type_traits:A32
// CONTRACT: type_traits:A33
// CONTRACT: type_traits:A34
TEST(TypeTraitsTransformCv, RemoveCv)
{
  // A32：remove_const 只剥顶层 const。
  // 引用类型无顶层 cv：const int& 语义是「引用到 const int」。

  // A33：remove_volatile 只剥顶层 volatile。

  // A34：remove_cv 剥顶层 const + volatile。
  // 指针的顶层 cv 才被剥除，指向对象的 const 保留。

  EXPECT_TRUE((cxx14::is_same<cxx14::remove_const<const int>::type, int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::remove_const<const volatile int>::type,
                              volatile int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::remove_volatile<volatile int>::type,
                              int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::remove_cv<const volatile int>::type,
                              int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::remove_cv<int* const>::type, int*>::value));
}

// CONTRACT: type_traits:A35
// CONTRACT: type_traits:A36
// CONTRACT: type_traits:A37
TEST(TypeTraitsTransformCv, AddCv)
{
  // A35：add_const；已有 const 幂等，引用/函数类型不被加 const。

  // A36：add_volatile。

  // A37：add_cv = add_const(add_volatile(T))。

  EXPECT_TRUE((cxx14::is_same<cxx14::add_const<int>::type, const int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::add_const<int&>::type, int&>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::add_volatile<int>::type,
                              volatile int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::add_cv<int>::type,
                              const volatile int>::value));
}

// CONTRACT: type_traits:A38
TEST(TypeTraitsTransformRef, RemoveReference)
{

  EXPECT_TRUE((cxx14::is_same<cxx14::remove_reference<int&>::type, int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::remove_reference<const int&>::type,
                              const int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::remove_reference<int>::type, int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::remove_reference<int (&)[3]>::type,
                              int[3]>::value));
}

// CONTRACT: type_traits:A39
TEST(TypeTraitsTransformRef, AddLvalueReference)
{
  // 标准边界：void 不能被引用，保持 void。
  // 函数类型可以加左值引用（引用到函数）。

  EXPECT_TRUE((cxx14::is_same<cxx14::add_lvalue_reference<int>::type,
                              int&>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::add_lvalue_reference<int&>::type,
                              int&>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::add_lvalue_reference<const int>::type,
                              const int&>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::add_lvalue_reference<void>::type,
                              void>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::add_lvalue_reference<void ()>::type,
                              void (&)()>::value));
}

// CONTRACT: type_traits:B34
TEST(TypeTraitsTransformRef, AddRvalueReferenceIsCxx98LvalueBoundary)
{
  // 契约 B34 / §2.1 #1 / §7 #2：本 TU 以 C++98 编译，语言没有右值引用语法 →
  // add_rvalue_reference 必须回落到 add_lvalue_reference（与标准模式 T&& 的
  // 精确矩阵见 tests/cxx14/type_traits/type_traits_cxx14_class_matrix_test.cpp；
  // 本 TU 只锁 C++98 档边界，不引用能力/平台宏）。
  EXPECT_TRUE((cxx14::is_same<cxx14::add_rvalue_reference<int>::type,
                              int &>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::add_lvalue_reference<int>::type,
                              int &>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::add_rvalue_reference<int>::type,
                              cxx14::add_lvalue_reference<int>::type>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::add_rvalue_reference<int &>::type,
                              int &>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::add_rvalue_reference<int &>::type,
                              cxx14::add_lvalue_reference<int &>::type>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::add_rvalue_reference<const int>::type,
                              const int &>::value));
  EXPECT_FALSE((cxx14::is_rvalue_reference<
                cxx14::add_rvalue_reference<int>::type>::value));

  // cv void 是标准的显式例外：不产生引用，两档同值。
  EXPECT_TRUE((cxx14::is_same<cxx14::add_rvalue_reference<void>::type,
                              void>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::add_rvalue_reference<const void>::type,
                              const void>::value));
}
