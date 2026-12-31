// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/functional/functional.hpp>

#include <exception>
#include <string>
#include <typeinfo>

#include "unit/functional/support_functional_fixtures.hpp"

TEST(FunctionalFunction, EmptyCallThrowsBadFunctionCall)
{
  cxx14::function<int()> empty;
  EXPECT_THROW(empty(), cxx14::bad_function_call);

  bool caught_as_derived = false;
  try
    {
      empty();
    }
  catch (const cxx14::bad_function_call& __error)
    {
      caught_as_derived = true;
      const char* what = __error.what();
      EXPECT_TRUE(what != 0);
      EXPECT_TRUE(what[0] != '\0');
    }
  EXPECT_TRUE(caught_as_derived);

  bool caught_as_exception = false;
  try
    {
      empty();
    }
  catch (const std::exception& __error)
    {
      caught_as_exception = true;
      EXPECT_TRUE(__error.what() != 0);
    }
  EXPECT_TRUE(caught_as_exception);

  cxx14::function<int()> callable = functional_test::Nullary();
  EXPECT_EQ(7, callable());
}

TEST(FunctionalFunction, AritiesAndResultTypeAlias)
{
  cxx14::function<int()> arity0;
  cxx14::function<int(int)> arity1;
  cxx14::function<int(int, int)> arity2;
  cxx14::function<int(int, int, int)> arity3;
  cxx14::function<int(int, int, int, int)> arity4;
  cxx14::function<int(int, int, int, int, int)> arity5;
  cxx14::function<int(int, int, int, int, int, int)> arity6;
  cxx14::function<int(int, int, int, int, int, int, int)> arity7;
  cxx14::function<int(int, int, int, int, int, int, int, int)> arity8;

  EXPECT_TRUE((functional_test::same_type<
               int, cxx14::function<int()>::result_type>::value));
  EXPECT_TRUE((functional_test::same_type<
               int, cxx14::function<int(int, int)>::result_type>::value));
  EXPECT_TRUE((functional_test::same_type<
               void, cxx14::function<void()>::result_type>::value));
  EXPECT_TRUE((functional_test::same_type<
               void, cxx14::function<void(int, int, int)>::result_type>::value));

  EXPECT_FALSE(arity0);
  EXPECT_FALSE(arity8);

  functional_test::Octonary octonary;
  cxx14::function<int(int, int, int, int, int, int, int, int)> callable(
      octonary);
  int a1 = 1;
  int a2 = 2;
  int a3 = 3;
  int a4 = 4;
  int a5 = 5;
  int a6 = 6;
  int a7 = 7;
  int a8 = 8;
  EXPECT_EQ(8, callable(a1, a2, a3, a4, a5, a6, a7, a8));
}

TEST(FunctionalFunction, DefaultConstructionIsEmpty)
{
  cxx14::function<int(int)> empty;

  EXPECT_FALSE(empty);
  EXPECT_TRUE(empty.target_type() == typeid(void));
  EXPECT_TRUE(empty.target<functional_test::Unary>() == 0);
  EXPECT_THROW(empty(1), cxx14::bad_function_call);

  cxx14::function<int(int)> copy(empty);
  EXPECT_FALSE(copy);
  cxx14::function<int(int)> assigned;
  assigned = empty;
  EXPECT_FALSE(assigned);
}

TEST(FunctionalFunction, CopyConstructionAndAssignmentAreDeep)
{
  cxx14::function<int()> original = functional_test::CopyCounting(5);
  cxx14::function<int()> copy(original);

  EXPECT_TRUE(original);
  EXPECT_TRUE(copy);
  EXPECT_EQ(5, original());
  EXPECT_EQ(5, copy());
  EXPECT_TRUE(original.target<functional_test::CopyCounting>() != 0);
  EXPECT_TRUE(copy.target<functional_test::CopyCounting>() != 0);
  EXPECT_TRUE(original.target<functional_test::CopyCounting>() !=
              copy.target<functional_test::CopyCounting>());

  cxx14::function<int()> assigned = functional_test::CopyCounting(9);
  assigned = original;
  EXPECT_EQ(5, assigned());
  EXPECT_TRUE(assigned.target<functional_test::CopyCounting>() !=
              original.target<functional_test::CopyCounting>());

  cxx14::function<int()> &self = copy;
  copy = self;
  EXPECT_EQ(5, copy());

  cxx14::function<int()> empty;
  cxx14::function<int()> empty_copy(empty);
  EXPECT_FALSE(empty_copy);
}

