// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// variadic 单元测试（四）：实参转发类别（值 / 引用 / 函数 / 数组 / volatile /
// 成员指针）。
//
// 契约来源：docs/test-contract/variadic.md 的 A/B 行（#21~#26）。
// 转发类别由“目标构造函数形参”与“类型表元素”共同固定：C++98 无转发引用，
// 值元素按 const A&、引用元素按 A&、数组/函数/成员指针各按其引用族转发。
// 契约标记格式（一行一个）：// CONTRACT: variadic:<契约行号>

#include <gtest/gtest.h>

#include <cxx14/variadic/variadic.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include "unit/variadic/support_variadic_targets.hpp"

// CONTRACT: variadic:21
// 值元素：typelist<A> → const A&；目标按值形参时恰好一次拷贝（无额外拷贝）
TEST(VariadicForward, ValueConstRef)
{
  // 1 元：形参 const A& 绑定原对象（不拷贝），目标按值接收时恰好一次拷贝。
  vtest::CopyCounter source(42);
  vtest::reset_copy_ctor_count();
  typedef cxx14::typelist<vtest::CopyCounter> copy_list1;
  vtest::CopySink1* p =
    cxx14::variadic::construct<vtest::CopySink1, copy_list1>::apply(source);
  EXPECT_EQ(1, vtest::copy_ctor_count());
  EXPECT_EQ(1, p->copies);
  EXPECT_EQ(42, p->value);
  delete p;

  // 2 元：每个值实参各一次拷贝。
  vtest::CopyCounter first(1);
  vtest::CopyCounter second(2);
  vtest::reset_copy_ctor_count();
  typedef cxx14::typelist<vtest::CopyCounter, cxx14::typelist<vtest::CopyCounter> >
    copy_list2;
  vtest::CopySink2* q =
    cxx14::variadic::construct<vtest::CopySink2, copy_list2>::apply(first, second);
  EXPECT_EQ(2, vtest::copy_ctor_count());
  EXPECT_EQ(2, q->copies);
  delete q;

  // 1.1.2（ref 轮）：值元素按「转发折叠近似」接收 —— 非 const 左值实参走
  // 左值族（A&），目标同时有 int& / const int& 两个构造函数时选中 int&
  // （C++14 `new T(lvalue)` 的语义）；右值/const 左值仍走 const A& 族。
  int value = 5;
  typedef cxx14::typelist<int> int_list1;
  vtest::ConstPicky* r =
    cxx14::variadic::construct<vtest::ConstPicky, int_list1>::apply(value);
  EXPECT_FALSE(r->bound_to_const_reference);
  EXPECT_EQ(5, value); // 目标仅记录绑定类别，不修改实参
  delete r;

  vtest::ConstPicky* rvalue_binding =
    cxx14::variadic::construct<vtest::ConstPicky, int_list1>::apply(5);
  EXPECT_TRUE(rvalue_binding->bound_to_const_reference);
  delete rvalue_binding;

  const int const_value = 6;
  vtest::ConstPicky* const_binding =
    cxx14::variadic::construct<vtest::ConstPicky, int_list1>::apply(
        const_value);
  EXPECT_TRUE(const_binding->bound_to_const_reference);
  delete const_binding;
}

// CONTRACT: variadic:22
// 引用元素：typelist<A&> → A&；绑定原对象、写穿可见
TEST(VariadicForward, ReferenceElement)
{
  int value = 10;
  typedef cxx14::typelist<int&> int_ref_list;
  vtest::RefTarget* p =
    cxx14::variadic::construct<vtest::RefTarget, int_ref_list>::apply(value);
  EXPECT_EQ(&value, p->pointer);
  EXPECT_EQ(11, value); // 构造函数内写穿原对象
  *p->pointer = 99;
  EXPECT_EQ(99, value); // 调用点之后写穿仍可见
  delete p;

  // paramN 必须是 A&（避免 C++98 非法的“引用的引用”）。
  typedef cxx14::variadic::construct<vtest::RefTarget, int_ref_list> ref_construct;
  EXPECT_TRUE((cxx14::is_same<ref_construct::param1, int&>::value));
}

