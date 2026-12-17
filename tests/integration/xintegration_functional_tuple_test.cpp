// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 集成测试（第二部分）· 跨模块链路 4：functional + tuple + bind + invoke。
//
// 契约来源（docs/test-contract/，只从承诺出发）：
//   functional #6（invoke 普通可调用体 0~8 元）、#7（成员函数指针）、
//              #8（cv 成员函数）、#9（成员数据指针返回 cv 合并后的引用）、
//              #10（invoke + reference_wrapper）、#11（invoke + 智能指针）、
//              #20（mem_fn 成员函数）、#21（mem_fn 成员数据）、
//              #24（placeholders）、#25（is_placeholder）、
//              #26（is_bind_expression）、#27（is_reference_wrapper）、
//              #28（bind 0~8 个绑定实参）、#31（成员指针自动包装）、
//              #33/#34/#44（function 类型擦除与 operator()）、
//              #51/#53（result_of 弱结果类型）；
//   tuple      #10（get<I>）、#12（tuple_size）、#13（tuple_element）、
//              #14（make_tuple 的 decay 语义）、#15（tie 写穿）、
//              #21（比较六件套）。
//
// 黑盒：只 include 伞头 <cxx14/cxx14.hpp>；纯 C++98；无平台/编译器分支；
// 结果类型全部用 is_same 编译期断言（无 RTTI/无 decltype）。

#include <gtest/gtest.h>

#include <cxx14/cxx14.hpp>

namespace
{

struct Widget
{
  int base;

  explicit Widget(int __base) : base(__base) { }

  int add(int __value) const { return base + __value; }
};

int free_add(int __lhs, int __rhs) { return __lhs + __rhs; }
int free_sub(int __lhs, int __rhs) { return __lhs - __rhs; }

// C++98 无 decltype：以函数模板推导 bind 结果类型来检查 is_bind_expression。
template <typename T>
bool is_bind_expression_of(const T &)
{
  return cxx14::is_bind_expression<T>::value != 0;
}

} // namespace

// CONTRACT: functional:6 —— invoke(f, a1, a2) 普通可调用体
// CONTRACT: functional:7 —— invoke(pmf, obj/obj*) 成员函数指针
// CONTRACT: functional:8 —— invoke(pmf_cv, obj) cv 成员函数
// CONTRACT: functional:9 —— invoke(pmd, obj) 返回可写引用（写穿原对象）
// CONTRACT: functional:10 —— invoke(pm, reference_wrapper<T>)
// CONTRACT: functional:11 —— invoke(pm, shared_ptr) 按解引用 INVOKE
// CONTRACT: functional:51 —— result_of 弱结果类型（函数指针/PMF/PMD）
// CONTRACT: functional:53 —— 公开 cxx14::result_of 与内部契约同一实体
// CONTRACT: tuple:10 —— get<I> 返回元素引用
// CONTRACT: tuple:12 —— tuple_size 特化
// CONTRACT: tuple:13 —— tuple_element 特化
// CONTRACT: tuple:14 —— make_tuple 的 decay 结果类型
// CONTRACT: tuple:15 —— tie 写穿实参
// CONTRACT: tuple:21 —— tuple 比较六件套（字典序）
TEST(IntegrationFunctionalTuple, InvokeChainOverTupleAndSmartPointers)
{
  typedef int (*binary_function_pointer)(int, int);
  typedef int (Widget::*const_member_function)(int) const;
  typedef int Widget::*member_object;

  // tuple 作为调用实参的载体。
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

  // 成员数据指针：返回写穿原对象的引用。
  int &base = cxx14::invoke(&Widget::base, widget);
  base = 11;
  EXPECT_EQ(11, widget.base);

  // reference_wrapper 与智能指针对象按 INVOKE 规则解引用。
  EXPECT_EQ(16, cxx14::invoke(&Widget::add, cxx14::ref(widget), five));

  cxx14::shared_ptr<Widget> shared = cxx14::make_shared<Widget>(100);
  int one = 1;
  EXPECT_EQ(101, cxx14::invoke(&Widget::add, shared, one));
  EXPECT_EQ(100, cxx14::invoke(&Widget::base, shared));

  // 弱结果类型：函数指针/成员函数指针由类型推导，成员数据指针为 R&。
  EXPECT_TRUE((cxx14::is_same<int,
               cxx14::result_of<binary_function_pointer(int, int)>::type>::value));
  EXPECT_TRUE((cxx14::is_same<int,
               cxx14::result_of<const_member_function(Widget &, int)>::type>::value));
  EXPECT_TRUE((cxx14::is_same<int &,
               cxx14::result_of<member_object(Widget &)>::type>::value));

  // 字典序比较。
  EXPECT_TRUE(cxx14::make_tuple(1, 2) < cxx14::make_tuple(1, 3));
  EXPECT_TRUE(cxx14::make_tuple(2, 0) > cxx14::make_tuple(1, 9));
  EXPECT_TRUE(cxx14::make_tuple(1, 2) == cxx14::make_tuple(1, 2));
  EXPECT_TRUE(cxx14::make_tuple(1, 2) != cxx14::make_tuple(1, 3));
}

