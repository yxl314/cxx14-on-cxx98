// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/functional/functional.hpp>
#include <cxx14/smart_ptr/smart_ptr.hpp>

#include "unit/functional/support_functional_fixtures.hpp"

TEST(FunctionalInvoke, CallableObjectsAndFunctionPointers)
{
  functional_test::Nullary nullary;
  functional_test::Unary unary;
  functional_test::Binary binary;
  functional_test::Ternary ternary;
  functional_test::Quaternary quaternary;
  functional_test::Quinary quinary;
  functional_test::Senary senary;
  functional_test::Septenary septenary;
  functional_test::Octonary octonary;

  int a1 = 1;
  int a2 = 2;
  int a3 = 3;
  int a4 = 4;
  int a5 = 5;
  int a6 = 6;
  int a7 = 7;
  int a8 = 8;

  EXPECT_EQ(7, cxx14::invoke(nullary));
  EXPECT_EQ(2, cxx14::invoke(unary, a1));
  EXPECT_EQ(12, cxx14::invoke(binary, a1, a2));
  EXPECT_EQ(3, cxx14::invoke(ternary, a1, a2, a3));
  EXPECT_EQ(4, cxx14::invoke(quaternary, a1, a2, a3, a4));
  EXPECT_EQ(5, cxx14::invoke(quinary, a1, a2, a3, a4, a5));
  EXPECT_EQ(6, cxx14::invoke(senary, a1, a2, a3, a4, a5, a6));
  EXPECT_EQ(7, cxx14::invoke(septenary, a1, a2, a3, a4, a5, a6, a7));
  EXPECT_EQ(8, cxx14::invoke(octonary, a1, a2, a3, a4, a5, a6, a7, a8));

  EXPECT_EQ(11, cxx14::invoke(&functional_test::free_nullary));
  EXPECT_EQ(14, cxx14::invoke(&functional_test::free_unary, a3));
  EXPECT_EQ(34, cxx14::invoke(&functional_test::free_binary, a3, a4));
  EXPECT_EQ(88, cxx14::invoke(&functional_test::free_octonary,
                              a1, a2, a3, a4, a5, a6, a7, a8));

  functional_test::InOutUnary in_out;
  int mutable_arg = 10;
  EXPECT_EQ(15, cxx14::invoke(in_out, mutable_arg));
  EXPECT_EQ(15, mutable_arg);
}

TEST(FunctionalInvoke, MemberFunctionObjectForms)
{
  functional_test::Widget widget(5);
  const functional_test::Widget const_widget(6);
  int a1 = 1;
  int a2 = 2;
  int a3 = 3;
  int a4 = 4;
  int a5 = 5;
  int a6 = 6;
  int a7 = 7;
  int a8 = 8;

  int (functional_test::Widget::*read_const)() const =
      &functional_test::Widget::read_const;
  EXPECT_EQ(5, cxx14::invoke(read_const, widget));
  EXPECT_EQ(6, cxx14::invoke(read_const, const_widget));
  EXPECT_EQ(5, cxx14::invoke(read_const, &widget));

  int (functional_test::Widget::*sum2)(int, int) const =
      &functional_test::Widget::sum2;
  EXPECT_EQ(3, cxx14::invoke(sum2, widget, a1, a2));
  EXPECT_EQ(3, cxx14::invoke(sum2, &widget, a1, a2));

  int (functional_test::Widget::*sum7)(int, int, int, int, int, int, int) const =
      &functional_test::Widget::sum7;
  EXPECT_EQ(28, cxx14::invoke(sum7, widget,
                              a1, a2, a3, a4, a5, a6, a7));
  EXPECT_EQ(28, cxx14::invoke(sum7, &widget,
                              a1, a2, a3, a4, a5, a6, a7));

  int (functional_test::Widget::*sum8)(
      int, int, int, int, int, int, int, int) const =
      &functional_test::Widget::sum8;
  EXPECT_EQ(36, cxx14::invoke(sum8, widget,
                              a1, a2, a3, a4, a5, a6, a7, a8));
  EXPECT_EQ(36, cxx14::invoke(sum8, &widget,
                              a1, a2, a3, a4, a5, a6, a7, a8));

  int (functional_test::Widget::*add)(int) = &functional_test::Widget::add;
  EXPECT_EQ(7, cxx14::invoke(add, widget, a2));
  EXPECT_EQ(7, widget.value);

  functional_test::DerivedWidget derived;
  derived.base_value = 21;
  int (functional_test::BaseWidget::*base_read)() const =
      &functional_test::BaseWidget::base_read;
  EXPECT_EQ(21, cxx14::invoke(base_read, derived));
  EXPECT_EQ(21, cxx14::invoke(base_read, &derived));

  functional_test::Widget wrapper_target(9);
  EXPECT_EQ(9, cxx14::invoke(read_const,
                             cxx14::ref(wrapper_target)));
  EXPECT_EQ(9, cxx14::invoke(read_const,
                             cxx14::cref(wrapper_target)));
}

