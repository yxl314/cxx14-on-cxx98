// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// functional 单元测试：reference_wrapper / ref / cref（契约驱动，从
// docs/test-contract/functional.md 的 A/B 契约行出发）。
//
// 契约行：#15（构造/拷贝/赋值/get/operator T&/type）、#16（ref/cref 与去重）、
//          #17（operator() 0~8 元 + PMD cv 合并）、#18（addressof 语义）、
//          #19（与 function/容器互操作）。
// 只使用公开接口：<cxx14/functional/functional.hpp>、
// <cxx14/container/container.hpp>（契约 #19 的容器互操作）。
// 无平台/编译器分支：引用语义一律用“原对象写回/地址相等”可观察量断言。

#include <gtest/gtest.h>

#include <cxx14/functional/functional.hpp>
#include <cxx14/container/container.hpp>

#include <typeinfo>

#include "unit/functional/support_functional_fixtures.hpp"

// CONTRACT: functional:15
TEST(FunctionalReferenceWrapper, ReferenceSemantics)
{
  int value = 5;
  cxx14::reference_wrapper<int> wrapper(value);

  // get() 返回原对象引用；operator T& 隐式转换等价。
  EXPECT_EQ(5, wrapper.get());
  EXPECT_TRUE(&wrapper.get() == &value);
  int& implicit = wrapper;
  EXPECT_TRUE(&implicit == &value);

  // 引用语义：包装后操作即原对象操作（双向可见）。
  wrapper.get() = 7;
  EXPECT_EQ(7, value);
  value = 9;
  EXPECT_EQ(9, wrapper.get());

  // 拷贝构造/拷贝赋值保持同一引用；type 嵌套名。
  cxx14::reference_wrapper<int> copy(wrapper);
  EXPECT_TRUE(&copy.get() == &value);
  cxx14::reference_wrapper<int> assigned(value);
  assigned = wrapper;
  EXPECT_TRUE(&assigned.get() == &value);

  EXPECT_TRUE((functional_test::same_type<
               int, cxx14::reference_wrapper<int>::type>::value));

  // const wrapper 仍返回可写 T&（引用对象本身不 const）。
  const cxx14::reference_wrapper<int> const_wrapper(value);
  const_wrapper.get() = 11;
  EXPECT_EQ(11, value);
}

// CONTRACT: functional:16
TEST(FunctionalReferenceWrapper, RefCref)
{
  int value = 3;
  const int const_value = 4;

  cxx14::reference_wrapper<int> plain = cxx14::ref(value);
  EXPECT_TRUE(&plain.get() == &value);

  // cref 返回 reference_wrapper<const T>；get() 是 const T&。
  cxx14::reference_wrapper<const int> read_only = cxx14::cref(const_value);
  EXPECT_EQ(4, read_only.get());
  EXPECT_TRUE(&read_only.get() == &const_value);
  EXPECT_TRUE((functional_test::same_type<
               const int, cxx14::reference_wrapper<const int>::type>::value));

  // wrapper 实参去重：ref(wrapper) 仍引用原对象，cref(wrapper) 取底层 const。
  cxx14::reference_wrapper<int> deduplicated = cxx14::ref(plain);
  EXPECT_TRUE(&deduplicated.get() == &value);
  cxx14::reference_wrapper<const int> cref_of_wrapper = cxx14::cref(plain);
  EXPECT_TRUE(&cref_of_wrapper.get() == &value);

  // 函数左值：ref/cref 包装函数类型。
  cxx14::reference_wrapper<int(int)> function_wrapper =
      cxx14::ref(functional_test::free_unary);
  int argument = 5;
  EXPECT_EQ(16, function_wrapper(argument));
}