TEST(FunctionalFunction, CopyThrowingTargetPropagates)
{
  functional_test::ThrowingCopy::armed() = false;
  cxx14::function<int()> source = functional_test::ThrowingCopy(5);
  functional_test::ThrowingCopy::armed() = true;

  EXPECT_THROW(cxx14::function<int()> throwing_copy(source),
               functional_test::test_exception);

  cxx14::function<int()> target = functional_test::CopyCounting(11);
  EXPECT_THROW(target = source, functional_test::test_exception);
  EXPECT_EQ(11, target());
  EXPECT_TRUE(target.target<functional_test::CopyCounting>() != 0);

  functional_test::ThrowingCopy::armed() = false;
  EXPECT_EQ(5, source());
}

TEST(FunctionalFunction, TagMoveConstruction)
{
  cxx14::function<int()> source = functional_test::CopyCounting(7);
  EXPECT_TRUE(source);

  cxx14::function<int()> moved(cxx14::move(source));
  EXPECT_TRUE(moved);
  EXPECT_FALSE(source);
  EXPECT_EQ(7, moved());
  EXPECT_TRUE(source.target_type() == typeid(void));
  EXPECT_TRUE(moved.target<functional_test::CopyCounting>() != 0);
}

TEST(FunctionalFunction, ConstructFromFunctorAndCall)
{
  functional_test::CopyCounting functor(5);
  cxx14::function<int()> callable(functor);
  EXPECT_TRUE(callable);
  EXPECT_EQ(5, callable());
  functor.value = 9;
  EXPECT_EQ(5, callable());

  functional_test::Widget widget(3);
  cxx14::function<int(functional_test::Widget&, int)> member(
      &functional_test::Widget::add);
  int argument = 4;
  EXPECT_EQ(7, member(widget, argument));

  cxx14::function<int(int)> from_function_lvalue(functional_test::free_unary);
  int input = 1;
  EXPECT_EQ(12, from_function_lvalue(input));

  cxx14::function<long(int)> widened(functional_test::free_unary);
  EXPECT_EQ(12, widened(input));
  cxx14::function<void(int)> discarded(&functional_test::free_unary);
  discarded(input);

  cxx14::function<int&(functional_test::Widget&)> data(
      &functional_test::Widget::value);
  int& reference = data(widget);
  reference = 21;
  EXPECT_EQ(21, widget.value);
}

TEST(FunctionalFunction, ConstructFromFunctionAndMemberPointers)
{
  int (*nullary_pointer)() = &functional_test::free_nullary;
  cxx14::function<int()> nullary(nullary_pointer);
  EXPECT_TRUE(nullary);
  EXPECT_EQ(11, nullary());
  EXPECT_TRUE(nullary.target_type() ==
              typeid(int (*)()));

  int (*unary_pointer)(int) = &functional_test::free_unary;
  cxx14::function<int(int)> unary(unary_pointer);
  int argument = 2;
  EXPECT_EQ(13, unary(argument));
  EXPECT_TRUE(unary.target_type() == typeid(int (*)(int)));
  EXPECT_TRUE(unary.target<int (*)(int)>() != 0);
  EXPECT_TRUE(*unary.target<int (*)(int)>() == &functional_test::free_unary);

  functional_test::Widget widget(4);
  cxx14::function<int(functional_test::Widget&, int)> member_function(
      &functional_test::Widget::add);
  int increment = 6;
  EXPECT_EQ(10, member_function(widget, increment));
  EXPECT_TRUE(member_function.target_type() ==
              typeid(int (functional_test::Widget::*)(int)));
  EXPECT_TRUE(member_function.target<
              int (functional_test::Widget::*)(int)>() != 0);

  cxx14::function<int&(functional_test::Widget&)> member_data(
      &functional_test::Widget::value);
  int& data_reference = member_data(widget);
  data_reference = 31;
  EXPECT_EQ(31, widget.value);
  EXPECT_TRUE(member_data.target_type() ==
              typeid(int functional_test::Widget::*));
}

TEST(FunctionalFunction, ConstructFromReferenceWrapper)
{
  functional_test::CopyCounting functor(5);
  cxx14::reference_wrapper<functional_test::CopyCounting> reference =
      cxx14::ref(functor);
  cxx14::function<int()> callable(reference);

  EXPECT_TRUE(callable);
  EXPECT_EQ(5, callable());
  EXPECT_TRUE(callable.target_type() ==
              typeid(cxx14::reference_wrapper<functional_test::CopyCounting>));
  EXPECT_TRUE(callable.target<
              cxx14::reference_wrapper<
                  functional_test::CopyCounting> >() != 0);

  functor.value = 9;
  EXPECT_EQ(9, callable());
}

