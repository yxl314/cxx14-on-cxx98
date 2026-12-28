// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/functional/functional.hpp>

#include <string>

#include "unit/functional/support_functional_fixtures.hpp"

TEST(FunctionalBind, PlaceholdersAndArity)
{
  (void)cxx14::placeholders::_1;
  (void)cxx14::placeholders::_2;
  (void)cxx14::placeholders::_3;
  (void)cxx14::placeholders::_4;
  (void)cxx14::placeholders::_5;
  (void)cxx14::placeholders::_6;
  (void)cxx14::placeholders::_7;
  (void)cxx14::placeholders::_8;
  (void)cxx14::placeholders::_9;
  (void)cxx14::placeholders::_10;
  (void)cxx14::placeholders::_11;
  (void)cxx14::placeholders::_12;
  (void)cxx14::placeholders::_13;
  (void)cxx14::placeholders::_14;
  (void)cxx14::placeholders::_15;
  (void)cxx14::placeholders::_16;
  (void)cxx14::placeholders::_17;
  (void)cxx14::placeholders::_18;
  (void)cxx14::placeholders::_19;
  (void)cxx14::placeholders::_20;
  (void)cxx14::placeholders::_21;
  (void)cxx14::placeholders::_22;
  (void)cxx14::placeholders::_23;
  (void)cxx14::placeholders::_24;
  (void)cxx14::placeholders::_25;
  (void)cxx14::placeholders::_26;
  (void)cxx14::placeholders::_27;
  (void)cxx14::placeholders::_28;
  (void)cxx14::placeholders::_29;

  int a1 = 10;
  int a2 = 20;
  EXPECT_EQ(20, cxx14::bind(&functional_test::free_sum1,
                            cxx14::placeholders::_2)(a1, a2));
  EXPECT_EQ(30, cxx14::bind(&functional_test::free_sum2,
                            cxx14::placeholders::_2,
                            cxx14::placeholders::_1)(a1, a2));
  EXPECT_EQ(20, cxx14::bind(&functional_test::free_sum2,
                            cxx14::placeholders::_1,
                            cxx14::placeholders::_1)(a1, a2));

  EXPECT_EQ(9, cxx14::is_placeholder<
               const cxx14::_Placeholder<9> >::value);
  EXPECT_EQ(29, cxx14::is_placeholder<
                const cxx14::_Placeholder<29> >::value);
}

TEST(FunctionalBind, IsPlaceholderTrait)
{
  EXPECT_EQ(1, cxx14::is_placeholder<cxx14::_Placeholder<1> >::value);
  EXPECT_EQ(3, cxx14::is_placeholder<cxx14::_Placeholder<3> >::value);
  EXPECT_EQ(7, cxx14::is_placeholder<
               const cxx14::_Placeholder<7> >::value);
  EXPECT_EQ(29, cxx14::is_placeholder<
                const cxx14::_Placeholder<29> >::value);
  EXPECT_EQ(0, cxx14::is_placeholder<int>::value);
  EXPECT_EQ(0, cxx14::is_placeholder<
               cxx14::reference_wrapper<int> >::value);
}

TEST(FunctionalBind, IsBindExpressionTrait)
{
  typedef cxx14::_Bind<int (*)(int)> plain_bind_type;
  typedef cxx14::_Bind_result<int, int (*)(int)> explicit_bind_type;

  EXPECT_TRUE((cxx14::is_bind_expression<plain_bind_type>::value));
  EXPECT_TRUE((cxx14::is_bind_expression<
               const plain_bind_type>::value));
  EXPECT_TRUE((cxx14::is_bind_expression<explicit_bind_type>::value));
  EXPECT_FALSE((cxx14::is_bind_expression<int>::value));
  EXPECT_FALSE((cxx14::is_bind_expression<
                functional_test::Unary>::value));

  int a1 = 1;
  int a2 = 2;
  EXPECT_EQ(3, cxx14::bind(&functional_test::free_sum2,
                           cxx14::placeholders::_1,
                           cxx14::placeholders::_2)(a1, a2));
}

