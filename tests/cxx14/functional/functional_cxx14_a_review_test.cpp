// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/container/container.hpp>
#include <cxx14/functional/functional.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/smart_ptr/smart_ptr.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <functional>
#include <string>
#include <type_traits>

namespace
{

template <typename A, typename B>
struct same_type : ::std::false_type
{
};

template <typename A>
struct same_type<A, A> : ::std::true_type
{
};

template <typename H, typename T, typename = void>
struct is_callable : ::std::false_type
{
};

template <typename H, typename T>
struct is_callable<
    H, T,
    decltype(void(::std::declval<H>()(::std::declval<T>())))>
    : ::std::true_type
{
};

template <typename T, typename = void>
struct has_is_transparent : ::std::false_type
{
};

template <typename T>
struct has_is_transparent<
    T, decltype(void(static_cast<typename T::is_transparent*>(0)))>
    : ::std::true_type
{
};

struct PlainClass
{
  int value;
};

struct ConvertibleToSizeT
{
  operator ::std::size_t() const { return 5; }
};

enum PlainEnum
{
  plain_enum_a = 0,
  plain_enum_b = 4
};

int free_function(int value) { return value + 1; }

struct StatefulFunctor
{
  int base;
  explicit StatefulFunctor(int b) : base(b) {}
  int operator()(int value) const { return base + value; }
};

struct WeakResultFunctor
{
  int* calls;
  explicit WeakResultFunctor(int* c) : calls(c) {}
  int operator()(int value) const
  {
    ++*calls;
    return value * 2;
  }
};

}

TEST(FunctionalCxx14AReview, NonTransparentFunctionObjectsMatchStd)
{
  EXPECT_EQ(cxx14::plus<int>()(2, 3), std::plus<int>()(2, 3));
  EXPECT_EQ(cxx14::minus<int>()(2, 3), std::minus<int>()(2, 3));
  EXPECT_EQ(cxx14::multiplies<int>()(2, 3), std::multiplies<int>()(2, 3));
  EXPECT_EQ(cxx14::divides<int>()(7, 2), std::divides<int>()(7, 2));
  EXPECT_EQ(cxx14::modulus<int>()(7, 3), std::modulus<int>()(7, 3));
  EXPECT_EQ(cxx14::negate<int>()(5), std::negate<int>()(5));
  EXPECT_EQ(cxx14::bit_and<unsigned>()(6u, 3u),
            std::bit_and<unsigned>()(6u, 3u));
  EXPECT_EQ(cxx14::bit_or<unsigned>()(6u, 3u),
            std::bit_or<unsigned>()(6u, 3u));
  EXPECT_EQ(cxx14::bit_xor<unsigned>()(6u, 3u),
            std::bit_xor<unsigned>()(6u, 3u));
  EXPECT_EQ(cxx14::bit_not<unsigned>()(6u), std::bit_not<unsigned>()(6u));
  EXPECT_EQ(cxx14::equal_to<int>()(1, 1), std::equal_to<int>()(1, 1));
  EXPECT_EQ(cxx14::not_equal_to<int>()(1, 2), std::not_equal_to<int>()(1, 2));
  EXPECT_EQ(cxx14::greater<int>()(2, 1), std::greater<int>()(2, 1));
  EXPECT_EQ(cxx14::greater_equal<int>()(2, 2),
            std::greater_equal<int>()(2, 2));
  EXPECT_EQ(cxx14::less<int>()(1, 2), std::less<int>()(1, 2));
  EXPECT_EQ(cxx14::less_equal<int>()(2, 1), std::less_equal<int>()(2, 1));
  EXPECT_EQ(cxx14::logical_and<bool>()(true, false),
            std::logical_and<bool>()(true, false));
  EXPECT_EQ(cxx14::logical_or<bool>()(true, false),
            std::logical_or<bool>()(true, false));
  EXPECT_EQ(cxx14::logical_not<bool>()(true),
            std::logical_not<bool>()(true));

  EXPECT_TRUE((same_type<cxx14::plus<int>::first_argument_type,
                         std::plus<int>::first_argument_type>::value));
  EXPECT_TRUE((same_type<cxx14::plus<int>::second_argument_type,
                         std::plus<int>::second_argument_type>::value));
  EXPECT_TRUE((same_type<cxx14::plus<int>::result_type,
                         std::plus<int>::result_type>::value));
  EXPECT_TRUE((same_type<cxx14::bit_not<int>::argument_type,
                         std::bit_not<int>::argument_type>::value));
  EXPECT_TRUE((same_type<cxx14::bit_not<int>::result_type,
                         std::bit_not<int>::result_type>::value));
}

