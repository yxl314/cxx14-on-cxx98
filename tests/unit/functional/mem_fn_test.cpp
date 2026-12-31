// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/functional/functional.hpp>
#include <cxx14/smart_ptr/smart_ptr.hpp>

#include "unit/functional/support_functional_fixtures.hpp"

namespace
{

template <typename _Fn>
struct nullary_call
{
  template <typename _U>
  static CXX14_TYPEOF((cxx14::declval<_U&>()(), 0)) _S_test(int);

  template <typename _U>
  static char _S_test(...);

  static const bool value = sizeof(_S_test<_Fn>(0)) == sizeof(int);
};

template <typename _Fn, typename _A1>
struct unary_call
{
  template <typename _U>
  static CXX14_TYPEOF((cxx14::declval<_U&>()(cxx14::declval<_A1>()), 0))
  _S_test(int);

  template <typename _U>
  static char _S_test(...);

  static const bool value = sizeof(_S_test<_Fn>(0)) == sizeof(int);
};

template <typename _Fn, typename _A1, typename _A2>
struct binary_call
{
  template <typename _U>
  static CXX14_TYPEOF((cxx14::declval<_U&>()(cxx14::declval<_A1>(),
                                              cxx14::declval<_A2>()),
                       0))
  _S_test(int);

  template <typename _U>
  static char _S_test(...);

  static const bool value = sizeof(_S_test<_Fn>(0)) == sizeof(int);
};

struct WidgetDerived : functional_test::Widget
{
};

template <typename _Fn, typename _A1, typename _A2, typename _A3>
struct ternary_call
{
  template <typename _U>
  static CXX14_TYPEOF((cxx14::declval<_U&>()(cxx14::declval<_A1>(),
                                              cxx14::declval<_A2>(),
                                              cxx14::declval<_A3>()),
                       0))
  _S_test(int);

  template <typename _U>
  static char _S_test(...);

  static const bool value = sizeof(_S_test<_Fn>(0)) == sizeof(int);
};

}

TEST(FunctionalMemFn, MemberFunctionBasic)
{
  functional_test::Widget widget(5);
  const functional_test::Widget const_widget(6);

  EXPECT_EQ(5, cxx14::mem_fn(&functional_test::Widget::read_const)(widget));
  EXPECT_EQ(6, cxx14::mem_fn(&functional_test::Widget::read_const)(
                   const_widget));
  EXPECT_EQ(5, cxx14::mem_fn(&functional_test::Widget::read_const)(&widget));

  EXPECT_EQ(8, cxx14::mem_fn(&functional_test::Widget::add)(widget, 3));
  EXPECT_EQ(8, widget.value);

  int a1 = 1;
  int a2 = 2;
  int a3 = 3;
  int a4 = 4;
  int a5 = 5;
  int a6 = 6;
  int a7 = 7;

  EXPECT_EQ(3, cxx14::mem_fn(&functional_test::Widget::sum2)(
                   widget, a1, a2));
  EXPECT_EQ(6, cxx14::mem_fn(&functional_test::Widget::sum3)(
                   widget, a1, a2, a3));
  EXPECT_EQ(10, cxx14::mem_fn(&functional_test::Widget::sum4)(
                    widget, a1, a2, a3, a4));
  EXPECT_EQ(15, cxx14::mem_fn(&functional_test::Widget::sum5)(
                    widget, a1, a2, a3, a4, a5));
  EXPECT_EQ(21, cxx14::mem_fn(&functional_test::Widget::sum6)(
                    widget, a1, a2, a3, a4, a5, a6));
  EXPECT_EQ(28, cxx14::mem_fn(&functional_test::Widget::sum7)(
                    widget, a1, a2, a3, a4, a5, a6, a7));

  functional_test::DerivedWidget derived;
  derived.base_value = 17;
  EXPECT_EQ(17, cxx14::mem_fn(&functional_test::BaseWidget::base_read)(
                    derived));
}

