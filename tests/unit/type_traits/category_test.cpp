// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/type_traits/type_traits.hpp>

#include "unit/type_traits/support_type_traits_fixtures.hpp"

TEST(TypeTraitsCategory, IsVoid)
{
  ttfix::static_check<cxx14::is_void<void>::value>();
  ttfix::static_check<cxx14::is_void<const void>::value>();
  ttfix::static_check<cxx14::is_void<volatile void>::value>();
  ttfix::static_check<cxx14::is_void<const volatile void>::value>();
  ttfix::static_check<!cxx14::is_void<int>::value>();
  ttfix::static_check<!cxx14::is_void<void*>::value>();

  EXPECT_TRUE(cxx14::is_void<void>::value);
  EXPECT_TRUE(cxx14::is_void<const void>::value);
  EXPECT_TRUE(cxx14::is_void<volatile void>::value);
  EXPECT_TRUE(cxx14::is_void<const volatile void>::value);
  EXPECT_FALSE(cxx14::is_void<int>::value);
  EXPECT_FALSE(cxx14::is_void<void*>::value);
  EXPECT_FALSE(cxx14::is_void<int&>::value);
}

TEST(TypeTraitsCategory, IsIntegral)
{
  ttfix::static_check<cxx14::is_integral<bool>::value>();
  ttfix::static_check<cxx14::is_integral<char>::value>();
  ttfix::static_check<cxx14::is_integral<signed char>::value>();
  ttfix::static_check<cxx14::is_integral<unsigned char>::value>();
  ttfix::static_check<cxx14::is_integral<wchar_t>::value>();
  ttfix::static_check<cxx14::is_integral<short>::value>();
  ttfix::static_check<cxx14::is_integral<unsigned short>::value>();
  ttfix::static_check<cxx14::is_integral<int>::value>();
  ttfix::static_check<cxx14::is_integral<unsigned int>::value>();
  ttfix::static_check<cxx14::is_integral<long>::value>();
  ttfix::static_check<cxx14::is_integral<unsigned long>::value>();
  ttfix::static_check<cxx14::is_integral<const int>::value>();
  ttfix::static_check<cxx14::is_integral<volatile unsigned long>::value>();
  ttfix::static_check<!cxx14::is_integral<float>::value>();
  ttfix::static_check<!cxx14::is_integral<ttfix::Color>::value>();
  ttfix::static_check<!cxx14::is_integral<int*>::value>();

  EXPECT_TRUE(cxx14::is_integral<int>::value);
  EXPECT_TRUE(cxx14::is_integral<bool>::value);
  EXPECT_TRUE(cxx14::is_integral<const int>::value);
  EXPECT_FALSE(cxx14::is_integral<float>::value);
  EXPECT_FALSE(cxx14::is_integral<ttfix::Color>::value);
  EXPECT_FALSE(cxx14::is_integral<int&>::value);
}

TEST(TypeTraitsCategory, IsFloatingPoint)
{
  ttfix::static_check<cxx14::is_floating_point<float>::value>();
  ttfix::static_check<cxx14::is_floating_point<double>::value>();
  ttfix::static_check<cxx14::is_floating_point<long double>::value>();
  ttfix::static_check<cxx14::is_floating_point<const double>::value>();
  ttfix::static_check<!cxx14::is_floating_point<int>::value>();
  ttfix::static_check<!cxx14::is_floating_point<bool>::value>();
  ttfix::static_check<!cxx14::is_floating_point<double*>::value>();

  EXPECT_TRUE(cxx14::is_floating_point<float>::value);
  EXPECT_TRUE(cxx14::is_floating_point<double>::value);
  EXPECT_TRUE(cxx14::is_floating_point<long double>::value);
  EXPECT_TRUE(cxx14::is_floating_point<const double>::value);
  EXPECT_FALSE(cxx14::is_floating_point<int>::value);
  EXPECT_FALSE(cxx14::is_floating_point<double&>::value);
}