TEST(FunctionalFunction, TemplateAssignment)
{
  cxx14::function<int()> callable = functional_test::CopyCounting(5);
  EXPECT_EQ(5, callable());

  callable = functional_test::CopyCounting(9);
  EXPECT_EQ(9, callable());

  cxx14::function<int(int)> unary = functional_test::Unary();
  int argument = 1;
  EXPECT_EQ(2, unary(argument));
  unary = &functional_test::free_unary;
  EXPECT_EQ(12, unary(argument));
  EXPECT_TRUE(unary.target_type() == typeid(int (*)(int)));
}

TEST(FunctionalFunction, TagMoveAssignment)
{
  cxx14::function<int()> source = functional_test::CopyCounting(7);
  cxx14::function<int()> target = functional_test::CopyCounting(3);
  EXPECT_EQ(3, target());

  target = cxx14::move(source);
  EXPECT_EQ(7, target());
  EXPECT_FALSE(source);
  EXPECT_TRUE(source.target_type() == typeid(void));
}

TEST(FunctionalFunction, ArityOneTagMoveAndTarget)
{
  cxx14::function<int(int)> source = functional_test::Unary();
  cxx14::function<int(int)> moved(cxx14::move(source));
  EXPECT_TRUE(moved);
  EXPECT_FALSE(source);
  int argument = 1;
  EXPECT_EQ(2, moved(argument));

  cxx14::function<int(int)> target = functional_test::Unary();
  target = cxx14::move(moved);
  EXPECT_TRUE(target);
  EXPECT_FALSE(moved);
  EXPECT_EQ(2, target(argument));
  EXPECT_TRUE(target.target<int (*)(int)>() == 0);
  EXPECT_TRUE(target.target<functional_test::Unary>() != 0);

  cxx14::function<int(int)> empty;
  EXPECT_TRUE(empty.target<int (*)(int)>() == 0);
  EXPECT_TRUE(empty.target_type() == typeid(void));
}

TEST(FunctionalFunction, Swap)
{
  cxx14::function<int(int)> left = functional_test::Unary();
  cxx14::function<int(int)> right = &functional_test::free_unary;
  int argument = 1;

  EXPECT_EQ(2, left(argument));
  EXPECT_EQ(12, right(argument));

  left.swap(right);
  EXPECT_EQ(12, left(argument));
  EXPECT_EQ(2, right(argument));

  cxx14::swap(left, right);
  EXPECT_EQ(2, left(argument));
  EXPECT_EQ(12, right(argument));

  cxx14::function<int(int)> empty;
  cxx14::swap(left, empty);
  EXPECT_FALSE(left);
  EXPECT_TRUE(empty);
  EXPECT_EQ(2, empty(argument));
}

TEST(FunctionalFunction, BoolConversion)
{
  cxx14::function<int()> empty;
  cxx14::function<int()> callable = functional_test::Nullary();

  EXPECT_FALSE(static_cast<bool>(empty));
  EXPECT_TRUE(static_cast<bool>(callable));
  EXPECT_TRUE(!empty);
  EXPECT_FALSE(!callable);

  EXPECT_TRUE(empty == 0);
  EXPECT_FALSE(callable == 0);
}

TEST(FunctionalFunction, NullFunctionPointerGivesEmpty)
{
  cxx14::function<int()> arity0((int (*)())0);
  cxx14::function<int(int)> arity1((int (*)(int))0);
  cxx14::function<int(int, int)> arity2((int (*)(int, int))0);
  cxx14::function<int(int, int, int)> arity3((int (*)(int, int, int))0);
  cxx14::function<int(int, int, int, int)> arity4(
      (int (*)(int, int, int, int))0);
  cxx14::function<int(int, int, int, int, int)> arity5(
      (int (*)(int, int, int, int, int))0);
  cxx14::function<int(int, int, int, int, int, int)> arity6(
      (int (*)(int, int, int, int, int, int))0);
  cxx14::function<int(int, int, int, int, int, int, int)> arity7(
      (int (*)(int, int, int, int, int, int, int))0);
  cxx14::function<int(int, int, int, int, int, int, int, int)> arity8(
      (int (*)(int, int, int, int, int, int, int, int))0);

  EXPECT_FALSE(arity0);
  EXPECT_FALSE(arity1);
  EXPECT_FALSE(arity2);
  EXPECT_FALSE(arity3);
  EXPECT_FALSE(arity4);
  EXPECT_FALSE(arity5);
  EXPECT_FALSE(arity6);
  EXPECT_FALSE(arity7);
  EXPECT_FALSE(arity8);
  EXPECT_TRUE(arity0.target_type() == typeid(void));
  EXPECT_THROW(arity0(), cxx14::bad_function_call);

  int (functional_test::Widget::*null_member_function)() = 0;
  cxx14::function<int(functional_test::Widget&)> member(
      null_member_function);
  EXPECT_FALSE(member);
  EXPECT_TRUE(member.target_type() == typeid(void));

  int functional_test::Widget::*null_member_data = 0;
  cxx14::function<int&(functional_test::Widget&)> data(null_member_data);
  EXPECT_FALSE(data);
}