TEST(FunctionalMemFn, ReferenceWrapperAndSmartPointerObjects)
{
  functional_test::Widget widget(9);
  const functional_test::Widget const_widget(10);
  cxx14::shared_ptr<functional_test::Widget> shared(
      new functional_test::Widget(11));

  EXPECT_TRUE(cxx14::mem_fn(&functional_test::Widget::read_const)(
                  cxx14::ref(widget)) == 9);
  EXPECT_TRUE(cxx14::mem_fn(&functional_test::Widget::read_const)(
                  cxx14::ref(const_widget)) == 10);
  EXPECT_TRUE(cxx14::mem_fn(&functional_test::Widget::read_const)(
                  cxx14::cref(widget)) == 9);

  EXPECT_EQ(11, cxx14::mem_fn(&functional_test::Widget::read_const)(shared));

  EXPECT_EQ(12, cxx14::mem_fn(&functional_test::Widget::read_const)(
                    functional_test::Widget(12)));

  EXPECT_EQ(30, cxx14::mem_fn(&functional_test::Widget::add_const)(
                    widget, 21));
  EXPECT_EQ(21, cxx14::mem_fn(&functional_test::Widget::sum2)(
                    widget, 20, 1));
}

TEST(FunctionalMemFn, MemberData)
{
  functional_test::Widget widget(5);
  const functional_test::Widget const_widget(6);
  volatile functional_test::Widget volatile_storage;
  volatile_storage.value = 7;
  functional_test::Widget cv_storage;
  cv_storage.value = 8;
  const volatile functional_test::Widget& cv_widget = cv_storage;
  cxx14::shared_ptr<functional_test::Widget> shared(
      new functional_test::Widget(9));

  int functional_test::Widget::*member = &functional_test::Widget::value;

  int& plain = cxx14::mem_fn(member)(widget);
  plain = 50;
  EXPECT_EQ(50, widget.value);
  EXPECT_TRUE(&cxx14::mem_fn(member)(widget) == &widget.value);

  EXPECT_TRUE(&cxx14::mem_fn(member)(const_widget) == &const_widget.value);
  EXPECT_EQ(6, cxx14::mem_fn(member)(const_widget));

  EXPECT_TRUE(&cxx14::mem_fn(member)(volatile_storage) ==
              &volatile_storage.value);
  EXPECT_EQ(7, cxx14::mem_fn(member)(volatile_storage));

  EXPECT_TRUE(&cxx14::mem_fn(member)(cv_widget) == &cv_widget.value);
  EXPECT_EQ(8, cxx14::mem_fn(member)(cv_widget));

  int& through_pointer = cxx14::mem_fn(member)(&widget);
  through_pointer = 51;
  EXPECT_EQ(51, widget.value);
  int& through_wrapper = cxx14::mem_fn(member)(cxx14::ref(widget));
  through_wrapper = 52;
  EXPECT_EQ(52, widget.value);

  int& through_shared = cxx14::mem_fn(member)(shared);
  through_shared = 53;
  EXPECT_EQ(53, shared->value);

  EXPECT_EQ(54, cxx14::mem_fn(member)(functional_test::Widget(54)));

  functional_test::ArrayHolder holder;
  int (&slots)[3] = cxx14::mem_fn(&functional_test::ArrayHolder::slots)(holder);
  EXPECT_EQ(2, slots[1]);
  slots[2] = 30;
  EXPECT_EQ(30, holder.slots[2]);
}