// CONTRACT: functional:20 —— mem_fn 成员函数（0~8 元）
// CONTRACT: functional:21 —— mem_fn 成员数据（cv 合并后的 R&）
// CONTRACT: functional:24 —— placeholders::_N 取第 N 个调用实参
// CONTRACT: functional:25 —— is_placeholder
// CONTRACT: functional:26 —— is_bind_expression
// CONTRACT: functional:27 —— is_reference_wrapper
// CONTRACT: functional:28 —— bind 0~8 个绑定实参（重排/重复/嵌套 binder）
// CONTRACT: functional:31 —— bind 成员指针自动按 INVOKE 包装
// CONTRACT: functional:33 —— function<R(Args...)> 类型擦除
// CONTRACT: functional:34 —— 默认构造的 function 为空
// CONTRACT: functional:44 —— function::operator() 调用保存目标
// CONTRACT: tuple:10 —— bind 的调用实参来自 tuple 元素
// CONTRACT: tuple:14 —— make_tuple 生成调用实参
TEST(IntegrationFunctionalTuple, BindMemFnAndFunctionCallChain)
{
  // bind 重排实参：free_sub(_2, _1)。
  int lhs = 9;
  int rhs = 4;
  EXPECT_EQ(-5, cxx14::bind(free_sub, cxx14::placeholders::_2,
                            cxx14::placeholders::_1)(lhs, rhs));
  EXPECT_EQ(5, cxx14::bind(free_sub, cxx14::placeholders::_1,
                           cxx14::placeholders::_2)(lhs, rhs));

  // 嵌套 binder：bind(free_add, bind(free_sub, _1, _2), _2)。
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

  // 绑定/占位符/引用包装的编译期 trait。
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

  // function 类型擦除：bind 结果与 mem_fn 结果都可由 function 保存调用。
  cxx14::function<int(int, int)> adder =
    cxx14::bind(free_add, cxx14::placeholders::_1, cxx14::placeholders::_2);
  EXPECT_TRUE(static_cast<bool>(adder));
  EXPECT_EQ(13, adder(lhs, rhs));

  cxx14::function<int(Widget &, int)> add_member = &Widget::add;
  EXPECT_EQ(21, add_member(widget, 0));

  cxx14::function<int(int, int)> empty;
  EXPECT_FALSE(static_cast<bool>(empty));
  EXPECT_THROW(empty(1, 2), cxx14::bad_function_call);

  // tuple 实参 -> bind 调用链（get 出的左值直接绑定到 invoke 形参）。
  cxx14::tuple<int, int> arguments = cxx14::make_tuple(30, 12);
  EXPECT_EQ(42, cxx14::invoke(adder, cxx14::get<0>(arguments),
                               cxx14::get<1>(arguments)));
}