TEST(FunctionalFunction, ConstructorSfinaeConstraint)
{
  EXPECT_FALSE((cxx14::is_constructible<
                cxx14::function<int(int)>, int>::value));
  EXPECT_FALSE((cxx14::is_constructible<
                cxx14::function<int(int)>,
                functional_test::Binary>::value));

  EXPECT_TRUE((cxx14::is_constructible<
               cxx14::function<int(int)>,
               functional_test::Unary>::value));
  EXPECT_TRUE((cxx14::is_constructible<
               cxx14::function<int(int)>,
               int (*)(int)>::value));

  EXPECT_FALSE((cxx14::is_constructible<
                cxx14::function<int(int)>,
                void (*)(int)>::value));
  EXPECT_TRUE((cxx14::is_constructible<
               cxx14::function<void(int)>,
               int (*)(int)>::value));

  EXPECT_FALSE((cxx14::is_constructible<
                cxx14::function<int()>,
                int (functional_test::Widget::*)()>::value));
  EXPECT_FALSE((cxx14::is_constructible<
                cxx14::function<int(int)>,
                int (functional_test::Widget::*)(int)>::value));
  EXPECT_TRUE((cxx14::is_constructible<
               cxx14::function<int(functional_test::Widget&)>,
               int (functional_test::Widget::*)()>::value));
  EXPECT_TRUE((cxx14::is_constructible<
               cxx14::function<int(functional_test::Widget*)>,
               int (functional_test::Widget::*)()>::value));
}