TEST(FunctionalBind, IsReferenceWrapperTrait)
{
  EXPECT_TRUE((cxx14::is_reference_wrapper<
               cxx14::reference_wrapper<int> >::value));
  EXPECT_TRUE((cxx14::is_reference_wrapper<
               cxx14::reference_wrapper<
                   functional_test::Widget> >::value));
  EXPECT_FALSE((cxx14::is_reference_wrapper<int>::value));
  EXPECT_FALSE((cxx14::is_reference_wrapper<int&>::value));

  int value = 3;
  cxx14::reference_wrapper<int> wrapper = cxx14::ref(value);
  EXPECT_TRUE((cxx14::is_reference_wrapper<
               cxx14::reference_wrapper<int> >::value));
  EXPECT_EQ(3, wrapper.get());
}

TEST(FunctionalBind, BasicFormsAndArity)
{
  EXPECT_EQ(11, cxx14::bind(&functional_test::free_nullary)());

  EXPECT_EQ(1, cxx14::bind(&functional_test::free_sum1, 1)());
  EXPECT_EQ(3, cxx14::bind(&functional_test::free_sum2, 1, 2)());
  EXPECT_EQ(6, cxx14::bind(&functional_test::free_sum3, 1, 2, 3)());
  EXPECT_EQ(10, cxx14::bind(&functional_test::free_sum4, 1, 2, 3, 4)());
  EXPECT_EQ(15, cxx14::bind(&functional_test::free_sum5, 1, 2, 3, 4, 5)());
  EXPECT_EQ(21, cxx14::bind(&functional_test::free_sum6,
                            1, 2, 3, 4, 5, 6)());
  EXPECT_EQ(28, cxx14::bind(&functional_test::free_sum7,
                            1, 2, 3, 4, 5, 6, 7)());
  EXPECT_EQ(36, cxx14::bind(&functional_test::free_sum8,
                            1, 2, 3, 4, 5, 6, 7, 8)());

  int a1 = 1;
  int a2 = 2;
  int a3 = 3;
  int a4 = 4;
  int a5 = 5;
  int a6 = 6;
  int a7 = 7;
  int a8 = 8;

  EXPECT_EQ(2, cxx14::bind(&functional_test::free_sum1,
                           cxx14::placeholders::_1)(a2));
  EXPECT_EQ(5, cxx14::bind(&functional_test::free_sum2,
                           cxx14::placeholders::_1, a3)(a2));
  EXPECT_EQ(36, cxx14::bind(&functional_test::free_sum8,
                            cxx14::placeholders::_1,
                            cxx14::placeholders::_2,
                            cxx14::placeholders::_3,
                            cxx14::placeholders::_4,
                            cxx14::placeholders::_5,
                            cxx14::placeholders::_6,
                            cxx14::placeholders::_7,
                            cxx14::placeholders::_8)(
                    a1, a2, a3, a4, a5, a6, a7, a8));

  EXPECT_EQ(14, cxx14::bind(&functional_test::free_sum2,
                            cxx14::bind(&functional_test::free_unary,
                                        cxx14::placeholders::_1),
                            cxx14::placeholders::_2)(a1, a2));

  functional_test::Widget widget(5);
  EXPECT_EQ(8, cxx14::bind(&functional_test::Widget::add,
                           &widget, 3)());
  EXPECT_EQ(8, widget.value);
  EXPECT_EQ(9, cxx14::bind(&functional_test::Widget::add_const,
                           cxx14::cref(widget), 1)());

  int& member_reference = cxx14::bind(&functional_test::Widget::value,
                                      cxx14::placeholders::_1)(widget);
  member_reference = 9;
  EXPECT_EQ(9, widget.value);
  int& member_reference_from_pointer = cxx14::bind(
      &functional_test::Widget::value, &widget)();
  member_reference_from_pointer = 10;
  EXPECT_EQ(10, widget.value);
}

