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
  ttfix::static_check<cxx14::is_same<
      cxx14::remove_const<const int>::type, int>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::remove_const<const volatile int>::type, volatile int>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::remove_const<int>::type, int>::value>();
  // 引用类型无顶层 cv：const int& 语义是「引用到 const int」。
  ttfix::static_check<cxx14::is_same<
      cxx14::remove_const<const int&>::type, const int&>::value>();

  // A33：remove_volatile 只剥顶层 volatile。
  ttfix::static_check<cxx14::is_same<
      cxx14::remove_volatile<volatile int>::type, int>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::remove_volatile<const volatile int>::type, const int>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::remove_volatile<int>::type, int>::value>();

  // A34：remove_cv 剥顶层 const + volatile。
  ttfix::static_check<cxx14::is_same<
      cxx14::remove_cv<const volatile int>::type, int>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::remove_cv<const int>::type, int>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::remove_cv<volatile int>::type, int>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::remove_cv<int>::type, int>::value>();
  // 指针的顶层 cv 才被剥除，指向对象的 const 保留。
  ttfix::static_check<cxx14::is_same<
      cxx14::remove_cv<const int*>::type, const int*>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::remove_cv<int* const>::type, int*>::value>();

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
  ttfix::static_check<cxx14::is_same<
      cxx14::add_const<int>::type, const int>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::add_const<const int>::type, const int>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::add_const<int&>::type, int&>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::add_const<void>::type, const void>::value>();

  // A36：add_volatile。
  ttfix::static_check<cxx14::is_same<
      cxx14::add_volatile<int>::type, volatile int>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::add_volatile<volatile int>::type, volatile int>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::add_volatile<int&>::type, int&>::value>();

  // A37：add_cv = add_const(add_volatile(T))。
  ttfix::static_check<cxx14::is_same<
      cxx14::add_cv<int>::type, const volatile int>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::add_cv<const int>::type, const volatile int>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::add_cv<volatile int>::type, const volatile int>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::add_cv<int&>::type, int&>::value>();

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
  ttfix::static_check<cxx14::is_same<
      cxx14::remove_reference<int&>::type, int>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::remove_reference<const int&>::type, const int>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::remove_reference<int>::type, int>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::remove_reference<int*>::type, int*>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::remove_reference<int (&)[3]>::type, int[3]>::value>();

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
  ttfix::static_check<cxx14::is_same<
      cxx14::add_lvalue_reference<int>::type, int&>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::add_lvalue_reference<int&>::type, int&>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::add_lvalue_reference<const int>::type, const int&>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::add_lvalue_reference<int*>::type, int*&>::value>();
  // 标准边界：void 不能被引用，保持 void。
  ttfix::static_check<cxx14::is_same<
      cxx14::add_lvalue_reference<void>::type, void>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::add_lvalue_reference<const void>::type, const void>::value>();
  // 函数类型可以加左值引用（引用到函数）。
  ttfix::static_check<cxx14::is_same<
      cxx14::add_lvalue_reference<void ()>::type, void (&)()>::value>();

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
  // 契约 B34 / §2.1 #1 / §7 #2：**C++98 编译档**没有右值引用语法，
  // add_rvalue_reference 与 add_lvalue_reference 同值；**C++11/14 标准模式**
  // （如 MSVC /std:c++14，旧 MSVC 的 __cplusplus 恒 199711L 需看 _MSVC_LANG，
  // 平台层已归一为 CXX14_TT_CXX11）下按标准给出 T&&。两条口径都由
  // CXX14_TT_CXX11 分档断言，不写 #if 分支、不硬编码编译器名。
  static const bool cxx14_std_mode = (CXX14_TT_CXX11 != 0);

  // 参考/void 类型两档同值（引用折叠 / void 不产生引用）。
  ttfix::static_check<cxx14::is_same<
      cxx14::add_rvalue_reference<int&>::type,
      cxx14::add_lvalue_reference<int&>::type>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::add_rvalue_reference<void>::type,
      cxx14::add_lvalue_reference<void>::type>::value>();

  // 值类型：C++98 档 -> 同 add_lvalue_reference；标准模式 -> 右值引用类型。
  ttfix::static_check<
      cxx14_std_mode
          ? cxx14::is_rvalue_reference<
                cxx14::add_rvalue_reference<int>::type>::value
          : cxx14::is_same<
                cxx14::add_rvalue_reference<int>::type,
                cxx14::add_lvalue_reference<int>::type>::value>();
  // cv void 是标准的显式例外：add_rvalue_reference<const void>::type
  // 恒为 const void（不产生引用），两档同值。
  ttfix::static_check<cxx14::is_same<
      cxx14::add_rvalue_reference<const void>::type, const void>::value>();
  ttfix::static_check<
      cxx14_std_mode
          ? cxx14::is_rvalue_reference<
                cxx14::add_rvalue_reference<int*>::type>::value
          : cxx14::is_same<
                cxx14::add_rvalue_reference<int*>::type,
                cxx14::add_lvalue_reference<int*>::type>::value>();
  ttfix::static_check<
      cxx14_std_mode
          ? cxx14::is_rvalue_reference<
                cxx14::add_rvalue_reference<void ()>::type>::value
          : cxx14::is_same<
                cxx14::add_rvalue_reference<void ()>::type,
                cxx14::add_lvalue_reference<void ()>::type>::value>();

  // 可观察结论按同一分档断言。
  EXPECT_TRUE((cxx14_std_mode
                   ? cxx14::is_rvalue_reference<
                         cxx14::add_rvalue_reference<int>::type>::value
                   : cxx14::is_same<
                         cxx14::add_rvalue_reference<int>::type,
                         cxx14::add_lvalue_reference<int>::type>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::add_rvalue_reference<void>::type,
                              void>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::add_rvalue_reference<int&>::type,
                              cxx14::add_lvalue_reference<int&>::type>::value));
}