// CONTRACT: functional:17
TEST(FunctionalReferenceWrapper, CallableWrappers)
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

  // 0~8 元可调用 wrapper：按 INVOKE 调用（实参为具名左值，§7-4）。
  EXPECT_EQ(7, cxx14::ref(nullary)());
  EXPECT_EQ(2, cxx14::ref(unary)(a1));
  EXPECT_EQ(12, cxx14::ref(binary)(a1, a2));
  EXPECT_EQ(3, cxx14::ref(ternary)(a1, a2, a3));
  EXPECT_EQ(4, cxx14::ref(quaternary)(a1, a2, a3, a4));
  EXPECT_EQ(5, cxx14::ref(quinary)(a1, a2, a3, a4, a5));
  EXPECT_EQ(6, cxx14::ref(senary)(a1, a2, a3, a4, a5, a6));
  EXPECT_EQ(7, cxx14::ref(septenary)(a1, a2, a3, a4, a5, a6, a7));
  EXPECT_EQ(8, cxx14::ref(octonary)(a1, a2, a3, a4, a5, a6, a7, a8));

  // const 可调用体经 cref 包装后仍可调用。
  const functional_test::Unary const_unary = functional_test::Unary();
  EXPECT_EQ(6, cxx14::cref(const_unary)(a5));

  // 无 result_type 的 wrapper 目标返回 void（弱结果边界），副作用可观察。
  int counter = 0;
  functional_test::NoResultIncrement increment;
  cxx14::ref(increment)(counter);
  EXPECT_EQ(1, counter);
  cxx14::cref(increment)(counter);
  EXPECT_EQ(2, counter);
}

// CONTRACT: functional:17
TEST(FunctionalReferenceWrapper, MemberDataPointerTargets)
{
  functional_test::Widget widget(5);
  const functional_test::Widget const_widget(6);
  volatile functional_test::Widget volatile_storage;
  volatile_storage.value = 7;
  functional_test::Widget cv_storage;
  cv_storage.value = 8;
  const volatile functional_test::Widget& cv_widget = cv_storage;

  int functional_test::Widget::*member = &functional_test::Widget::value;

  // PMD 目标：返回随对象 cv 合并的左值引用（A-R4-FUNCTIONAL-002）。
  cxx14::reference_wrapper<int functional_test::Widget::*> plain =
      cxx14::ref(member);
  int& plain_reference = plain(widget);
  plain_reference = 50;
  EXPECT_EQ(50, widget.value);

  const int& const_reference = plain(const_widget);
  EXPECT_EQ(6, const_reference);

  volatile int& volatile_reference = plain(volatile_storage);
  EXPECT_EQ(7, volatile_reference);

  const volatile int& cv_reference = plain(cv_widget);
  EXPECT_EQ(8, cv_reference);

  // 指向 volatile 对象的指针与 volatile 指针（顶层的 void/对象 cv 归一）。
  functional_test::Widget volatile_target;
  volatile_target.value = 60;
  volatile functional_test::Widget* pointer_to_volatile = &volatile_target;
  volatile int& pointer_to_volatile_reference = plain(pointer_to_volatile);
  EXPECT_EQ(60, pointer_to_volatile_reference);
  functional_test::Widget* volatile volatile_pointer = &widget;
  int& volatile_pointer_reference = plain(volatile_pointer);
  EXPECT_TRUE(&volatile_pointer_reference == &widget.value);

  // 成员数据指针指向 const 成员：无论对象是否 const，结果都是 const int&。
  functional_test::ConstData const_data(70);
  const int functional_test::ConstData::*const_member_pointer =
      &functional_test::ConstData::value;
  cxx14::reference_wrapper<const int functional_test::ConstData::*> const_member =
      cxx14::ref(const_member_pointer);
  const int& const_member_reference = const_member(const_data);
  EXPECT_EQ(70, const_member_reference);

  // 对象形态：指针 / reference_wrapper 对象（C++98 实参须为具名左值）。
  functional_test::Widget* widget_pointer = &widget;
  int& through_pointer = plain(widget_pointer);
  through_pointer = 51;
  EXPECT_EQ(51, widget.value);
  cxx14::reference_wrapper<functional_test::Widget> widget_wrapper =
      cxx14::ref(widget);
  int& through_wrapper = plain(widget_wrapper);
  through_wrapper = 52;
  EXPECT_EQ(52, widget.value);
}

