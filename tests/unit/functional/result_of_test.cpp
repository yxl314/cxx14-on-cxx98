// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// functional 单元测试：result_of 弱结果类型（契约驱动，从
// docs/test-contract/functional.md 的 A/B 契约行出发）。
//
// 契约行：#51（functional_contract::result_of 内部契约公开化：弱结果类型口径）、
//          #52（functional_contract::_Weak_has 存在性探测）、
//          #53（cxx14::result_of 公开名，B 类：实参类型不参与推导）。
// 只使用公开接口：<cxx14/functional/functional.hpp>。
// 无平台/编译器分支：类型推导结果全部用静态类型相等/嵌套 type 探针断言。

#include <gtest/gtest.h>

#include <cxx14/functional/functional.hpp>

#include "unit/functional/support_functional_fixtures.hpp"

// CONTRACT: functional:53
TEST(FunctionalResultOf, WeakResultTypeOfCallables)
{
  // 带 result_type 的函数对象：取 result_type。
  EXPECT_TRUE((functional_test::same_type<
               int, cxx14::result_of<functional_test::Unary(int)>::type>::value));
  EXPECT_TRUE((functional_test::same_type<
               int, cxx14::result_of<functional_test::Nullary()>::type>::value));

  // 0~8 元定长分派：每个元数都由 result_of 特化得到同一 result_type。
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

  // B 类边界：实参类型不参与推导（签名实参被忽略，只看可调用体的弱结果类型）。
  EXPECT_TRUE((functional_test::same_type<
               int, cxx14::result_of<functional_test::Binary(
                        double, const char*)>::type>::value));
}

// CONTRACT: functional:53
TEST(FunctionalResultOf, FunctionAndMemberPointerTypes)
{
  typedef int (*int_unary_pointer)(int);
  typedef int (&int_unary_reference)(int);
  typedef int (functional_test::Widget::*int_member_function)(int) const;
  typedef int functional_test::Widget::*int_member_object;

  // 函数指针与函数类型由类型本身推导（TR1 口径，无需 result_type）。
  EXPECT_TRUE((functional_test::same_type<
               int, cxx14::result_of<int_unary_pointer(int)>::type>::value));
  EXPECT_TRUE((functional_test::same_type<
               int, cxx14::result_of<int_unary_reference(int)>::type>::value));

  // 成员函数指针：0~8 元形态均由类型推导。
  EXPECT_TRUE((functional_test::same_type<
               int,
               cxx14::result_of<int_member_function(
                   functional_test::Widget&, int)>::type>::value));
  typedef int (functional_test::Widget::*nullary_member)() const;
  EXPECT_TRUE((functional_test::same_type<
               int,
               cxx14::result_of<nullary_member(
                   functional_test::Widget&)>::type>::value));

  // 成员数据指针：弱结果类型是 _Res&（C++14 INVOKE 语义）。
  EXPECT_TRUE((functional_test::same_type<
               int&,
               cxx14::result_of<int_member_object(
                   functional_test::Widget&)>::type>::value));
  EXPECT_TRUE((functional_test::same_type<
               int&,
               cxx14::result_of<int_member_object(
                   functional_test::Widget*)>::type>::value));
}

// CONTRACT: functional:53
TEST(FunctionalResultOf, ReferenceWrapperDelegatesToUnderlying)
{
  typedef cxx14::reference_wrapper<functional_test::Unary> unary_reference;
  EXPECT_TRUE((functional_test::same_type<
               int, cxx14::result_of<unary_reference(int)>::type>::value));

  // 同质：包装器本身没有 result_type 成员，但弱结果类型委托底层 T。
  typedef int functional_test::Widget::*int_member_object;
  typedef cxx14::reference_wrapper<int_member_object> member_object_reference;
  EXPECT_TRUE((functional_test::same_type<
               int&,
               cxx14::result_of<member_object_reference(
                   functional_test::Widget&)>::type>::value));
}

// CONTRACT: functional:53
TEST(FunctionalResultOf, NoResultTypeMeansNoType)
{
  // 无 result_type 的对象：result_of 干净地没有嵌套 type（SFINAE 可探测）。
  EXPECT_FALSE((functional_test::has_nested_type<
                cxx14::result_of<
                    functional_test::NoResultUnary(int)> >::value));
  EXPECT_FALSE((functional_test::has_nested_type<
                cxx14::result_of<
                    functional_test::NoResultNullary()> >::value));

  // 反例：带 result_type 的同型调用有嵌套 type（避免“永远没有 type”的假绿）。
  EXPECT_TRUE((functional_test::has_nested_type<
               cxx14::result_of<functional_test::Unary(int)> >::value));
}

// CONTRACT: functional:51
TEST(FunctionalResultOf, InternalContractIsSameEntity)
{
  // functional_contract::result_of 与 cxx14::result_of 是同一实体（using 绑定）。
  EXPECT_TRUE((functional_test::same_type<
               cxx14::result_of<functional_test::Unary(int)>::type,
               cxx14::functional_contract::result_of<
                   functional_test::Unary(int)>::type>::value));
  EXPECT_TRUE((functional_test::same_type<
               int, cxx14::functional_contract::result_of<
                        functional_test::Unary(int)>::type>::value));
}

// CONTRACT: functional:52
TEST(FunctionalResultOf, WeakHasExistenceProbe)
{
  typedef cxx14::functional_contract::_Weak_has<
      functional_test::Unary> weak_unary;

  EXPECT_TRUE(weak_unary::value);
  EXPECT_TRUE((cxx14::functional_contract::_Weak_has<
               functional_test::Nullary>::value));
  EXPECT_TRUE((cxx14::functional_contract::_Weak_has<
               const functional_test::Unary>::value));   // remove_cv 后探测
  EXPECT_FALSE((cxx14::functional_contract::_Weak_has<
                functional_test::NoResultUnary>::value));
  EXPECT_FALSE((cxx14::functional_contract::_Weak_has<int>::value));

  // 引用/成员数据指针的弱结果类型是引用：_Weak_has 必须先 remove_reference。
  typedef int functional_test::Widget::*int_member_object;
  EXPECT_TRUE((cxx14::functional_contract::_Weak_has<
               int_member_object>::value));
}