TEST(TypeTraitsCategory, IsArray)
{
  ttfix::static_check<cxx14::is_array<int[3]>::value>();
  ttfix::static_check<cxx14::is_array<int[]>::value>();
  ttfix::static_check<cxx14::is_array<int[2][3]>::value>();
  ttfix::static_check<cxx14::is_array<const int[3]>::value>();
  ttfix::static_check<!cxx14::is_array<int>::value>();
  ttfix::static_check<!cxx14::is_array<int*>::value>();
  ttfix::static_check<!cxx14::is_array<void>::value>();

  EXPECT_TRUE(cxx14::is_array<int[3]>::value);
  EXPECT_TRUE(cxx14::is_array<int[]>::value);
  EXPECT_TRUE(cxx14::is_array<int[2][3]>::value);
  EXPECT_TRUE(cxx14::is_array<const int[3]>::value);
  EXPECT_FALSE(cxx14::is_array<int>::value);
  EXPECT_FALSE(cxx14::is_array<int*>::value);
}

TEST(TypeTraitsCategory, IsPointer)
{
  ttfix::static_check<cxx14::is_pointer<int*>::value>();
  ttfix::static_check<cxx14::is_pointer<const int*>::value>();
  ttfix::static_check<cxx14::is_pointer<int**>::value>();
  ttfix::static_check<cxx14::is_pointer<void*>::value>();
  ttfix::static_check<cxx14::is_pointer<int (*)()>::value>();
  ttfix::static_check<cxx14::is_pointer<int* const>::value>();
  ttfix::static_check<!cxx14::is_pointer<int>::value>();
  ttfix::static_check<!cxx14::is_pointer<int&>::value>();
  ttfix::static_check<!cxx14::is_pointer<int[3]>::value>();
  ttfix::static_check<!cxx14::is_pointer<int ttfix::MemberHolder::*>::value>();

  EXPECT_TRUE(cxx14::is_pointer<int*>::value);
  EXPECT_TRUE(cxx14::is_pointer<int* const>::value);
  EXPECT_TRUE(cxx14::is_pointer<int (*)()>::value);
  EXPECT_FALSE(cxx14::is_pointer<int>::value);
  EXPECT_FALSE(cxx14::is_pointer<int&>::value);
  EXPECT_FALSE(cxx14::is_pointer<int ttfix::MemberHolder::*>::value);
}

TEST(TypeTraitsCategory, References)
{
  ttfix::static_check<cxx14::is_lvalue_reference<int&>::value>();
  ttfix::static_check<cxx14::is_lvalue_reference<const int&>::value>();
  ttfix::static_check<cxx14::is_lvalue_reference<int (&)[3]>::value>();
  ttfix::static_check<!cxx14::is_lvalue_reference<int>::value>();
  ttfix::static_check<!cxx14::is_lvalue_reference<int*>::value>();

  ttfix::static_check<!cxx14::is_rvalue_reference<int>::value>();
  ttfix::static_check<!cxx14::is_rvalue_reference<int&>::value>();
  ttfix::static_check<!cxx14::is_rvalue_reference<const int&>::value>();
  ttfix::static_check<!cxx14::is_rvalue_reference<int*>::value>();
  ttfix::static_check<!cxx14::is_rvalue_reference<void>::value>();

  ttfix::static_check<cxx14::is_reference<int&>::value>();
  ttfix::static_check<cxx14::is_reference<const int&>::value>();
  ttfix::static_check<!cxx14::is_reference<int>::value>();
  ttfix::static_check<!cxx14::is_reference<int*>::value>();

  EXPECT_TRUE(cxx14::is_lvalue_reference<int&>::value);
  EXPECT_TRUE(cxx14::is_lvalue_reference<int (&)[3]>::value);
  EXPECT_FALSE(cxx14::is_lvalue_reference<int>::value);
  EXPECT_FALSE(cxx14::is_rvalue_reference<int>::value);
  EXPECT_FALSE(cxx14::is_rvalue_reference<int&>::value);
  EXPECT_TRUE(cxx14::is_reference<const int&>::value);
  EXPECT_FALSE(cxx14::is_reference<int>::value);
}

TEST(TypeTraitsCategory, IsEnum)
{
  ttfix::static_check<cxx14::is_enum<ttfix::Color>::value>();
  ttfix::static_check<cxx14::is_enum<ttfix::BigEnum>::value>();
  ttfix::static_check<cxx14::is_enum<const ttfix::Color>::value>();
  ttfix::static_check<!cxx14::is_enum<int>::value>();
  ttfix::static_check<!cxx14::is_enum<ttfix::Empty>::value>();
  ttfix::static_check<!cxx14::is_enum<ttfix::Color&>::value>();

  EXPECT_TRUE(cxx14::is_enum<ttfix::Color>::value);
  EXPECT_TRUE(cxx14::is_enum<ttfix::BigEnum>::value);
  EXPECT_FALSE(cxx14::is_enum<int>::value);
  EXPECT_FALSE(cxx14::is_enum<ttfix::Color&>::value);
}

