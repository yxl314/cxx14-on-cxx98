// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// type_traits 单元测试 · 复合类别判定 + 一元属性判定
//
// 契约行：A16–A20（[meta.unary.comp]：is_fundamental / is_arithmetic /
// is_scalar / is_object / is_compound）与 A21–A28（[meta.unary.prop] +
// [meta.rel]：is_const / is_volatile / is_empty / is_signed / is_unsigned /
// has_virtual_destructor / is_same / is_base_of）。
// 只使用公开聚合头；char / wchar_t 的有符号性按语言事实
// ((T)-1 < (T)0) 在编译期推导，不硬编码平台结果（契约 §9）。

#include <gtest/gtest.h>

#include <cxx14/type_traits/type_traits.hpp>

#include "unit/type_traits/support_type_traits_fixtures.hpp"

// CONTRACT: type_traits:A16
// CONTRACT: type_traits:A17
TEST(TypeTraitsComposite, FundamentalAndArithmetic)
{
  ttfix::static_check<cxx14::is_fundamental<void>::value>();
  ttfix::static_check<cxx14::is_fundamental<int>::value>();
  ttfix::static_check<cxx14::is_fundamental<bool>::value>();
  ttfix::static_check<!cxx14::is_fundamental<int*>::value>();
  ttfix::static_check<!cxx14::is_fundamental<ttfix::Empty>::value>();
  ttfix::static_check<!cxx14::is_fundamental<ttfix::Color>::value>();

  ttfix::static_check<cxx14::is_arithmetic<int>::value>();
  ttfix::static_check<cxx14::is_arithmetic<double>::value>();
  ttfix::static_check<cxx14::is_arithmetic<bool>::value>();
  ttfix::static_check<cxx14::is_arithmetic<const long>::value>();
  ttfix::static_check<!cxx14::is_arithmetic<void>::value>();
  ttfix::static_check<!cxx14::is_arithmetic<ttfix::Color>::value>();
  ttfix::static_check<!cxx14::is_arithmetic<int*>::value>();

  EXPECT_TRUE(cxx14::is_fundamental<void>::value);
  EXPECT_TRUE(cxx14::is_fundamental<int>::value);
  EXPECT_FALSE(cxx14::is_fundamental<ttfix::Color>::value);
  EXPECT_FALSE(cxx14::is_fundamental<int*>::value);
  EXPECT_TRUE(cxx14::is_arithmetic<double>::value);
  EXPECT_FALSE(cxx14::is_arithmetic<void>::value);
  EXPECT_FALSE(cxx14::is_arithmetic<ttfix::Color>::value);
}

// CONTRACT: type_traits:A18
// CONTRACT: type_traits:A19
// CONTRACT: type_traits:A20
TEST(TypeTraitsComposite, ScalarObjectCompound)
{
  // A18：标量 = 算术 / 枚举 / 指针 / 成员指针。
  ttfix::static_check<cxx14::is_scalar<int>::value>();
  ttfix::static_check<cxx14::is_scalar<bool>::value>();
  ttfix::static_check<cxx14::is_scalar<ttfix::Color>::value>();
  ttfix::static_check<cxx14::is_scalar<int*>::value>();
  ttfix::static_check<cxx14::is_scalar<int ttfix::MemberHolder::*>::value>();
  ttfix::static_check<!cxx14::is_scalar<ttfix::Empty>::value>();
  ttfix::static_check<!cxx14::is_scalar<int[2]>::value>();
  ttfix::static_check<!cxx14::is_scalar<int&>::value>();
  ttfix::static_check<!cxx14::is_scalar<void>::value>();

  // A19：对象 = 非函数、非引用、非 void。
  ttfix::static_check<cxx14::is_object<int>::value>();
  ttfix::static_check<cxx14::is_object<ttfix::Empty>::value>();
  ttfix::static_check<cxx14::is_object<int[2]>::value>();
  ttfix::static_check<cxx14::is_object<int*>::value>();
  ttfix::static_check<!cxx14::is_object<int&>::value>();
  ttfix::static_check<!cxx14::is_object<void>::value>();
  ttfix::static_check<!cxx14::is_object<void ()>::value>();

  // A20：复合 = 非基础类型（is_compound 是 is_fundamental 的补集）。
  ttfix::static_check<cxx14::is_compound<int&>::value>();
  ttfix::static_check<cxx14::is_compound<ttfix::Empty>::value>();
  ttfix::static_check<cxx14::is_compound<int*>::value>();
  ttfix::static_check<cxx14::is_compound<int[2]>::value>();
  ttfix::static_check<cxx14::is_compound<void ()>::value>();
  ttfix::static_check<!cxx14::is_compound<int>::value>();
  ttfix::static_check<!cxx14::is_compound<void>::value>();

  EXPECT_TRUE(cxx14::is_scalar<int>::value);
  EXPECT_TRUE(cxx14::is_scalar<ttfix::Color>::value);
  EXPECT_FALSE(cxx14::is_scalar<ttfix::Empty>::value);
  EXPECT_FALSE(cxx14::is_scalar<int&>::value);
  EXPECT_TRUE(cxx14::is_object<ttfix::Empty>::value);
  EXPECT_FALSE(cxx14::is_object<int&>::value);
  EXPECT_FALSE(cxx14::is_object<void ()>::value);
  EXPECT_TRUE(cxx14::is_compound<void ()>::value);
  EXPECT_FALSE(cxx14::is_compound<int>::value);
}