TEST(FunctionalInvoke, CvMemberFunctions)
{
  functional_test::Widget widget(10);
  functional_test::Widget pointer_widget(10);
  const functional_test::Widget const_widget(20);
  volatile functional_test::Widget volatile_widget;
  volatile_widget.value = 30;
  functional_test::Widget storage(40);
  const volatile functional_test::Widget& cv_widget = storage;

  int a1 = 3;

  int (functional_test::Widget::*add)(int) = &functional_test::Widget::add;
  int (functional_test::Widget::*add_const)(int) const =
      &functional_test::Widget::add_const;
  int (functional_test::Widget::*add_volatile)(int) volatile =
      &functional_test::Widget::add_volatile;
  int (functional_test::Widget::*add_cv)(int) const volatile =
      &functional_test::Widget::add_cv;

  EXPECT_EQ(13, cxx14::invoke(add, widget, a1));
  EXPECT_EQ(23, cxx14::invoke(add_const, const_widget, a1));
  EXPECT_EQ(33, cxx14::invoke(add_volatile, volatile_widget, a1));
  EXPECT_EQ(43, cxx14::invoke(add_cv, cv_widget, a1));

  EXPECT_EQ(13, cxx14::invoke(add, &pointer_widget, a1));
  EXPECT_EQ(23, cxx14::invoke(add_const, &const_widget, a1));
  EXPECT_EQ(33, cxx14::invoke(add_volatile, &volatile_widget, a1));
  EXPECT_EQ(43, cxx14::invoke(add_cv, &cv_widget, a1));

  int (functional_test::Widget::*read)() = &functional_test::Widget::read;
  int (functional_test::Widget::*read_const)() const =
      &functional_test::Widget::read_const;
  int (functional_test::Widget::*read_volatile)() volatile =
      &functional_test::Widget::read_volatile;
  int (functional_test::Widget::*read_cv)() const volatile =
      &functional_test::Widget::read_cv;
  EXPECT_EQ(13, cxx14::invoke(read, widget));
  EXPECT_EQ(20, cxx14::invoke(read_const, const_widget));
  EXPECT_EQ(30, cxx14::invoke(read_volatile, volatile_widget));
  EXPECT_EQ(40, cxx14::invoke(read_cv, cv_widget));
}

TEST(FunctionalInvoke, MemberDataPointer)
{
  functional_test::Widget widget(5);
  const functional_test::Widget const_widget(6);
  volatile functional_test::Widget volatile_storage;
  volatile_storage.value = 7;
  functional_test::Widget cv_storage;
  cv_storage.value = 8;
  const volatile functional_test::Widget& cv_widget = cv_storage;

  int functional_test::Widget::*member = &functional_test::Widget::value;

  int& plain = cxx14::invoke(member, widget);
  plain = 50;
  EXPECT_EQ(50, widget.value);
  EXPECT_TRUE(&plain == &widget.value);

  const int& read_only = cxx14::invoke(member, const_widget);
  EXPECT_EQ(6, read_only);
  EXPECT_TRUE(&read_only == &const_widget.value);

  volatile int& volatile_reference = cxx14::invoke(member, volatile_storage);
  EXPECT_EQ(7, volatile_reference);

  const volatile int& cv_reference = cxx14::invoke(member, cv_widget);
  EXPECT_EQ(8, cv_reference);

  int& through_pointer = cxx14::invoke(member, &widget);
  through_pointer = 51;
  EXPECT_EQ(51, widget.value);
  const int& through_const_pointer = cxx14::invoke(member, &const_widget);
  EXPECT_EQ(6, through_const_pointer);

  functional_test::ArrayHolder holder;
  int (&slots)[3] = cxx14::invoke(&functional_test::ArrayHolder::slots, holder);
  EXPECT_EQ(2, slots[1]);
  slots[1] = 20;
  EXPECT_EQ(20, holder.slots[1]);

  int& through_reference_wrapper = cxx14::invoke(member, cxx14::ref(widget));
  through_reference_wrapper = 52;
  EXPECT_EQ(52, widget.value);
}

