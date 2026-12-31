// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/cxx14.hpp>

namespace
{

struct Widget
{
  int base;

  explicit Widget(int __base) : base(__base) { }

  int add(int __cxx14_value) const { return base + __cxx14_value; }
};

int free_add(int __lhs, int __rhs) { return __lhs + __rhs; }
int free_sub(int __lhs, int __rhs) { return __lhs - __rhs; }

template <typename T>
bool is_bind_expression_of(const T &)
{
  return cxx14::is_bind_expression<T>::value != 0;
}

}

TEST(IntegrationFunctionalTuple, InvokeChainOverTupleAndSmartPointers)
{
  typedef int (*binary_function_pointer)(int, int);
  typedef int (Widget::*const_member_function)(int) const;
  typedef int Widget::*member_object;

  cxx14::tuple<int, int> arguments = cxx14::make_tuple(20, 22);
  EXPECT_EQ(2u, (cxx14::tuple_size<cxx14::tuple<int, int> >::value));
  EXPECT_TRUE((cxx14::is_same<int, cxx14::tuple_element<0, cxx14::tuple<int, int> >::type>::value));
  EXPECT_TRUE((cxx14::is_same<int, cxx14::tuple_element<1, cxx14::tuple<int, int> >::type>::value));

  int first = 0;
  int second = 0;
  cxx14::tie(first, second) = arguments;
  EXPECT_EQ(20, first);
  EXPECT_EQ(22, second);

  EXPECT_EQ(42, cxx14::invoke(free_add, cxx14::get<0>(arguments),
                               cxx14::get<1>(arguments)));

  Widget widget(10);
  int five = 5;
  int seven = 7;
  EXPECT_EQ(15, cxx14::invoke(&Widget::add, widget, five));
  EXPECT_EQ(17, cxx14::invoke(&Widget::add, &widget, seven));

  const Widget const_widget(3);
  EXPECT_EQ(8, cxx14::invoke(&Widget::add, const_widget, five));

  int &base = cxx14::invoke(&Widget::base, widget);
  base = 11;
  EXPECT_EQ(11, widget.base);

  EXPECT_EQ(16, cxx14::invoke(&Widget::add, cxx14::ref(widget), five));

  cxx14::shared_ptr<Widget> shared = cxx14::make_shared<Widget>(100);
  int one = 1;
  EXPECT_EQ(101, cxx14::invoke(&Widget::add, shared, one));
  EXPECT_EQ(100, cxx14::invoke(&Widget::base, shared));

  EXPECT_TRUE((cxx14::is_same<int,
               cxx14::result_of<binary_function_pointer(int, int)>::type>::value));
  EXPECT_TRUE((cxx14::is_same<int,
               cxx14::result_of<const_member_function(Widget &, int)>::type>::value));
  EXPECT_TRUE((cxx14::is_same<int &,
               cxx14::result_of<member_object(Widget &)>::type>::value));

  EXPECT_TRUE(cxx14::make_tuple(1, 2) < cxx14::make_tuple(1, 3));
  EXPECT_TRUE(cxx14::make_tuple(2, 0) > cxx14::make_tuple(1, 9));
  EXPECT_TRUE(cxx14::make_tuple(1, 2) == cxx14::make_tuple(1, 2));
  EXPECT_TRUE(cxx14::make_tuple(1, 2) != cxx14::make_tuple(1, 3));
}

TEST(IntegrationFunctionalTuple, BindMemFnAndFunctionCallChain)
{
  int lhs = 9;
  int rhs = 4;
  EXPECT_EQ(-5, cxx14::bind(free_sub, cxx14::placeholders::_2,
                            cxx14::placeholders::_1)(lhs, rhs));
  EXPECT_EQ(5, cxx14::bind(free_sub, cxx14::placeholders::_1,
                           cxx14::placeholders::_2)(lhs, rhs));

  EXPECT_EQ(9, cxx14::bind(free_add,
                           cxx14::bind(free_sub, cxx14::placeholders::_1,
                                       cxx14::placeholders::_2),
                           cxx14::placeholders::_2)(lhs, rhs));

  Widget widget(7);
  int five = 5;
  int zero = 0;
  int minus_eight = -8;
  EXPECT_EQ(12, cxx14::bind(&Widget::add, cxx14::placeholders::_1,
                            cxx14::placeholders::_2)(widget, five));
  EXPECT_EQ(7, cxx14::bind(&Widget::base, cxx14::placeholders::_1)(widget));
  EXPECT_EQ(7, cxx14::mem_fn(&Widget::add)(widget, zero));
  EXPECT_EQ(-1, cxx14::mem_fn(&Widget::add)(widget, minus_eight));

  int &member = cxx14::mem_fn(&Widget::base)(widget);
  member = 21;
  EXPECT_EQ(21, widget.base);

  EXPECT_EQ(2, cxx14::is_placeholder<cxx14::_Placeholder<2> >::value);
  EXPECT_EQ(0, cxx14::is_placeholder<int>::value);
  EXPECT_EQ(1, cxx14::is_placeholder<const cxx14::_Placeholder<1> >::value);
  EXPECT_TRUE(is_bind_expression_of(
                cxx14::bind(free_add, cxx14::placeholders::_1,
                            cxx14::placeholders::_2)));
  EXPECT_EQ(0, cxx14::is_bind_expression<int>::value);
  EXPECT_EQ(1, cxx14::is_reference_wrapper<
              cxx14::reference_wrapper<int> >::value);
  EXPECT_EQ(0, cxx14::is_reference_wrapper<int>::value);

  cxx14::function<int(int, int)> adder =
    cxx14::bind(free_add, cxx14::placeholders::_1, cxx14::placeholders::_2);
  EXPECT_TRUE(static_cast<bool>(adder));
  EXPECT_EQ(13, adder(lhs, rhs));

  cxx14::function<int(Widget &, int)> add_member = &Widget::add;
  EXPECT_EQ(21, add_member(widget, 0));

  cxx14::function<int(int, int)> empty;
  EXPECT_FALSE(static_cast<bool>(empty));
  EXPECT_THROW(empty(1, 2), cxx14::bad_function_call);

  cxx14::tuple<int, int> arguments = cxx14::make_tuple(30, 12);
  EXPECT_EQ(42, cxx14::invoke(adder, cxx14::get<0>(arguments),
                               cxx14::get<1>(arguments)));
}