TEST(FunctionalFunction, AllAritiesLifecycleMatrix)
{
  int a1 = 1;
  int a2 = 2;
  int a3 = 3;
  int a4 = 4;
  int a5 = 5;
  int a6 = 6;
  int a7 = 7;
  int a8 = 8;

  {
    cxx14::function<int()> function = &functional_test::free_nullary;
    cxx14::function<int()> copy(function);
    EXPECT_EQ(11, function());
    EXPECT_EQ(11, copy());
    EXPECT_TRUE(function.target<int (*)()>() != 0);
    EXPECT_TRUE(function.target<int (*)(int)>() == 0);
    EXPECT_TRUE(function.target_type() == typeid(int (*)()));
    cxx14::function<int()> empty;
    EXPECT_TRUE(empty.target_type() == typeid(void));
    EXPECT_TRUE(empty.target<int (*)()>() == 0);
    EXPECT_THROW(empty(), cxx14::bad_function_call);
    cxx14::function<int()> null_pointer((int (*)())0);
    EXPECT_FALSE(null_pointer);
    int (functional_test::Widget::*null_member)() = 0;
    cxx14::function<int(functional_test::Widget&)> from_null_member(
        null_member);
    EXPECT_FALSE(from_null_member);
  }

  {
    cxx14::function<int(int)> function = &functional_test::free_sum1;
    cxx14::function<int(int)> copy(function);
    EXPECT_EQ(a1, function(a1));
    EXPECT_EQ(a2, copy(a2));
    EXPECT_TRUE(function.target<int (*)(int)>() != 0);
    EXPECT_TRUE(function.target<int (*)()>() == 0);
    EXPECT_TRUE(function.target_type() == typeid(int (*)(int)));
    cxx14::function<int(int)> empty;
    EXPECT_TRUE(empty.target_type() == typeid(void));
    EXPECT_TRUE(empty.target<int (*)(int)>() == 0);
    EXPECT_THROW(empty(a1), cxx14::bad_function_call);
    cxx14::function<int(int)> null_pointer((int (*)(int))0);
    EXPECT_FALSE(null_pointer);
    int (functional_test::Widget::*null_member)(int) = 0;
    cxx14::function<int(functional_test::Widget&, int)> from_null_member(
        null_member);
    EXPECT_FALSE(from_null_member);
  }

  {
    cxx14::function<int(int, int)> function = &functional_test::free_sum2;
    cxx14::function<int(int, int)> copy(function);
    EXPECT_EQ(3, function(a1, a2));
    EXPECT_EQ(3, copy(a1, a2));
    EXPECT_TRUE(function.target<int (*)(int, int)>() != 0);
    EXPECT_TRUE(function.target<int (*)(int)>() == 0);
    EXPECT_TRUE(function.target_type() == typeid(int (*)(int, int)));
    cxx14::function<int(int, int)> empty;
    EXPECT_TRUE(empty.target_type() == typeid(void));
    EXPECT_TRUE(empty.target<int (*)(int, int)>() == 0);
    EXPECT_THROW(empty(a1, a2), cxx14::bad_function_call);
    cxx14::function<int(int, int)> null_pointer((int (*)(int, int))0);
    EXPECT_FALSE(null_pointer);
    int (functional_test::Widget::*null_member)(int) = 0;
    cxx14::function<int(functional_test::Widget&, int)> from_null_member(
        null_member);
    EXPECT_FALSE(from_null_member);
  }

  {
    cxx14::function<int(int, int, int)> function =
        &functional_test::free_sum3;
    cxx14::function<int(int, int, int)> copy(function);
    EXPECT_EQ(6, function(a1, a2, a3));
    EXPECT_EQ(6, copy(a1, a2, a3));
    EXPECT_TRUE(function.target<int (*)(int, int, int)>() != 0);
    EXPECT_TRUE(function.target<int (*)(int, int)>() == 0);
    EXPECT_TRUE(function.target_type() == typeid(int (*)(int, int, int)));
    cxx14::function<int(int, int, int)> empty;
    EXPECT_TRUE(empty.target_type() == typeid(void));
    EXPECT_THROW(empty(a1, a2, a3), cxx14::bad_function_call);
    cxx14::function<int(int, int, int)> null_pointer((int (*)(int, int, int))0);
    EXPECT_FALSE(null_pointer);
    int (functional_test::Widget::*null_member)(int, int) = 0;
    cxx14::function<int(functional_test::Widget&, int, int)>
        from_null_member(null_member);
    EXPECT_FALSE(from_null_member);
  }

  {
    cxx14::function<int(int, int, int, int)> function =
        &functional_test::free_sum4;
    cxx14::function<int(int, int, int, int)> copy(function);
    EXPECT_EQ(10, function(a1, a2, a3, a4));
    EXPECT_EQ(10, copy(a1, a2, a3, a4));
    EXPECT_TRUE(function.target<int (*)(int, int, int, int)>() != 0);
    EXPECT_TRUE(function.target<int (*)(int, int, int)>() == 0);
    EXPECT_TRUE(function.target_type() ==
                typeid(int (*)(int, int, int, int)));
    cxx14::function<int(int, int, int, int)> empty;
    EXPECT_TRUE(empty.target_type() == typeid(void));
    EXPECT_THROW(empty(a1, a2, a3, a4), cxx14::bad_function_call);
    cxx14::function<int(int, int, int, int)> null_pointer(
        (int (*)(int, int, int, int))0);
    EXPECT_FALSE(null_pointer);
    int (functional_test::Widget::*null_member)(int, int, int) = 0;
    cxx14::function<int(functional_test::Widget&, int, int, int)>
        from_null_member(null_member);
    EXPECT_FALSE(from_null_member);
  }

  {
    cxx14::function<int(int, int, int, int, int)> function =
        &functional_test::free_sum5;
    cxx14::function<int(int, int, int, int, int)> copy(function);
    EXPECT_EQ(15, function(a1, a2, a3, a4, a5));
    EXPECT_EQ(15, copy(a1, a2, a3, a4, a5));
    EXPECT_TRUE(function.target<int (*)(int, int, int, int, int)>() != 0);
    EXPECT_TRUE(function.target<int (*)(int, int, int, int)>() == 0);
    EXPECT_TRUE(function.target_type() ==
                typeid(int (*)(int, int, int, int, int)));
    cxx14::function<int(int, int, int, int, int)> empty;
    EXPECT_TRUE(empty.target_type() == typeid(void));
    EXPECT_THROW(empty(a1, a2, a3, a4, a5), cxx14::bad_function_call);
    cxx14::function<int(int, int, int, int, int)> null_pointer(
        (int (*)(int, int, int, int, int))0);
    EXPECT_FALSE(null_pointer);
    int (functional_test::Widget::*null_member)(int, int, int, int) = 0;
    cxx14::function<int(functional_test::Widget&, int, int, int, int)>
        from_null_member(null_member);
    EXPECT_FALSE(from_null_member);
  }

  {
    cxx14::function<int(int, int, int, int, int, int)> function =
        &functional_test::free_sum6;
    cxx14::function<int(int, int, int, int, int, int)> copy(function);
    EXPECT_EQ(21, function(a1, a2, a3, a4, a5, a6));
    EXPECT_EQ(21, copy(a1, a2, a3, a4, a5, a6));
    EXPECT_TRUE(function.target<int (*)(int, int, int, int, int, int)>() != 0);
    EXPECT_TRUE(function.target<int (*)(int, int, int, int, int)>() == 0);
    EXPECT_TRUE(function.target_type() ==
                typeid(int (*)(int, int, int, int, int, int)));
    cxx14::function<int(int, int, int, int, int, int)> empty;
    EXPECT_TRUE(empty.target_type() == typeid(void));
    EXPECT_THROW(empty(a1, a2, a3, a4, a5, a6), cxx14::bad_function_call);
    cxx14::function<int(int, int, int, int, int, int)> null_pointer(
        (int (*)(int, int, int, int, int, int))0);
    EXPECT_FALSE(null_pointer);
    int (functional_test::Widget::*null_member)(
        int, int, int, int, int) = 0;
    cxx14::function<int(functional_test::Widget&,
                        int, int, int, int, int)>
        from_null_member(null_member);
    EXPECT_FALSE(from_null_member);
  }

  {
    cxx14::function<int(int, int, int, int, int, int, int)> function =
        &functional_test::free_sum7;
    cxx14::function<int(int, int, int, int, int, int, int)> copy(function);
    EXPECT_EQ(28, function(a1, a2, a3, a4, a5, a6, a7));
    EXPECT_EQ(28, copy(a1, a2, a3, a4, a5, a6, a7));
    EXPECT_TRUE(function.target<
                int (*)(int, int, int, int, int, int, int)>() != 0);
    EXPECT_TRUE(function.target<
                int (*)(int, int, int, int, int, int)>() == 0);
    EXPECT_TRUE(function.target_type() ==
                typeid(int (*)(int, int, int, int, int, int, int)));
    cxx14::function<int(int, int, int, int, int, int, int)> empty;
    EXPECT_TRUE(empty.target_type() == typeid(void));
    EXPECT_THROW(empty(a1, a2, a3, a4, a5, a6, a7),
                 cxx14::bad_function_call);
    cxx14::function<int(int, int, int, int, int, int, int)> null_pointer(
        (int (*)(int, int, int, int, int, int, int))0);
    EXPECT_FALSE(null_pointer);
    int (functional_test::Widget::*null_member)(
        int, int, int, int, int, int) = 0;
    cxx14::function<int(functional_test::Widget&,
                        int, int, int, int, int, int)>
        from_null_member(null_member);
    EXPECT_FALSE(from_null_member);
  }

  {
    cxx14::function<int(int, int, int, int, int, int, int, int)> function =
        &functional_test::free_sum8;
    cxx14::function<int(int, int, int, int, int, int, int, int)> copy(function);
    EXPECT_EQ(36, function(a1, a2, a3, a4, a5, a6, a7, a8));
    EXPECT_EQ(36, copy(a1, a2, a3, a4, a5, a6, a7, a8));
    EXPECT_TRUE(function.target<
                int (*)(int, int, int, int, int, int, int, int)>() != 0);
    EXPECT_TRUE(function.target<
                int (*)(int, int, int, int, int, int, int)>() == 0);
    EXPECT_TRUE(function.target_type() ==
                typeid(int (*)(int, int, int, int, int, int, int, int)));
    cxx14::function<int(int, int, int, int, int, int, int, int)> empty;
    EXPECT_TRUE(empty.target_type() == typeid(void));
    EXPECT_THROW(empty(a1, a2, a3, a4, a5, a6, a7, a8),
                 cxx14::bad_function_call);
    cxx14::function<int(int, int, int, int, int, int, int, int)> null_pointer(
        (int (*)(int, int, int, int, int, int, int, int))0);
    EXPECT_FALSE(null_pointer);
    int (functional_test::Widget::*null_member)(
        int, int, int, int, int, int, int) = 0;
    cxx14::function<int(functional_test::Widget&,
                        int, int, int, int, int, int, int)>
        from_null_member(null_member);
    EXPECT_FALSE(from_null_member);
  }
}