TEST(FunctionalInvoke, MemberPointerWithReferenceWrapperObject)
{
  functional_test::Widget widget(9);
  int (functional_test::Widget::*read_const)() const =
      &functional_test::Widget::read_const;

  cxx14::reference_wrapper<functional_test::Widget> named = cxx14::ref(widget);
  EXPECT_EQ(9, cxx14::invoke(read_const, named));
  EXPECT_EQ(9, cxx14::invoke(read_const, cxx14::ref(widget)));

  const functional_test::Widget const_widget(15);
  EXPECT_EQ(15, cxx14::invoke(read_const, cxx14::cref(const_widget)));
}

TEST(FunctionalInvoke, SmartPointerObjects)
{
  cxx14::shared_ptr<functional_test::Widget> shared(
      new functional_test::Widget(31));
  cxx14::unique_ptr<functional_test::Widget> unique(
      new functional_test::Widget(32));

  int (functional_test::Widget::*read_const)() const =
      &functional_test::Widget::read_const;
  int functional_test::Widget::*member = &functional_test::Widget::value;

  EXPECT_EQ(31, cxx14::invoke(read_const, shared));
  EXPECT_EQ(32, cxx14::invoke(read_const, unique));

  int& shared_value = cxx14::invoke(member, shared);
  shared_value = 41;
  EXPECT_EQ(41, shared->value);

  int& unique_value = cxx14::invoke(member, unique);
  unique_value = 42;
  EXPECT_EQ(42, unique->value);

  int (functional_test::Widget::*sum3)(int, int, int) const =
      &functional_test::Widget::sum3;
  int a1 = 1;
  int a2 = 2;
  int a3 = 3;
  EXPECT_EQ(6, cxx14::invoke(sum3, shared, a1, a2, a3));
}

TEST(FunctionalInvoke, VarargAndArity8MemberFunctions)
{
  functional_test::Widget widget(5);
  int a1 = 4;

  int (functional_test::Widget::*vararg_add)(int, ...) const =
      &functional_test::Widget::vararg_add;
  EXPECT_EQ(9, cxx14::invoke(vararg_add, widget, a1));

  int (functional_test::Widget::*sum8)(
      int, int, int, int, int, int, int, int) const =
      &functional_test::Widget::sum8;
  int v1 = 1;
  int v2 = 2;
  int v3 = 3;
  int v4 = 4;
  int v5 = 5;
  int v6 = 6;
  int v7 = 7;
  int v8 = 8;
  EXPECT_EQ(36, cxx14::invoke(sum8, widget,
                              v1, v2, v3, v4, v5, v6, v7, v8));
  EXPECT_EQ(36, cxx14::invoke(sum8, &widget,
                              v1, v2, v3, v4, v5, v6, v7, v8));
}

TEST(FunctionalInvoke, TemporaryAndConstCallables)
{
  int temp_arg = 1;
  EXPECT_EQ(2, cxx14::invoke(functional_test::Unary(), temp_arg));

  int a1 = 5;
  const functional_test::Unary const_unary = functional_test::Unary();
  EXPECT_EQ(6, cxx14::invoke(const_unary, a1));

}

