// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/functional/functional.hpp>

#include "unit/functional/support_functional_fixtures.hpp"

TEST(FunctionalResultOf, WeakResultTypeOfCallables)
{
  EXPECT_TRUE((functional_test::same_type<
               int, cxx14::result_of<functional_test::Unary(int)>::type>::value));
  EXPECT_TRUE((functional_test::same_type<
               int, cxx14::result_of<functional_test::Nullary()>::type>::value));

  EXPECT_TRUE((functional_test::same_type<int,
               cxx14::result_of<functional_test::Binary(int, int)>::type>::value));
  EXPECT_TRUE((functional_test::same_type<int,
               cxx14::result_of<functional_test::Ternary(int, int, int)>::type>::value));
  EXPECT_TRUE((functional_test::same_type<int,
               cxx14::result_of<functional_test::Quaternary(
                   int, int, int, int)>::type>::value));
  EXPECT_TRUE((functional_test::same_type<int,
               cxx14::result_of<functional_test::Quinary(
                   int, int, int, int, int)>::type>::value));
  EXPECT_TRUE((functional_test::same_type<int,
               cxx14::result_of<functional_test::Senary(
                   int, int, int, int, int, int)>::type>::value));
  EXPECT_TRUE((functional_test::same_type<int,
               cxx14::result_of<functional_test::Septenary(
                   int, int, int, int, int, int, int)>::type>::value));
  EXPECT_TRUE((functional_test::same_type<int,
               cxx14::result_of<functional_test::Octonary(
                   int, int, int, int, int, int, int, int)>::type>::value));

  EXPECT_TRUE((functional_test::same_type<
               int, cxx14::result_of<functional_test::Binary(
                        double, const char*)>::type>::value));
}

TEST(FunctionalResultOf, FunctionAndMemberPointerTypes)
{
  typedef int (*int_unary_pointer)(int);
  typedef int (&int_unary_reference)(int);
  typedef int (functional_test::Widget::*int_member_function)(int) const;
  typedef int functional_test::Widget::*int_member_object;

  EXPECT_TRUE((functional_test::same_type<
               int, cxx14::result_of<int_unary_pointer(int)>::type>::value));
  EXPECT_TRUE((functional_test::same_type<
               int, cxx14::result_of<int_unary_reference(int)>::type>::value));

  EXPECT_TRUE((functional_test::same_type<
               int,
               cxx14::result_of<int_member_function(
                   functional_test::Widget&, int)>::type>::value));
  typedef int (functional_test::Widget::*nullary_member)() const;
  EXPECT_TRUE((functional_test::same_type<
               int,
               cxx14::result_of<nullary_member(
                   functional_test::Widget&)>::type>::value));

  EXPECT_TRUE((functional_test::same_type<
               int&,
               cxx14::result_of<int_member_object(
                   functional_test::Widget&)>::type>::value));
  EXPECT_TRUE((functional_test::same_type<
               int&,
               cxx14::result_of<int_member_object(
                   functional_test::Widget*)>::type>::value));
}

TEST(FunctionalResultOf, ReferenceWrapperDelegatesToUnderlying)
{
  typedef cxx14::reference_wrapper<functional_test::Unary> unary_reference;
  EXPECT_TRUE((functional_test::same_type<
               int, cxx14::result_of<unary_reference(int)>::type>::value));

  typedef int functional_test::Widget::*int_member_object;
  typedef cxx14::reference_wrapper<int_member_object> member_object_reference;
  EXPECT_TRUE((functional_test::same_type<
               int&,
               cxx14::result_of<member_object_reference(
                   functional_test::Widget&)>::type>::value));
}

TEST(FunctionalResultOf, NoResultTypeMeansNoType)
{
  EXPECT_FALSE((functional_test::has_nested_type<
                cxx14::result_of<
                    functional_test::NoResultUnary(int)> >::value));
  EXPECT_FALSE((functional_test::has_nested_type<
                cxx14::result_of<
                    functional_test::NoResultNullary()> >::value));

  EXPECT_TRUE((functional_test::has_nested_type<
               cxx14::result_of<functional_test::Unary(int)> >::value));
}

TEST(FunctionalResultOf, InternalContractIsSameEntity)
{
  EXPECT_TRUE((functional_test::same_type<
               cxx14::result_of<functional_test::Unary(int)>::type,
               cxx14::functional_contract::result_of<
                   functional_test::Unary(int)>::type>::value));
  EXPECT_TRUE((functional_test::same_type<
               int, cxx14::functional_contract::result_of<
                        functional_test::Unary(int)>::type>::value));
}

TEST(FunctionalResultOf, WeakHasExistenceProbe)
{
  typedef cxx14::functional_contract::_Weak_has<
      functional_test::Unary> weak_unary;

  EXPECT_TRUE(weak_unary::value);
  EXPECT_TRUE((cxx14::functional_contract::_Weak_has<
               functional_test::Nullary>::value));
  EXPECT_TRUE((cxx14::functional_contract::_Weak_has<
               const functional_test::Unary>::value));
  EXPECT_FALSE((cxx14::functional_contract::_Weak_has<
                functional_test::NoResultUnary>::value));
  EXPECT_FALSE((cxx14::functional_contract::_Weak_has<int>::value));

  typedef int functional_test::Widget::*int_member_object;
  EXPECT_TRUE((cxx14::functional_contract::_Weak_has<
               int_member_object>::value));
}