// CONTRACT: variadic:23
// 函数类型元素：typelist<R(A1..)> → R(&)(A1..)，绑定函数左值不衰变；0~8 形参矩阵
TEST(VariadicForward, FunctionElementMatrix)
{
  typedef cxx14::typelist<int()> fn_list0;
  typedef cxx14::typelist<int(int)> fn_list1;
  typedef cxx14::typelist<int(int, int)> fn_list2;
  typedef cxx14::typelist<int(int, int, int)> fn_list3;
  typedef cxx14::typelist<int(int, int, int, int)> fn_list4;
  typedef cxx14::typelist<int(int, int, int, int, int)> fn_list5;
  typedef cxx14::typelist<int(int, int, int, int, int, int)> fn_list6;
  typedef cxx14::typelist<int(int, int, int, int, int, int, int)> fn_list7;
  typedef cxx14::typelist<int(int, int, int, int, int, int, int, int)> fn_list8;

  vtest::FnCall* c0 = cxx14::variadic::construct<vtest::FnCall, fn_list0>::apply(vtest::fn0);
  EXPECT_EQ(100, c0->result);
  delete c0;

  vtest::FnCall* c1 = cxx14::variadic::construct<vtest::FnCall, fn_list1>::apply(vtest::fn1);
  EXPECT_EQ(101, c1->result);
  delete c1;

  vtest::FnCall* c2 = cxx14::variadic::construct<vtest::FnCall, fn_list2>::apply(vtest::fn2);
  EXPECT_EQ(103, c2->result);
  delete c2;

  vtest::FnCall* c3 = cxx14::variadic::construct<vtest::FnCall, fn_list3>::apply(vtest::fn3);
  EXPECT_EQ(106, c3->result);
  delete c3;

  vtest::FnCall* c4 = cxx14::variadic::construct<vtest::FnCall, fn_list4>::apply(vtest::fn4);
  EXPECT_EQ(110, c4->result);
  delete c4;

  vtest::FnCall* c5 = cxx14::variadic::construct<vtest::FnCall, fn_list5>::apply(vtest::fn5);
  EXPECT_EQ(115, c5->result);
  delete c5;

  vtest::FnCall* c6 = cxx14::variadic::construct<vtest::FnCall, fn_list6>::apply(vtest::fn6);
  EXPECT_EQ(121, c6->result);
  delete c6;

  vtest::FnCall* c7 = cxx14::variadic::construct<vtest::FnCall, fn_list7>::apply(vtest::fn7);
  EXPECT_EQ(128, c7->result);
  delete c7;

  vtest::FnCall* c8 = cxx14::variadic::construct<vtest::FnCall, fn_list8>::apply(vtest::fn8);
  EXPECT_EQ(136, c8->result);
  delete c8;

  // paramN 是函数左值引用：R(&)(A1..)。
  typedef cxx14::variadic::construct<vtest::FnCall, fn_list2> fn_construct;
  EXPECT_TRUE((cxx14::is_same<fn_construct::param1, int (&)(int, int)>::value));
}

// CONTRACT: variadic:24
// 数组元素：typelist<A[N]> → const A(&)[N]；绑定原数组，不衰变/不拷贝
TEST(VariadicForward, ArrayElement)
{
  int array[4] = {1, 2, 3, 4};
  typedef cxx14::typelist<int[4]> array_list;
  vtest::ArrayTarget* p =
    cxx14::variadic::construct<vtest::ArrayTarget, array_list>::apply(array);
  EXPECT_EQ(&array[0], p->first); // 绑定原数组首元素，不是拷贝
  EXPECT_EQ(10, p->sum);
  delete p;

  // 原地修改原数组后，不在对象里留副本：重建一次观察新值。
  array[0] = 7;
  vtest::ArrayTarget* q =
    cxx14::variadic::construct<vtest::ArrayTarget, array_list>::apply(array);
  EXPECT_EQ(&array[0], q->first);
  EXPECT_EQ(16, q->sum);
  delete q;

  // paramN 是 const A(&)[N]（不衰变为指针）。
  typedef cxx14::variadic::construct<vtest::ArrayTarget, array_list> array_construct;
  EXPECT_TRUE((cxx14::is_same<array_construct::param1, const int (&)[4]>::value));
}

// CONTRACT: variadic:25
// CONTRACT: variadic:26
// volatile 元素 → const volatile A&；成员指针元素 → 成员指针的 const 引用
TEST(VariadicForward, VolatileAndMemberPointer)
{
  volatile int volatile_value = 7;
  typedef cxx14::typelist<volatile int> volatile_list;
  vtest::VolatileTarget* v =
    cxx14::variadic::construct<vtest::VolatileTarget, volatile_list>::apply(
      volatile_value);
  EXPECT_EQ(7, v->read_value);
  delete v;

  typedef cxx14::variadic::construct<vtest::VolatileTarget, volatile_list>
    volatile_construct;
  EXPECT_TRUE((cxx14::is_same<volatile_construct::param1,
                              const volatile int&>::value));

  // 成员指针：绑定成员指针常量并按 const 引用转发。
  vtest::MemberHolder holder;
  holder.member = 33;
  typedef cxx14::typelist<int vtest::MemberHolder::*> member_pointer_list;
  vtest::MemberPointerTarget* m =
    cxx14::variadic::construct<vtest::MemberPointerTarget,
                               member_pointer_list>::apply(&vtest::MemberHolder::member);
  EXPECT_EQ(33, holder.*(m->pointer));
  delete m;

  typedef cxx14::variadic::construct<vtest::MemberPointerTarget,
                                     member_pointer_list>
    member_pointer_construct;
  EXPECT_TRUE((cxx14::is_same<member_pointer_construct::param1,
                              int vtest::MemberHolder::* const&>::value));
}