TEST(FunctionalInvoke, PlainMemberFunctionArities)
{
  functional_test::Widget widget(5);
  functional_test::Widget pointer_widget(5);
  int a1 = 1;
  int a2 = 2;
  int a3 = 3;
  int a4 = 4;
  int a5 = 5;
  int a6 = 6;
  int a7 = 7;

  int (functional_test::Widget::*acc2)(int, int) =
      &functional_test::Widget::acc2;
  int (functional_test::Widget::*acc3)(int, int, int) =
      &functional_test::Widget::acc3;
  int (functional_test::Widget::*acc4)(int, int, int, int) =
      &functional_test::Widget::acc4;
  int (functional_test::Widget::*acc5)(int, int, int, int, int) =
      &functional_test::Widget::acc5;
  int (functional_test::Widget::*acc6)(int, int, int, int, int, int) =
      &functional_test::Widget::acc6;
  int (functional_test::Widget::*acc7)(
      int, int, int, int, int, int, int) =
      &functional_test::Widget::acc7;

  EXPECT_EQ(8, cxx14::invoke(acc2, widget, a1, a2));
  EXPECT_EQ(14, cxx14::invoke(acc3, widget, a1, a2, a3));
  EXPECT_EQ(24, cxx14::invoke(acc4, widget, a1, a2, a3, a4));
  EXPECT_EQ(39, cxx14::invoke(acc5, widget, a1, a2, a3, a4, a5));
  EXPECT_EQ(60, cxx14::invoke(acc6, widget, a1, a2, a3, a4, a5, a6));
  EXPECT_EQ(88, cxx14::invoke(acc7, widget, a1, a2, a3, a4, a5, a6, a7));

  EXPECT_EQ(8, cxx14::invoke(acc2, &pointer_widget, a1, a2));
  EXPECT_EQ(14, cxx14::invoke(acc3, &pointer_widget, a1, a2, a3));
  EXPECT_EQ(24, cxx14::invoke(acc4, &pointer_widget, a1, a2, a3, a4));
  EXPECT_EQ(39, cxx14::invoke(acc5, &pointer_widget, a1, a2, a3, a4, a5));
  EXPECT_EQ(60, cxx14::invoke(acc6, &pointer_widget,
                              a1, a2, a3, a4, a5, a6));
  EXPECT_EQ(88, cxx14::invoke(acc7, &pointer_widget,
                              a1, a2, a3, a4, a5, a6, a7));
}

TEST(FunctionalInvoke, MemberFunctionPointerObjectZeroAndConstThree)
{
  functional_test::Widget widget(5);
  functional_test::Widget *pointer = &widget;
  int a1 = 1;
  int a2 = 2;
  int a3 = 3;

  EXPECT_EQ(5, cxx14::invoke(&functional_test::Widget::read, pointer));
  EXPECT_EQ(5, cxx14::invoke(&functional_test::Widget::read_const, pointer));
  EXPECT_EQ(6, cxx14::invoke(&functional_test::Widget::sum3, pointer,
                             a1, a2, a3));
}

TEST(FunctionalInvoke, WeakResultVoidTargetInvokesAndDiscards)
{
  int calls = 0;
  int a1 = 1;
  int a2 = 2;
  int a3 = 3;
  int a4 = 4;
  int a5 = 5;
  int a6 = 6;
  int a7 = 7;
  int a8 = 8;

  functional_test::NoResultCounter0 n0(&calls);
  functional_test::NoResultCounter1 n1(&calls);
  functional_test::NoResultCounter2 n2(&calls);
  functional_test::NoResultCounter3 n3(&calls);
  functional_test::NoResultCounter4 n4(&calls);
  functional_test::NoResultCounter5 n5(&calls);
  functional_test::NoResultCounter6 n6(&calls);
  functional_test::NoResultCounter7 n7(&calls);
  functional_test::NoResultCounter8 n8(&calls);

  cxx14::invoke(n0);
  cxx14::invoke(n1, a1);
  cxx14::invoke(n2, a1, a2);
  cxx14::invoke(n3, a1, a2, a3);
  cxx14::invoke(n4, a1, a2, a3, a4);
  cxx14::invoke(n5, a1, a2, a3, a4, a5);
  cxx14::invoke(n6, a1, a2, a3, a4, a5, a6);
  cxx14::invoke(n7, a1, a2, a3, a4, a5, a6, a7);
  cxx14::invoke(n8, a1, a2, a3, a4, a5, a6, a7, a8);
  EXPECT_EQ(9, calls);

  const functional_test::NoResultCounter1 const_unary(&calls);
  cxx14::invoke(const_unary, a1);
  cxx14::invoke(functional_test::NoResultCounter0(&calls));
  EXPECT_EQ(11, calls);
}