TEST(TypeTraitsCategory, IsUnionAndIsClass)
{
  ttfix::static_check<cxx14::is_union<ttfix::EmptyUnion>::value>();
  ttfix::static_check<!cxx14::is_class<ttfix::EmptyUnion>::value>();
  ttfix::static_check<cxx14::is_class<ttfix::Base>::value>();
  ttfix::static_check<cxx14::is_class<ttfix::Empty>::value>();
  ttfix::static_check<cxx14::is_class<const ttfix::Base>::value>();
  ttfix::static_check<!cxx14::is_union<ttfix::Base>::value>();
  ttfix::static_check<!cxx14::is_class<int>::value>();
  ttfix::static_check<!cxx14::is_union<int>::value>();
  ttfix::static_check<!cxx14::is_class<ttfix::Color>::value>();
  ttfix::static_check<!cxx14::is_union<ttfix::Color>::value>();

  EXPECT_TRUE(cxx14::is_union<ttfix::EmptyUnion>::value);
  EXPECT_FALSE(cxx14::is_class<ttfix::EmptyUnion>::value);
  EXPECT_TRUE(cxx14::is_class<ttfix::Base>::value);
  EXPECT_FALSE(cxx14::is_union<ttfix::Base>::value);
  EXPECT_FALSE(cxx14::is_class<int>::value);
}

TEST(TypeTraitsCategory, IsFunction)
{
  ttfix::static_check<cxx14::is_function<void ()>::value>();
  ttfix::static_check<cxx14::is_function<int ()>::value>();
  ttfix::static_check<cxx14::is_function<int (int, double)>::value>();
  ttfix::static_check<!cxx14::is_function<void (*)()>::value>();
  ttfix::static_check<!cxx14::is_function<void (&)()>::value>();
  ttfix::static_check<!cxx14::is_function<int>::value>();
  ttfix::static_check<!cxx14::is_function<void (ttfix::MemberHolder::*)()>::value>();

  EXPECT_TRUE(cxx14::is_function<void ()>::value);
  EXPECT_TRUE(cxx14::is_function<int (int, double)>::value);
  EXPECT_FALSE(cxx14::is_function<void (*)()>::value);
  EXPECT_FALSE(cxx14::is_function<void (&)()>::value);
  EXPECT_FALSE(cxx14::is_function<int>::value);
}

TEST(TypeTraitsCategory, MemberPointers)
{
  typedef int ttfix::MemberHolder::*member_object;
  typedef void (ttfix::MemberHolder::*member_function)();
  typedef int (ttfix::MemberHolder::*const_member_function)() const;

  ttfix::static_check<cxx14::is_member_pointer<member_object>::value>();
  ttfix::static_check<cxx14::is_member_pointer<member_function>::value>();
  ttfix::static_check<cxx14::is_member_pointer<const_member_function>::value>();
  ttfix::static_check<!cxx14::is_member_pointer<int*>::value>();
  ttfix::static_check<!cxx14::is_member_pointer<int>::value>();

  ttfix::static_check<cxx14::is_member_object_pointer<member_object>::value>();
  ttfix::static_check<!cxx14::is_member_object_pointer<member_function>::value>();
  ttfix::static_check<!cxx14::is_member_object_pointer<int*>::value>();

  ttfix::static_check<cxx14::is_member_function_pointer<member_function>::value>();
  ttfix::static_check<cxx14::is_member_function_pointer<const_member_function>::value>();
  ttfix::static_check<!cxx14::is_member_function_pointer<member_object>::value>();
  ttfix::static_check<!cxx14::is_member_function_pointer<int*>::value>();

  EXPECT_TRUE(cxx14::is_member_pointer<member_object>::value);
  EXPECT_TRUE(cxx14::is_member_pointer<member_function>::value);
  EXPECT_TRUE(cxx14::is_member_object_pointer<member_object>::value);
  EXPECT_FALSE(cxx14::is_member_object_pointer<member_function>::value);
  EXPECT_TRUE(cxx14::is_member_function_pointer<member_function>::value);
  EXPECT_TRUE(cxx14::is_member_function_pointer<const_member_function>::value);
  EXPECT_FALSE(cxx14::is_member_function_pointer<member_object>::value);
  EXPECT_FALSE(cxx14::is_member_pointer<int*>::value);
}