// CONTRACT: functional:18
TEST(FunctionalReferenceWrapper, AddressOfWithOverloadedOperator)
{
  functional_test::OddAddress odd;
  odd.value = 1;

  // 对象重载 operator&：直接取地址得到 0；wrapper 必须绕过它取真实地址。
  EXPECT_TRUE(odd.operator&() == 0);

  cxx14::reference_wrapper<functional_test::OddAddress> wrapper(odd);
  EXPECT_TRUE(&wrapper.get().value == &odd.value);
  wrapper.get().value = 2;
  EXPECT_EQ(2, odd.value);

  // const 形态同样绕过重载 operator&。
  const functional_test::OddAddress const_odd = odd;
  cxx14::reference_wrapper<const functional_test::OddAddress> const_wrapper(
      const_odd);
  EXPECT_EQ(2, const_wrapper.get().value);
  EXPECT_TRUE(&const_wrapper.get().value == &const_odd.value);
}

// CONTRACT: functional:19
TEST(FunctionalReferenceWrapper, FunctionAndContainerInterop)
{
  // function 从 refwrap 构造：引用语义调用、target_type 报告 wrapper 类型。
  functional_test::Unary unary;
  cxx14::function<int(int)> callable = cxx14::ref(unary);
  int argument = 1;
  EXPECT_EQ(2, callable(argument));
  EXPECT_TRUE(callable.target_type() ==
              typeid(cxx14::reference_wrapper<functional_test::Unary>));
  EXPECT_TRUE(callable.target<
              cxx14::reference_wrapper<functional_test::Unary> >() != 0);

  // 容器元素引用语义：容器存放 wrapper，写容器元素即写原对象。
  int first = 10;
  int second = 20;
  cxx14::vector<cxx14::reference_wrapper<int> > values;
  values.push_back(cxx14::ref(first));
  values.push_back(cxx14::ref(second));
  EXPECT_EQ(2u, values.size());

  values[0].get() = 11;
  values[1].get() = 21;
  EXPECT_EQ(11, first);
  EXPECT_EQ(21, second);

  // 经容器的 wrapper 调用可调用体：同一引用对象。
  functional_test::Binary binary;
  cxx14::vector<cxx14::reference_wrapper<functional_test::Binary> > callables;
  callables.push_back(cxx14::ref(binary));
  int left = 3;
  int right = 4;
  EXPECT_EQ(34, callables[0](left, right));
}

// ---------------------------------------------------------------------------
// 1.0.8 B 收口 BUG-108-META-01（弱结果类型）：无 result_type 的类函数对象
// 经 reference_wrapper::operator() 调用时按契约返回 void（弱结果边界）——
// 调用真正执行、返回值丢弃。此前 invoke 模板体的 “return 非 void 调用” 在
// void 返回函数里是硬错误，refwrap 0~8 元全档随之编译失败。
// CONTRACT: functional:17
TEST(FunctionalReferenceWrapper, WeakResultVoidTargetOperatorCall)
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

  cxx14::reference_wrapper<functional_test::NoResultCounter0> w0(n0);
  cxx14::reference_wrapper<functional_test::NoResultCounter1> w1(n1);
  cxx14::reference_wrapper<functional_test::NoResultCounter2> w2(n2);
  cxx14::reference_wrapper<functional_test::NoResultCounter3> w3(n3);
  cxx14::reference_wrapper<functional_test::NoResultCounter4> w4(n4);
  cxx14::reference_wrapper<functional_test::NoResultCounter5> w5(n5);
  cxx14::reference_wrapper<functional_test::NoResultCounter6> w6(n6);
  cxx14::reference_wrapper<functional_test::NoResultCounter7> w7(n7);
  cxx14::reference_wrapper<functional_test::NoResultCounter8> w8(n8);

  w0();
  w1(a1);
  w2(a1, a2);
  w3(a1, a2, a3);
  w4(a1, a2, a3, a4);
  w5(a1, a2, a3, a4, a5);
  w6(a1, a2, a3, a4, a5, a6);
  w7(a1, a2, a3, a4, a5, a6, a7);
  w8(a1, a2, a3, a4, a5, a6, a7, a8);
  EXPECT_EQ(9, calls);
}