TEST(FunctionalFunction, EmptyCopyAndConstTargetMatrix)
{
  {
    cxx14::function<int()> empty;
    cxx14::function<int()> copy(empty);
    EXPECT_FALSE(copy);
    cxx14::function<int()> full = &functional_test::free_nullary;
    const cxx14::function<int()>& const_full = full;
    EXPECT_TRUE(const_full.target<int (*)()>() != 0);
    EXPECT_TRUE(const_full.target<int (*)(int)>() == 0);
    EXPECT_TRUE(empty.target<int (*)()>() == 0);
  }
  {
    cxx14::function<int(int)> empty;
    cxx14::function<int(int)> copy(empty);
    EXPECT_FALSE(copy);
    cxx14::function<int(int)> full = &functional_test::free_sum1;
    const cxx14::function<int(int)>& const_full = full;
    EXPECT_TRUE(const_full.target<int (*)(int)>() != 0);
    EXPECT_TRUE(const_full.target<int (*)()>() == 0);
    EXPECT_TRUE(empty.target<int (*)(int)>() == 0);
  }
  {
    cxx14::function<int(int, int)> empty;
    cxx14::function<int(int, int)> copy(empty);
    EXPECT_FALSE(copy);
    cxx14::function<int(int, int)> full = &functional_test::free_sum2;
    const cxx14::function<int(int, int)>& const_full = full;
    EXPECT_TRUE(const_full.target<int (*)(int, int)>() != 0);
    EXPECT_TRUE(const_full.target<int (*)(int)>() == 0);
    EXPECT_TRUE(empty.target<int (*)(int, int)>() == 0);
  }
  {
    cxx14::function<int(int, int, int)> empty;
    cxx14::function<int(int, int, int)> copy(empty);
    EXPECT_FALSE(copy);
    cxx14::function<int(int, int, int)> full = &functional_test::free_sum3;
    const cxx14::function<int(int, int, int)>& const_full = full;
    EXPECT_TRUE(const_full.target<int (*)(int, int, int)>() != 0);
    EXPECT_TRUE(const_full.target<int (*)(int, int)>() == 0);
    EXPECT_TRUE(empty.target<int (*)(int, int, int)>() == 0);
  }
  {
    cxx14::function<int(int, int, int, int)> empty;
    cxx14::function<int(int, int, int, int)> copy(empty);
    EXPECT_FALSE(copy);
    cxx14::function<int(int, int, int, int)> full =
        &functional_test::free_sum4;
    const cxx14::function<int(int, int, int, int)>& const_full = full;
    EXPECT_TRUE(const_full.target<int (*)(int, int, int, int)>() != 0);
    EXPECT_TRUE(const_full.target<int (*)(int, int, int)>() == 0);
    EXPECT_TRUE(empty.target<int (*)(int, int, int, int)>() == 0);
  }
  {
    cxx14::function<int(int, int, int, int, int)> empty;
    cxx14::function<int(int, int, int, int, int)> copy(empty);
    EXPECT_FALSE(copy);
    cxx14::function<int(int, int, int, int, int)> full =
        &functional_test::free_sum5;
    const cxx14::function<int(int, int, int, int, int)>& const_full = full;
    EXPECT_TRUE(const_full.target<
                int (*)(int, int, int, int, int)>() != 0);
    EXPECT_TRUE(const_full.target<int (*)(int, int, int, int)>() == 0);
    EXPECT_TRUE(empty.target<int (*)(int, int, int, int, int)>() == 0);
  }
  {
    cxx14::function<int(int, int, int, int, int, int)> empty;
    cxx14::function<int(int, int, int, int, int, int)> copy(empty);
    EXPECT_FALSE(copy);
    cxx14::function<int(int, int, int, int, int, int)> full =
        &functional_test::free_sum6;
    const cxx14::function<int(int, int, int, int, int, int)>& const_full =
        full;
    EXPECT_TRUE(const_full.target<
                int (*)(int, int, int, int, int, int)>() != 0);
    EXPECT_TRUE(const_full.target<int (*)(int, int, int, int, int)>() == 0);
    EXPECT_TRUE(empty.target<
                int (*)(int, int, int, int, int, int)>() == 0);
  }
  {
    cxx14::function<int(int, int, int, int, int, int, int)> empty;
    cxx14::function<int(int, int, int, int, int, int, int)> copy(empty);
    EXPECT_FALSE(copy);
    cxx14::function<int(int, int, int, int, int, int, int)> full =
        &functional_test::free_sum7;
    const cxx14::function<int(int, int, int, int, int, int, int)>&
        const_full = full;
    EXPECT_TRUE(const_full.target<
                int (*)(int, int, int, int, int, int, int)>() != 0);
    EXPECT_TRUE(const_full.target<
                int (*)(int, int, int, int, int, int)>() == 0);
    EXPECT_TRUE(empty.target<
                int (*)(int, int, int, int, int, int, int)>() == 0);
  }
  {
    cxx14::function<int(int, int, int, int, int, int, int, int)> empty;
    cxx14::function<int(int, int, int, int, int, int, int, int)> copy(empty);
    EXPECT_FALSE(copy);
    cxx14::function<int(int, int, int, int, int, int, int, int)> full =
        &functional_test::free_sum8;
    const cxx14::function<int(int, int, int, int, int, int, int, int)>&
        const_full = full;
    EXPECT_TRUE(const_full.target<
                int (*)(int, int, int, int, int, int, int, int)>() != 0);
    EXPECT_TRUE(const_full.target<
                int (*)(int, int, int, int, int, int, int)>() == 0);
    EXPECT_TRUE(empty.target<
                int (*)(int, int, int, int, int, int, int, int)>() == 0);
  }
}

