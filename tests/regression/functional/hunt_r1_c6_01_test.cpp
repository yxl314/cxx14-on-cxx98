// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/functional/functional.hpp>

namespace functional_regression_c601
{
template <typename _A, typename _B>
struct same_type
{
  enum
  {
    value = 0
  };
};

template <typename _A>
struct same_type<_A, _A>
{
  enum
  {
    value = 1
  };
};

struct Widget
{
  int value;

  Widget() : value(0) {}
  explicit Widget(int __v) : value(__v) {}
};

struct Unary
{
  typedef int result_type;

  int operator()(int __x) const { return __x + 1; }
};

inline int free_unary(int __x) { return __x + 1; }

struct OddAddress
{
  int value;

  OddAddress() : value(0) {}

  OddAddress* operator&() { return 0; }
};
}

TEST(FunctionalRegression, HuntR1C601ReferenceWrapperLvalueSemantics)
{
  int value = 5;
  cxx14::reference_wrapper<int> wrapper(value);

  EXPECT_TRUE(&wrapper.get() == &value);
  int& implicit = wrapper;
  EXPECT_TRUE(&implicit == &value);

  wrapper.get() = 7;
  EXPECT_EQ(7, value);
  value = 9;
  EXPECT_EQ(9, wrapper.get());

  const cxx14::reference_wrapper<int> const_wrapper(value);
  const_wrapper.get() = 11;
  EXPECT_EQ(11, value);

  cxx14::reference_wrapper<int> copy(wrapper);
  cxx14::reference_wrapper<int> assigned(value);
  assigned = wrapper;
  EXPECT_TRUE(&copy.get() == &value);
  EXPECT_TRUE(&assigned.get() == &value);
  EXPECT_TRUE((functional_regression_c601::same_type<
                   int, cxx14::reference_wrapper<int>::type>::value != 0));
}

TEST(FunctionalRegression, HuntR1C601ConstLvalueAndCrefPath)
{
  const int const_value = 4;

  cxx14::reference_wrapper<const int> read_only = cxx14::cref(const_value);
  EXPECT_TRUE(&read_only.get() == &const_value);
  EXPECT_EQ(4, read_only.get());
  EXPECT_TRUE((functional_regression_c601::same_type<
                   const int, cxx14::reference_wrapper<const int>::type>::
                   value != 0));

  cxx14::reference_wrapper<const int> direct(const_value);
  EXPECT_TRUE(&direct.get() == &const_value);

  int value = 6;
  cxx14::reference_wrapper<const int> from_mutable = cxx14::cref(value);
  EXPECT_TRUE(&from_mutable.get() == &value);

  cxx14::reference_wrapper<int> plain = cxx14::ref(value);
  cxx14::reference_wrapper<const int> cref_of_wrapper = cxx14::cref(plain);
  EXPECT_TRUE(&cref_of_wrapper.get() == &value);

  const functional_regression_c601::Widget const_widget(8);
  cxx14::reference_wrapper<const functional_regression_c601::Widget>
      widget_wrapper = cxx14::cref(const_widget);
  EXPECT_EQ(8, widget_wrapper.get().value);
  EXPECT_TRUE(&widget_wrapper.get() == &const_widget);
}

TEST(FunctionalRegression, HuntR1C601RefOfConstLvalueReturnsConstWrapper)
{
  const int const_value = 8;

  cxx14::reference_wrapper<const int> wrapped = cxx14::ref(const_value);
  EXPECT_TRUE(&wrapped.get() == &const_value);
  EXPECT_TRUE((functional_regression_c601::same_type<
                   const int, cxx14::reference_wrapper<const int>::type>::
                   value != 0));

  int value = 3;
  cxx14::reference_wrapper<int> mutable_wrapped = cxx14::ref(value);
  EXPECT_TRUE(&mutable_wrapped.get() == &value);
  mutable_wrapped.get() = 4;
  EXPECT_EQ(4, value);
}

TEST(FunctionalRegression, HuntR1C601CallableFunctionAndMemberTargets)
{
  cxx14::reference_wrapper<int(int)> function_wrapper =
      cxx14::ref(functional_regression_c601::free_unary);
  int argument = 5;
  EXPECT_EQ(6, function_wrapper(argument));

  const functional_regression_c601::Unary const_unary =
      functional_regression_c601::Unary();
  cxx14::reference_wrapper<const functional_regression_c601::Unary>
      cref_unary = cxx14::cref(const_unary);
  int unary_argument = 1;
  EXPECT_EQ(2, cref_unary(unary_argument));

  int functional_regression_c601::Widget::*member =
      &functional_regression_c601::Widget::value;
  cxx14::reference_wrapper<int functional_regression_c601::Widget::*> pmd =
      cxx14::ref(member);
  functional_regression_c601::Widget widget(7);
  int& member_reference = pmd(widget);
  EXPECT_TRUE(&member_reference == &widget.value);
  member_reference = 12;
  EXPECT_EQ(12, widget.value);

  functional_regression_c601::OddAddress odd;
  odd.value = 1;
  EXPECT_TRUE(odd.operator&() == 0);
  cxx14::reference_wrapper<functional_regression_c601::OddAddress> odd_wrapper(
      odd);
  EXPECT_TRUE(&odd_wrapper.get().value == &odd.value);
  odd_wrapper.get().value = 2;
  EXPECT_EQ(2, odd.value);
}
