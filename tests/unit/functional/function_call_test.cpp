// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/functional/functional.hpp>

#include <typeinfo>

#include "unit/functional/support_functional_fixtures.hpp"

TEST(FunctionalFunctionCall, ArgumentsByValueAndArities)
{
  cxx14::function<int(int)> unary = functional_test::Unary();
  EXPECT_EQ(2, unary(1));
  EXPECT_EQ(11, unary(10));

  cxx14::function<int(int, int)> binary = functional_test::Binary();
  EXPECT_EQ(12, binary(1, 2));
  EXPECT_EQ(12, binary(1, 2));

  cxx14::function<int()> arity0 = functional_test::Nullary();
  cxx14::function<int(int, int, int)> arity3 = functional_test::Ternary();
  cxx14::function<int(int, int, int, int)> arity4 =
      functional_test::Quaternary();
  cxx14::function<int(int, int, int, int, int)> arity5 =
      functional_test::Quinary();
  cxx14::function<int(int, int, int, int, int, int)> arity6 =
      functional_test::Senary();
  cxx14::function<int(int, int, int, int, int, int, int)> arity7 =
      functional_test::Septenary();
  cxx14::function<int(int, int, int, int, int, int, int, int)> arity8 =
      functional_test::Octonary();

  EXPECT_EQ(7, arity0());
  EXPECT_EQ(3, arity3(1, 1, 1));
  EXPECT_EQ(4, arity4(1, 1, 1, 1));
  EXPECT_EQ(5, arity5(1, 1, 1, 1, 1));
  EXPECT_EQ(6, arity6(1, 1, 1, 1, 1, 1));
  EXPECT_EQ(7, arity7(1, 1, 1, 1, 1, 1, 1));
  EXPECT_EQ(8, arity8(1, 1, 1, 1, 1, 1, 1, 1));

  cxx14::function<int(int&)> reference_parameter =
      functional_test::ReferenceUnary();
  int value = 5;
  EXPECT_EQ(6, reference_parameter(value));
  EXPECT_EQ(6, value);
}

TEST(FunctionalFunctionCall, VoidResultDiscardsReturnValue)
{
  functional_test::bump_count() = 0;
  cxx14::function<void()> void_nullary = &functional_test::free_bump;
  void_nullary();
  EXPECT_EQ(1, functional_test::bump_count());

  cxx14::function<void()> discarded = functional_test::CopyCounting(5);
  discarded();
  cxx14::function<void(int)> discarded_unary = functional_test::Unary();
  discarded_unary(9);

  functional_test::bump_last_argument() = -1;
  cxx14::function<void(int)> void_unary = &functional_test::free_bump_int;
  void_unary(42);
  EXPECT_EQ(42, functional_test::bump_last_argument());

  functional_test::Octonary octonary;
  cxx14::function<void(int, int, int, int, int, int, int, int)>
      void_arity8 = octonary;
  void_arity8(1, 2, 3, 4, 5, 6, 7, 8);
}

TEST(FunctionalFunctionCall, TargetType)
{
  cxx14::function<int(int)> empty;
  EXPECT_TRUE(empty.target_type() == typeid(void));

  cxx14::function<int(int)> functor_target = functional_test::Unary();
  EXPECT_TRUE(functor_target.target_type() == typeid(functional_test::Unary));

  cxx14::function<int(int)> pointer_target = &functional_test::free_unary;
  EXPECT_TRUE(pointer_target.target_type() == typeid(int (*)(int)));

  functional_test::Widget widget(1);
  cxx14::function<int(functional_test::Widget&, int)> member_function_target(
      &functional_test::Widget::add);
  EXPECT_TRUE(member_function_target.target_type() ==
              typeid(int (functional_test::Widget::*)(int)));
  cxx14::function<int&(functional_test::Widget&)> member_data_target(
      &functional_test::Widget::value);
  EXPECT_TRUE(member_data_target.target_type() ==
              typeid(int functional_test::Widget::*));

  functional_test::CopyCounting counted(3);
  cxx14::function<int()> wrapper_target = cxx14::ref(counted);
  EXPECT_TRUE(wrapper_target.target_type() ==
              typeid(cxx14::reference_wrapper<functional_test::CopyCounting>));

  const cxx14::function<int(int)>& const_target = functor_target;
  EXPECT_TRUE(const_target.target_type() ==
              typeid(functional_test::Unary));
  EXPECT_TRUE(functor_target.target_type() != typeid(void));
  (void)widget;
}

TEST(FunctionalFunctionCall, Target)
{
  cxx14::function<int(int)> callable = functional_test::Unary();
  const cxx14::function<int(int)>& const_callable = callable;

  functional_test::Unary* target =
      callable.target<functional_test::Unary>();
  EXPECT_TRUE(target != 0);
  const functional_test::Unary* const_target =
      const_callable.target<functional_test::Unary>();
  EXPECT_TRUE(const_target != 0);
  EXPECT_TRUE(target == const_target);

  EXPECT_TRUE(callable.target<functional_test::Binary>() == 0);
  EXPECT_TRUE(callable.target<int (*)(int)>() == 0);
  cxx14::function<int()> empty;
  EXPECT_TRUE(empty.target<functional_test::Nullary>() == 0);
  EXPECT_TRUE(const_callable.target<functional_test::Binary>() == 0);

  cxx14::function<int(int, int, int, int, int, int, int, int)> arity8 =
      functional_test::Octonary();
  EXPECT_TRUE(arity8.target<functional_test::Octonary>() != 0);
  EXPECT_TRUE(arity8.target<functional_test::Nullary>() == 0);
}