// CONTRACT: type_traits:A21
// CONTRACT: type_traits:A22
TEST(TypeTraitsProperty, ConstAndVolatile)
{
  ttfix::static_check<cxx14::is_const<const int>::value>();
  ttfix::static_check<cxx14::is_const<const volatile int>::value>();
  ttfix::static_check<!cxx14::is_const<int>::value>();
  ttfix::static_check<!cxx14::is_const<volatile int>::value>();
  // 引用类型本身没有顶层 cv：const int& 是「引用到 const int」。
  ttfix::static_check<!cxx14::is_const<const int&>::value>();

  ttfix::static_check<cxx14::is_volatile<volatile int>::value>();
  ttfix::static_check<cxx14::is_volatile<const volatile int>::value>();
  ttfix::static_check<!cxx14::is_volatile<int>::value>();
  ttfix::static_check<!cxx14::is_volatile<const int>::value>();
  ttfix::static_check<!cxx14::is_volatile<volatile int&>::value>();

  EXPECT_TRUE(cxx14::is_const<const int>::value);
  EXPECT_TRUE(cxx14::is_const<const volatile int>::value);
  EXPECT_FALSE(cxx14::is_const<int>::value);
  EXPECT_FALSE(cxx14::is_const<const int&>::value);
  EXPECT_TRUE(cxx14::is_volatile<volatile int>::value);
  EXPECT_FALSE(cxx14::is_volatile<int>::value);
}

// CONTRACT: type_traits:A23
TEST(TypeTraitsProperty, IsEmpty)
{
  ttfix::static_check<cxx14::is_empty<ttfix::Empty>::value>();
  ttfix::static_check<cxx14::is_empty<const ttfix::Empty>::value>();
  ttfix::static_check<!cxx14::is_empty<ttfix::EmptyUnion>::value>();
  ttfix::static_check<!cxx14::is_empty<ttfix::NonEmpty>::value>();
  ttfix::static_check<!cxx14::is_empty<int>::value>();
  ttfix::static_check<!cxx14::is_empty<ttfix::Empty&>::value>();

  EXPECT_TRUE(cxx14::is_empty<ttfix::Empty>::value);
  EXPECT_TRUE(cxx14::is_empty<const ttfix::Empty>::value);
  EXPECT_FALSE(cxx14::is_empty<ttfix::EmptyUnion>::value);
  EXPECT_FALSE(cxx14::is_empty<ttfix::NonEmpty>::value);
  EXPECT_FALSE(cxx14::is_empty<int>::value);
}

// CONTRACT: type_traits:A24
// CONTRACT: type_traits:A25
TEST(TypeTraitsProperty, SignedAndUnsigned)
{
  ttfix::static_check<cxx14::is_signed<int>::value>();
  ttfix::static_check<cxx14::is_signed<short>::value>();
  ttfix::static_check<cxx14::is_signed<long>::value>();
  ttfix::static_check<cxx14::is_signed<signed char>::value>();
  // std 语义：浮点类型判有符号。
  ttfix::static_check<cxx14::is_signed<float>::value>();
  ttfix::static_check<cxx14::is_signed<double>::value>();
  ttfix::static_check<!cxx14::is_signed<unsigned int>::value>();
  ttfix::static_check<!cxx14::is_signed<bool>::value>();
  ttfix::static_check<!cxx14::is_signed<ttfix::Color>::value>();

  ttfix::static_check<cxx14::is_unsigned<bool>::value>();
  ttfix::static_check<cxx14::is_unsigned<unsigned int>::value>();
  ttfix::static_check<cxx14::is_unsigned<unsigned char>::value>();
  ttfix::static_check<!cxx14::is_unsigned<int>::value>();
  ttfix::static_check<!cxx14::is_unsigned<float>::value>();

  // char / wchar_t 的符号性由实现定义：按语言事实 ((T)-1 < (T)0) 推导
  // （契约 §9；不写死平台假设，16 位 wchar_t 平台自动得到相反结果）。
  ttfix::static_check<cxx14::is_signed<char>::value == (((char)-1) < 0)>();
  ttfix::static_check<cxx14::is_signed<wchar_t>::value == (((wchar_t)-1) < 0)>();
  ttfix::static_check<cxx14::is_unsigned<char>::value == !(((char)-1) < 0)>();
  ttfix::static_check<cxx14::is_unsigned<wchar_t>::value
                      == !(((wchar_t)-1) < 0)>();

  EXPECT_TRUE(cxx14::is_signed<int>::value);
  EXPECT_TRUE(cxx14::is_signed<float>::value);
  EXPECT_FALSE(cxx14::is_signed<unsigned int>::value);
  EXPECT_TRUE(cxx14::is_unsigned<bool>::value);
  EXPECT_TRUE(cxx14::is_unsigned<unsigned int>::value);
  EXPECT_FALSE(cxx14::is_unsigned<int>::value);
  EXPECT_EQ(cxx14::is_signed<char>::value, (((char)-1) < 0));
  EXPECT_EQ(cxx14::is_unsigned<wchar_t>::value, !(((wchar_t)-1) < 0));
}