TEST(FunctionalFunction, MemberFunctionPointerArities)
{
  functional_test::Widget widget(5);
  int a1 = 1;
  int a2 = 2;
  int a3 = 3;
  int a4 = 4;
  int a5 = 5;
  int a6 = 6;
  int a7 = 7;

  {
    cxx14::function<int(functional_test::Widget&, int, int)> member(
        &functional_test::Widget::sum2);
    EXPECT_EQ(3, member(widget, a1, a2));
  }
  {
    cxx14::function<int(functional_test::Widget&, int, int, int)> member(
        &functional_test::Widget::sum3);
    EXPECT_EQ(6, member(widget, a1, a2, a3));
  }
  {
    cxx14::function<int(functional_test::Widget&, int, int, int, int)>
        member(&functional_test::Widget::sum4);
    EXPECT_EQ(10, member(widget, a1, a2, a3, a4));
  }
  {
    cxx14::function<int(functional_test::Widget&, int, int, int, int, int)>
        member(&functional_test::Widget::sum5);
    EXPECT_EQ(15, member(widget, a1, a2, a3, a4, a5));
  }
  {
    cxx14::function<int(functional_test::Widget&,
                        int, int, int, int, int, int)>
        member(&functional_test::Widget::sum6);
    EXPECT_EQ(21, member(widget, a1, a2, a3, a4, a5, a6));
  }
  {
    cxx14::function<int(functional_test::Widget&,
                        int, int, int, int, int, int, int)>
        member(&functional_test::Widget::sum7);
    EXPECT_EQ(28, member(widget, a1, a2, a3, a4, a5, a6, a7));
  }
  {
    cxx14::function<int(functional_test::Widget&,
                        int, int, int, int, int, int, int)> reference_member(
        &functional_test::Widget::sum7);
    EXPECT_TRUE(reference_member.target<
                int (functional_test::Widget::*)(
                    int, int, int, int, int, int, int) const>() != 0);
  }
}