TEST(FunctionalBind, BoundArgumentDecayAndReference)
{
  functional_test::CopyCounting counted(5);
  cxx14::function<int()> by_value =
      cxx14::bind(&functional_test::free_copy_value, counted);
  counted.value = 9;
  EXPECT_EQ(5, by_value());

  int referenced = 7;
  cxx14::function<int()> by_reference =
      cxx14::bind(&functional_test::free_sum1,
                  cxx14::ref(referenced));
  EXPECT_EQ(7, by_reference());
  referenced = 8;
  EXPECT_EQ(8, by_reference());

  EXPECT_EQ(4, cxx14::bind(&functional_test::free_string_length, "abcd")());
  const std::string wxyz("wxyz");
  EXPECT_EQ(4, cxx14::bind(&functional_test::free_string_length, wxyz)());
}

TEST(FunctionalBind, TagMoveFamily)
{
  functional_test::MoveOnlyFunctor zero_functor(6);
  cxx14::_Bind<functional_test::MoveOnlyFunctor()> zero_binder(
      cxx14::bind(cxx14::move(zero_functor)));
  EXPECT_EQ(6, zero_binder());
  EXPECT_EQ(-1, zero_functor.weight);

  functional_test::MoveOnlyFunctor unary_functor(10);
  cxx14::_Bind<functional_test::MoveOnlyFunctor(cxx14::_Placeholder<1>)> unary_binder(
      cxx14::bind(cxx14::move(unary_functor), cxx14::placeholders::_1));
  int a1 = 5;
  EXPECT_EQ(15, unary_binder(a1));
  EXPECT_EQ(-1, unary_functor.weight);

  functional_test::CopyCounting copyable(7);
  cxx14::_Bind<functional_test::CopyCounting(cxx14::_Placeholder<1>)>
      copyable_binder(cxx14::bind(cxx14::move(copyable),
                                  cxx14::placeholders::_1));
  EXPECT_EQ(7, copyable.value);
  EXPECT_EQ(12, copyable_binder(a1));
}

TEST(FunctionalBind, ExplicitResultType)
{
  EXPECT_EQ(3, cxx14::bind<int>(&functional_test::free_sum2, 1, 2)());
  EXPECT_EQ(6, cxx14::bind<long>(&functional_test::free_sum3, 1, 2, 3)());
  EXPECT_EQ(36, cxx14::bind<int>(&functional_test::free_sum8,
                                 1, 2, 3, 4, 5, 6, 7, 8)());

  int a1 = 40;
  int a2 = 2;
  long widened = cxx14::bind<long>(&functional_test::free_sum2,
                                   cxx14::placeholders::_1,
                                   cxx14::placeholders::_2)(a1, a2);
  EXPECT_EQ(42, widened);

  EXPECT_EQ(10, cxx14::bind<int>(&functional_test::free_sum4, 1, 2, 3, 4)());
  EXPECT_EQ(15, cxx14::bind<long>(&functional_test::free_sum5,
                                  1, 2, 3, 4, 5)());
  EXPECT_EQ(21, cxx14::bind<int>(&functional_test::free_sum6,
                                 1, 2, 3, 4, 5, 6)());
  EXPECT_EQ(28, cxx14::bind<int>(&functional_test::free_sum7,
                                 1, 2, 3, 4, 5, 6, 7)());

  cxx14::bind<void>(&functional_test::free_sum2, 1, 2)();
  cxx14::bind<void>(&functional_test::free_sum1, 3)();
  cxx14::bind<void>(&functional_test::free_sum8, 1, 2, 3, 4, 5, 6, 7, 8)();

}