// CONTRACT: type_traits:A26
TEST(TypeTraitsProperty, HasVirtualDestructor)
{
  ttfix::static_check<cxx14::has_virtual_destructor<ttfix::Poly>::value>();
  ttfix::static_check<cxx14::has_virtual_destructor<ttfix::VirtualDtor>::value>();
  ttfix::static_check<!cxx14::has_virtual_destructor<ttfix::NonVirtualDtor>::value>();
  ttfix::static_check<!cxx14::has_virtual_destructor<ttfix::NonEmpty>::value>();
  ttfix::static_check<!cxx14::has_virtual_destructor<int>::value>();

  EXPECT_TRUE(cxx14::has_virtual_destructor<ttfix::Poly>::value);
  EXPECT_TRUE(cxx14::has_virtual_destructor<ttfix::VirtualDtor>::value);
  EXPECT_FALSE(cxx14::has_virtual_destructor<ttfix::NonVirtualDtor>::value);
  EXPECT_FALSE(cxx14::has_virtual_destructor<int>::value);
}

// CONTRACT: type_traits:A27
TEST(TypeTraitsProperty, IsSame)
{
  ttfix::static_check<cxx14::is_same<int, int>::value>();
  ttfix::static_check<cxx14::is_same<void, void>::value>();
  ttfix::static_check<cxx14::is_same<ttfix::Base, ttfix::Base>::value>();
  ttfix::static_check<cxx14::is_same<int&, int&>::value>();
  ttfix::static_check<cxx14::is_same<int*, int*>::value>();
  ttfix::static_check<!cxx14::is_same<int, const int>::value>();
  ttfix::static_check<!cxx14::is_same<int, long>::value>();
  ttfix::static_check<!cxx14::is_same<int&, int>::value>();
  ttfix::static_check<!cxx14::is_same<const int*, int*>::value>();

  EXPECT_TRUE((cxx14::is_same<int, int>::value));
  EXPECT_TRUE((cxx14::is_same<int&, int&>::value));
  EXPECT_FALSE((cxx14::is_same<int, const int>::value));
  EXPECT_FALSE((cxx14::is_same<int, long>::value));
  EXPECT_FALSE((cxx14::is_same<int&, int>::value));
}

// CONTRACT: type_traits:A28
TEST(TypeTraitsProperty, IsBaseOf)
{
  ttfix::static_check<cxx14::is_base_of<ttfix::Base, ttfix::Derived>::value>();
  ttfix::static_check<cxx14::is_base_of<ttfix::Base, ttfix::Base>::value>();
  ttfix::static_check<!cxx14::is_base_of<ttfix::Derived, ttfix::Base>::value>();
  ttfix::static_check<!cxx14::is_base_of<ttfix::Base, ttfix::Empty>::value>();
  ttfix::static_check<!cxx14::is_base_of<int, int>::value>();
  // std 语义：cv 限定被忽略、访问性被忽略（私有基类仍是基类）。
  ttfix::static_check<cxx14::is_base_of<const ttfix::Base, ttfix::Derived>::value>();
  ttfix::static_check<cxx14::is_base_of<ttfix::Base, const ttfix::Derived>::value>();
  ttfix::static_check<
      cxx14::is_base_of<ttfix::PrivateBase, ttfix::PrivateDerived>::value>();

  EXPECT_TRUE((cxx14::is_base_of<ttfix::Base, ttfix::Derived>::value));
  EXPECT_TRUE((cxx14::is_base_of<ttfix::Base, ttfix::Base>::value));
  EXPECT_FALSE((cxx14::is_base_of<ttfix::Derived, ttfix::Base>::value));
  EXPECT_FALSE((cxx14::is_base_of<ttfix::Base, ttfix::Empty>::value));
  EXPECT_FALSE((cxx14::is_base_of<int, int>::value));
  EXPECT_TRUE((cxx14::is_base_of<ttfix::PrivateBase,
                                 ttfix::PrivateDerived>::value));
}