TEST(FunctionalCxx14AReview, TransparentSpecializationsMatchStd)
{
  EXPECT_EQ(cxx14::less<>()(1, 2), std::less<>()(1, 2));
  EXPECT_EQ(cxx14::less<>()(2.5, 1), std::less<>()(2.5, 1));
  EXPECT_EQ(cxx14::greater<>()(2.5, 1), std::greater<>()(2.5, 1));
  EXPECT_EQ(cxx14::equal_to<>()(1, 1.0), std::equal_to<>()(1, 1.0));
  EXPECT_EQ(cxx14::not_equal_to<>()(1, 2.0), std::not_equal_to<>()(1, 2.0));
  EXPECT_EQ(cxx14::less_equal<>()(1, 2.0), std::less_equal<>()(1, 2.0));
  EXPECT_EQ(cxx14::greater_equal<>()(2.0, 2), std::greater_equal<>()(2.0, 2));
  EXPECT_EQ(cxx14::logical_and<>()(1, 2), std::logical_and<>()(1, 2));
  EXPECT_EQ(cxx14::logical_and<>()(1, 0), std::logical_and<>()(1, 0));
  EXPECT_EQ(cxx14::logical_or<>()(0, 2), std::logical_or<>()(0, 2));
  EXPECT_EQ(cxx14::logical_not<>()(0), std::logical_not<>()(0));

  EXPECT_TRUE(has_is_transparent<cxx14::less<> >::value);
  EXPECT_TRUE(has_is_transparent<cxx14::greater<> >::value);
  EXPECT_TRUE(has_is_transparent<cxx14::equal_to<> >::value);
  EXPECT_TRUE(has_is_transparent<cxx14::not_equal_to<> >::value);
  EXPECT_TRUE(has_is_transparent<cxx14::less_equal<> >::value);
  EXPECT_TRUE(has_is_transparent<cxx14::greater_equal<> >::value);
  EXPECT_TRUE(has_is_transparent<cxx14::logical_and<> >::value);
  EXPECT_TRUE(has_is_transparent<cxx14::logical_or<> >::value);
  EXPECT_TRUE(has_is_transparent<cxx14::logical_not<> >::value);
  EXPECT_FALSE(has_is_transparent<cxx14::less<int> >::value);
}

TEST(FunctionalCxx14AReview, ReferenceWrapperMatchesStd)
{
  int value = 5;
  cxx14::reference_wrapper<int> cxx14_ref = cxx14::ref(value);
  std::reference_wrapper<int> std_ref = std::ref(value);
  EXPECT_EQ(cxx14_ref.get(), std_ref.get());
  EXPECT_TRUE((same_type<cxx14::reference_wrapper<int>::type,
                         std::reference_wrapper<int>::type>::value));

  cxx14::reference_wrapper<int> unwrapped = cxx14::ref(cxx14_ref);
  EXPECT_EQ(&unwrapped.get(), &value);

  int& raw = cxx14_ref;
  raw = 9;
  EXPECT_EQ(value, 9);

  const int const_value = 3;
  cxx14::reference_wrapper<const int> const_ref = cxx14::cref(const_value);
  EXPECT_EQ(&const_ref.get(), &const_value);

  cxx14::reference_wrapper<int(int)> function_ref = cxx14::ref(free_function);
  std::reference_wrapper<int(int)> std_function_ref =
      std::ref(free_function);
  EXPECT_EQ(function_ref(41), std_function_ref(41));
}

TEST(FunctionalCxx14AReview, MemFnMatchesStd)
{
  struct Widget
  {
    int value;
    int get() const { return value; }
    int add(int x) const { return value + x; }
  };

  Widget widget;
  widget.value = 11;
  EXPECT_EQ(cxx14::mem_fn(&Widget::get)(widget),
            std::mem_fn(&Widget::get)(widget));
  EXPECT_EQ(cxx14::mem_fn(&Widget::add)(widget, 4),
            std::mem_fn(&Widget::add)(widget, 4));
  EXPECT_EQ(cxx14::mem_fn(&Widget::get)(&widget),
            std::mem_fn(&Widget::get)(&widget));
  EXPECT_EQ(cxx14::mem_fn(&Widget::get)(cxx14::ref(widget)),
            std::mem_fn(&Widget::get)(std::ref(widget)));

  cxx14::mem_fn(&Widget::value)(widget) = 21;
  EXPECT_EQ(widget.value, 21);

  cxx14::shared_ptr<Widget> shared(new Widget());
  shared->value = 33;
  EXPECT_EQ(cxx14::mem_fn(&Widget::get)(shared),
            std::mem_fn(&Widget::get)(shared));
  cxx14::unique_ptr<Widget> unique(new Widget());
  unique->value = 44;
  EXPECT_EQ(cxx14::mem_fn(&Widget::get)(unique),
            std::mem_fn(&Widget::get)(unique));
}