TEST(FunctionalBind, ConstCallOperator)
{
  int a1 = 1;
  int a2 = 2;
  int a3 = 3;
  int a4 = 4;
  int a5 = 5;
  int a6 = 6;
  int a7 = 7;
  int a8 = 8;

  EXPECT_EQ(11, functional_test::call_const0(
                    cxx14::bind(&functional_test::free_nullary)));
  EXPECT_EQ(1, functional_test::call_const1(
                   cxx14::bind(&functional_test::free_sum1,
                               cxx14::placeholders::_1), a1));
  EXPECT_EQ(3, functional_test::call_const2(
                   cxx14::bind(&functional_test::free_sum2,
                               cxx14::placeholders::_1,
                               cxx14::placeholders::_2), a1, a2));
  EXPECT_EQ(6, functional_test::call_const3(
                   cxx14::bind(&functional_test::free_sum3,
                               cxx14::placeholders::_1,
                               cxx14::placeholders::_2,
                               cxx14::placeholders::_3), a1, a2, a3));
  EXPECT_EQ(10, functional_test::call_const4(
                    cxx14::bind(&functional_test::free_sum4,
                                cxx14::placeholders::_1,
                                cxx14::placeholders::_2,
                                cxx14::placeholders::_3,
                                cxx14::placeholders::_4), a1, a2, a3, a4));
  EXPECT_EQ(15, functional_test::call_const5(
                    cxx14::bind(&functional_test::free_sum5,
                                cxx14::placeholders::_1,
                                cxx14::placeholders::_2,
                                cxx14::placeholders::_3,
                                cxx14::placeholders::_4,
                                cxx14::placeholders::_5),
                    a1, a2, a3, a4, a5));
  EXPECT_EQ(21, functional_test::call_const6(
                    cxx14::bind(&functional_test::free_sum6,
                                cxx14::placeholders::_1,
                                cxx14::placeholders::_2,
                                cxx14::placeholders::_3,
                                cxx14::placeholders::_4,
                                cxx14::placeholders::_5,
                                cxx14::placeholders::_6),
                    a1, a2, a3, a4, a5, a6));
  EXPECT_EQ(28, functional_test::call_const7(
                    cxx14::bind(&functional_test::free_sum7,
                                cxx14::placeholders::_1,
                                cxx14::placeholders::_2,
                                cxx14::placeholders::_3,
                                cxx14::placeholders::_4,
                                cxx14::placeholders::_5,
                                cxx14::placeholders::_6,
                                cxx14::placeholders::_7),
                    a1, a2, a3, a4, a5, a6, a7));
  EXPECT_EQ(36, functional_test::call_const8(
                    cxx14::bind(&functional_test::free_sum8,
                                cxx14::placeholders::_1,
                                cxx14::placeholders::_2,
                                cxx14::placeholders::_3,
                                cxx14::placeholders::_4,
                                cxx14::placeholders::_5,
                                cxx14::placeholders::_6,
                                cxx14::placeholders::_7,
                                cxx14::placeholders::_8),
                    a1, a2, a3, a4, a5, a6, a7, a8));

  EXPECT_EQ(36, functional_test::call_const0(
                    cxx14::bind(&functional_test::free_sum8,
                                1, 2, 3, 4, 5, 6, 7, 8)));
}

TEST(FunctionalBind, MemberPointerAutoWrapping)
{
  functional_test::Widget widget(3);
  int a1 = 4;

  EXPECT_EQ(7, cxx14::bind(&functional_test::Widget::add,
                           &widget, cxx14::placeholders::_1)(a1));
  EXPECT_EQ(7, widget.value);
  EXPECT_EQ(11, cxx14::bind(&functional_test::Widget::add_const,
                            cxx14::cref(widget),
                            cxx14::placeholders::_1)(a1));

  int& data = cxx14::bind(&functional_test::Widget::value,
                          cxx14::placeholders::_1)(widget);
  data = 21;
  EXPECT_EQ(21, widget.value);

  cxx14::reference_wrapper<functional_test::Widget> reference =
      cxx14::ref(widget);
  int& through_reference = cxx14::bind(&functional_test::Widget::value,
                                       reference)();
  through_reference = 22;
  EXPECT_EQ(22, widget.value);
}