TEST(FunctionalMemFn, CvVarargAndArity8)
{
  functional_test::Widget widget(10);
  const functional_test::Widget const_widget(20);
  volatile functional_test::Widget volatile_widget;
  volatile_widget.value = 30;
  functional_test::Widget cv_storage(40);
  const volatile functional_test::Widget& cv_widget = cv_storage;

  int a1 = 3;

  EXPECT_EQ(13, cxx14::mem_fn(&functional_test::Widget::add)(widget, a1));
  EXPECT_EQ(23, cxx14::mem_fn(&functional_test::Widget::add_const)(
                    const_widget, a1));
  EXPECT_EQ(33, cxx14::mem_fn(&functional_test::Widget::add_volatile)(
                    volatile_widget, a1));
  EXPECT_EQ(43, cxx14::mem_fn(&functional_test::Widget::add_cv)(
                    cv_widget, a1));

  EXPECT_EQ(13, cxx14::mem_fn(&functional_test::Widget::read)(widget));
  EXPECT_EQ(20, cxx14::mem_fn(&functional_test::Widget::read_const)(
                    const_widget));
  EXPECT_EQ(30, cxx14::mem_fn(&functional_test::Widget::read_volatile)(
                    volatile_widget));
  EXPECT_EQ(40, cxx14::mem_fn(&functional_test::Widget::read_cv)(cv_widget));

  EXPECT_EQ(16, cxx14::mem_fn(&functional_test::Widget::vararg_add)(
                    widget, a1));

  int v1 = 1;
  int v2 = 2;
  int v3 = 3;
  int v4 = 4;
  int v5 = 5;
  int v6 = 6;
  int v7 = 7;
  EXPECT_EQ(28, cxx14::mem_fn(&functional_test::Widget::sum7)(
                    widget, v1, v2, v3, v4, v5, v6, v7));
}

TEST(FunctionalMemFn, ResultTypeTraits)
{
  typedef cxx14::_Mem_fn<int (functional_test::Widget::*)() const> nullary_traits;
  typedef cxx14::_Mem_fn<int (functional_test::Widget::*)(int) const>
      unary_traits;
  EXPECT_TRUE((functional_test::same_type<
               int, nullary_traits::result_type>::value));
  EXPECT_TRUE((functional_test::same_type<
               int, unary_traits::result_type>::value));

  functional_test::Widget widget(7);
  nullary_traits read(&functional_test::Widget::read_const);
  EXPECT_EQ(7, read(widget));
  unary_traits add(&functional_test::Widget::add_const);
  int a1 = 2;
  EXPECT_EQ(9, add(widget, a1));

  typedef cxx14::_Mem_fn<int functional_test::Widget::*> data_traits;
  EXPECT_TRUE((functional_test::same_type<
               int&, data_traits::result_type>::value));
  data_traits member(&functional_test::Widget::value);
  int& reference = member(widget);
  reference = 77;
  EXPECT_EQ(77, widget.value);
}