TEST(FunctionalCxx14AReview, FunctionMatchesStd)
{
  cxx14::function<int(int)> empty;
  std::function<int(int)> std_empty;
  EXPECT_FALSE(empty);
  EXPECT_FALSE(std_empty);
  EXPECT_THROW(empty(1), cxx14::bad_function_call);
  EXPECT_THROW(std_empty(1), std::bad_function_call);

  cxx14::function<int(int)> function_object(StatefulFunctor(10));
  std::function<int(int)> std_function_object(StatefulFunctor(10));
  EXPECT_EQ(function_object(5), std_function_object(5));
  EXPECT_TRUE(function_object.target<StatefulFunctor>() != 0);
  EXPECT_EQ(function_object.target_type() == typeid(StatefulFunctor),
            std_function_object.target_type() ==
                typeid(StatefulFunctor));

  cxx14::function<int(int)> copy(function_object);
  function_object = StatefulFunctor(30);
  EXPECT_EQ(function_object(5), 35);
  EXPECT_EQ(copy(5), 15);

  copy = function_object;
  EXPECT_EQ(copy(5), 35);
  cxx14::function<int(int)> first(StatefulFunctor(1));
  cxx14::function<int(int)> second(StatefulFunctor(2));
  first.swap(second);
  EXPECT_EQ(first(0), 2);
  EXPECT_EQ(second(0), 1);
  cxx14::swap(first, second);
  EXPECT_EQ(first(0), 1);
  EXPECT_EQ(second(0), 2);

  cxx14::function<int()> nullary;
  EXPECT_FALSE(nullary);
  struct Eight
  {
    int operator()(int a, int b, int c, int d, int e, int f, int g,
                   int h) const
    {
      return a + b + c + d + e + f + g + h;
    }
  };
  cxx14::function<int(int, int, int, int, int, int, int, int)> eight(
      (Eight()));
  std::function<int(int, int, int, int, int, int, int, int)> std_eight(
      (Eight()));
  EXPECT_EQ(eight(1, 2, 3, 4, 5, 6, 7, 8),
            std_eight(1, 2, 3, 4, 5, 6, 7, 8));
}

TEST(FunctionalCxx14AReview, HashUsabilityAndSemanticsMatchStd)
{
  EXPECT_EQ((is_callable<cxx14::hash<int>, int>::value),
            (is_callable<std::hash<int>, int>::value));
  EXPECT_TRUE((is_callable<cxx14::hash<PlainEnum>, PlainEnum>::value));
  if (is_callable<std::hash<PlainEnum>, PlainEnum>::value)
    {
      EXPECT_EQ((is_callable<cxx14::hash<PlainEnum>, PlainEnum>::value),
                (is_callable<std::hash<PlainEnum>, PlainEnum>::value));
    }
  EXPECT_EQ((is_callable<cxx14::hash<ConvertibleToSizeT>,
                         ConvertibleToSizeT>::value),
            (is_callable<std::hash<ConvertibleToSizeT>,
                         ConvertibleToSizeT>::value));
  EXPECT_EQ((is_callable<cxx14::hash<PlainClass>, PlainClass>::value),
            (is_callable<std::hash<PlainClass>, PlainClass>::value));
  EXPECT_EQ((is_callable<cxx14::hash<long long>, long long>::value),
            (is_callable<std::hash<long long>, long long>::value));

  EXPECT_TRUE(cxx14::hash<int>()(42) == cxx14::hash<int>()(42));
  EXPECT_TRUE(cxx14::hash<PlainEnum>()(plain_enum_b) ==
              cxx14::hash<PlainEnum>()(plain_enum_b));
  EXPECT_EQ((cxx14::hash<double>()(0.0) == cxx14::hash<double>()(-0.0)),
            (std::hash<double>()(0.0) == std::hash<double>()(-0.0)));
  int target = 0;
  EXPECT_TRUE(cxx14::hash<int*>()(&target) == cxx14::hash<int*>()(&target));
}

TEST(FunctionalCxx14BReview, WeakResultTargetIsCallableWithVoidResult)
{
  int calls = 0;
  WeakResultFunctor functor(&calls);
  int argument = 3;

  static_assert(::std::is_same<decltype(cxx14::invoke(functor, argument)),
                               void>::value,
                "weak-result invoke must return void per B contract");
  static_assert(
      ::std::is_same<decltype(cxx14::ref(functor)(argument)), void>::value,
      "weak-result reference_wrapper call must return void per B contract");

  cxx14::invoke(functor, argument);
  cxx14::ref(functor)(argument);
  EXPECT_EQ(2, calls);

  static_assert(
      !::std::is_same<decltype(::std::ref(functor)(argument)), void>::value,
      "std reference_wrapper returns the real weak result");
}