TEST(FunctionalFunction, EmptyConstTargetMatrix)
{
  const cxx14::function<int()> arity0;
  const cxx14::function<int(int)> arity1;
  const cxx14::function<int(int, int)> arity2;
  const cxx14::function<int(int, int, int)> arity3;
  const cxx14::function<int(int, int, int, int)> arity4;
  const cxx14::function<int(int, int, int, int, int)> arity5;
  const cxx14::function<int(int, int, int, int, int, int)> arity6;
  const cxx14::function<int(int, int, int, int, int, int, int)> arity7;
  const cxx14::function<int(int, int, int, int, int, int, int, int)> arity8;

  EXPECT_TRUE(arity0.target<int (*)()>() == 0);
  EXPECT_TRUE(arity1.target<int (*)(int)>() == 0);
  EXPECT_TRUE(arity2.target<int (*)(int, int)>() == 0);
  EXPECT_TRUE(arity3.target<int (*)(int, int, int)>() == 0);
  EXPECT_TRUE(arity4.target<int (*)(int, int, int, int)>() == 0);
  EXPECT_TRUE(arity5.target<int (*)(int, int, int, int, int)>() == 0);
  EXPECT_TRUE(arity6.target<int (*)(int, int, int, int, int, int)>() == 0);
  EXPECT_TRUE(arity7.target<
              int (*)(int, int, int, int, int, int, int)>() == 0);
  EXPECT_TRUE(arity8.target<
              int (*)(int, int, int, int, int, int, int, int)>() == 0);
}