TEST(FunctionalMemFn, SfinaeFriendlyCallOperator)
{
  typedef functional_test::Widget Widget;
  typedef int (Widget::*nullary_pmf)() const;
  typedef int (Widget::*unary_pmf)(int) const;
  typedef int (Widget::*binary_pmf)(int, int) const;
  typedef int (Widget::*nonconst_pmf)(int);
  typedef int Widget::*data_pmf;
  typedef cxx14::_Mem_fn<nullary_pmf> nullary_fn;
  typedef cxx14::_Mem_fn<unary_pmf> unary_fn;
  typedef cxx14::_Mem_fn<binary_pmf> binary_fn;
  typedef cxx14::_Mem_fn<nonconst_pmf> nonconst_fn;
  typedef cxx14::_Mem_fn<data_pmf> data_fn;
  typedef cxx14::_Mem_fn<int (functional_test::BaseWidget::*)() const> base_fn;

  EXPECT_TRUE((nullary_call<nullary_fn>::value == false));
  EXPECT_TRUE((unary_call<nullary_fn, Widget&>::value == true));
  EXPECT_TRUE((binary_call<nullary_fn, Widget&, int&>::value == false));
  EXPECT_TRUE((unary_call<unary_fn, Widget&>::value == false));
  EXPECT_TRUE((binary_call<unary_fn, Widget&, int&>::value == true));
  EXPECT_TRUE((ternary_call<unary_fn, Widget&, int&, int&>::value == false));
  EXPECT_TRUE((binary_call<binary_fn, Widget&, int&>::value == false));
  EXPECT_TRUE((ternary_call<binary_fn, Widget&, int&, int&>::value == true));

  EXPECT_TRUE((binary_call<unary_fn, Widget&, int&>::value == true));
  EXPECT_TRUE((binary_call<unary_fn, Widget&, double&>::value == true));
  EXPECT_TRUE((binary_call<unary_fn, Widget&, const int&>::value == true));
  EXPECT_TRUE((binary_call<unary_fn, const Widget&, int&>::value == true));
  EXPECT_TRUE((binary_call<nonconst_fn, const Widget&, int&>::value == false));
  EXPECT_TRUE((binary_call<unary_fn, int&, int&>::value == false));
  EXPECT_TRUE((binary_call<unary_fn, WidgetDerived&, int&>::value == true));
  EXPECT_TRUE((unary_call<base_fn, functional_test::DerivedWidget&>::value ==
               true));
  EXPECT_TRUE((unary_call<base_fn, Widget&>::value == false));

  EXPECT_TRUE((binary_call<unary_fn, Widget*, int&>::value == true));
  EXPECT_TRUE((unary_call<unary_fn,
                          cxx14::reference_wrapper<Widget> >::value == false));
  EXPECT_TRUE((unary_call<nullary_fn,
                          cxx14::reference_wrapper<Widget> >::value == true));
  EXPECT_TRUE((binary_call<unary_fn, cxx14::reference_wrapper<Widget>,
                           int&>::value == true));
  EXPECT_TRUE((unary_call<nullary_fn, Widget>::value == true));
  EXPECT_TRUE((unary_call<nonconst_fn, Widget>::value == false));

  EXPECT_TRUE((nullary_call<data_fn>::value == false));
  EXPECT_TRUE((unary_call<data_fn, Widget&>::value == true));
  EXPECT_TRUE((unary_call<data_fn, const Widget&>::value == true));
  EXPECT_TRUE((unary_call<data_fn, Widget*>::value == true));
  EXPECT_TRUE((unary_call<data_fn, int&>::value == false));
  EXPECT_TRUE((binary_call<data_fn, Widget&, int&>::value == false));

  nullary_pmf null_pmf = 0;
  data_pmf null_pmf_data = 0;
  (void)null_pmf;
  (void)null_pmf_data;
  EXPECT_TRUE((nullary_call<cxx14::_Mem_fn<nullary_pmf> >::value == false));
  EXPECT_TRUE((unary_call<cxx14::_Mem_fn<nullary_pmf>, Widget&>::value ==
               true));

  typedef cxx14::_Mem_fn<long (Widget::*)() volatile> volatile_fn;
  typedef cxx14::_Mem_fn<int (Widget::*)() const volatile> cv_fn;
  EXPECT_TRUE((unary_call<volatile_fn, Widget&>::value == true));
  EXPECT_TRUE((unary_call<volatile_fn, volatile Widget&>::value == true));
  EXPECT_TRUE((unary_call<volatile_fn, const Widget&>::value == false));
  EXPECT_TRUE((unary_call<cv_fn, const Widget&>::value == true));
  EXPECT_TRUE((unary_call<cv_fn, const volatile Widget&>::value == true));
  EXPECT_TRUE((unary_call<cv_fn, volatile Widget&>::value == true));
  EXPECT_TRUE((unary_call<nonconst_fn, const volatile Widget&>::value ==
               false));

  Widget widget(7);
  const Widget const_widget(8);
  int a1 = 1;
  int a2 = 2;
  EXPECT_EQ(8, cxx14::mem_fn(&Widget::add_const)(widget, a1));
  EXPECT_EQ(3, cxx14::mem_fn(&Widget::sum2)(widget, a1, a2));
  EXPECT_EQ(5, cxx14::mem_fn(&Widget::sum2)(widget, 3, a2));
  EXPECT_EQ(8, cxx14::mem_fn(&Widget::read_const)(const_widget));
  int& slot = cxx14::mem_fn(&Widget::value)(widget);
  slot = 9;
  EXPECT_EQ(9, widget.value);
}
