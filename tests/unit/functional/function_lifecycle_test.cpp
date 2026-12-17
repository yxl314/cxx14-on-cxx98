// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// functional 单元测试：function 生命周期 / 目标管理（契约驱动，从
// docs/test-contract/functional.md 的 A/B 契约行出发）。
//
// 契约行：#32（bad_function_call）、#33（9 档 function 类）、#34（默认构造）、
//          #35（拷贝构造/拷贝赋值 + 强异常安全）、#36（tag 移动构造，B 类）、
//          #37（模板构造 + Lvalue-Callable）、#38（函数/成员指针构造）、
//          #39（reference_wrapper 构造）、#40（模板赋值，B 类）、
//          #41（tag 移动赋值，B 类）、#42（swap）、#43（operator bool，B 类）、
//          #48（result_type）、#55（空指针判空门禁）、#56（构造 SFINAE 约束）。
// 只使用公开接口：<cxx14/functional/functional.hpp>。
// 无平台/编译器分支：空态、目标类型、深浅拷贝与异常保证全部按公开可观察量断言。

#include <gtest/gtest.h>

#include <cxx14/functional/functional.hpp>

#include <exception>
#include <string>
#include <typeinfo>

#include "unit/functional/support_functional_fixtures.hpp"

// CONTRACT: functional:32
TEST(FunctionalFunction, EmptyCallThrowsBadFunctionCall)
{
  // 空 function 调用抛 bad_function_call（BUG-FUNCTIONAL-003 回归）。
  cxx14::function<int()> empty;
  EXPECT_THROW(empty(), cxx14::bad_function_call);

  // 可被 const bad_function_call& 捕获：基类 std::exception 且 what() 可读
  // （标准未规定文案，只断言非空/稳定）。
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
      EXPECT_TRUE(std::string(what).size() > 0u);
    }
  EXPECT_TRUE(caught_as_derived);

  // 可被 const std::exception& 捕获（§32 契约：派生自 std::exception）。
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

  // 非空 function 调用不抛。
  cxx14::function<int()> callable = functional_test::Nullary();
  EXPECT_EQ(7, callable());
}

// CONTRACT: functional:33
// CONTRACT: functional:48
TEST(FunctionalFunction, AritiesAndResultTypeAlias)
{
  // 0~8 元共 9 档偏特化均可实例化；result_type 别名 = _Res。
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

  // 9 档均为空态可默认构造（不依赖 result_type 之外的可调用体）。
  EXPECT_FALSE(arity0);
  EXPECT_FALSE(arity8);

  // 8 元档真实调用一次（定长调用矩阵上界）。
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

// CONTRACT: functional:34
TEST(FunctionalFunction, DefaultConstructionIsEmpty)
{
  cxx14::function<int(int)> empty;

  EXPECT_FALSE(empty);
  EXPECT_TRUE(empty.target_type() == typeid(void));
  EXPECT_TRUE(empty.target<functional_test::Unary>() == 0);
  EXPECT_THROW(empty(1), cxx14::bad_function_call);

  // 空 function 可被销毁/交换/赋值复制，保持空态。
  cxx14::function<int(int)> copy(empty);
  EXPECT_FALSE(copy);
  cxx14::function<int(int)> assigned;
  assigned = empty;
  EXPECT_FALSE(assigned);
}

// CONTRACT: functional:35
TEST(FunctionalFunction, CopyConstructionAndAssignmentAreDeep)
{
  // 无 SBO 契约：每个 function 目标独立堆分配，深拷贝后 target 指针不同。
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

  // 拷贝赋值：先拷贝临时再 swap（强异常安全），右值目标独立。
  cxx14::function<int()> assigned = functional_test::CopyCounting(9);
  assigned = original;
  EXPECT_EQ(5, assigned());
  EXPECT_TRUE(assigned.target<functional_test::CopyCounting>() !=
              original.target<functional_test::CopyCounting>());

  // 自赋值保持可调用。
  cxx14::function<int()> &self = copy;
  copy = self;
  EXPECT_EQ(5, copy());

  // 空拷贝空。
  cxx14::function<int()> empty;
  cxx14::function<int()> empty_copy(empty);
  EXPECT_FALSE(empty_copy);
}

// CONTRACT: functional:35
TEST(FunctionalFunction, CopyThrowingTargetPropagates)
{
  functional_test::ThrowingCopy::armed() = false;
  cxx14::function<int()> source = functional_test::ThrowingCopy(5);
  functional_test::ThrowingCopy::armed() = true;

  // 拷贝构造：目标拷贝异常按契约传播。
  EXPECT_THROW(cxx14::function<int()> throwing_copy(source),
               functional_test::test_exception);

  // 拷贝赋值：异常传播且目标保持原值（强异常安全）。
  cxx14::function<int()> target = functional_test::CopyCounting(11);
  EXPECT_THROW(target = source, functional_test::test_exception);
  EXPECT_EQ(11, target());
  EXPECT_TRUE(target.target<functional_test::CopyCounting>() != 0);

  functional_test::ThrowingCopy::armed() = false;
  EXPECT_EQ(5, source());
}

// CONTRACT: functional:36
TEST(FunctionalFunction, TagMoveConstruction)
{
  cxx14::function<int()> source = functional_test::CopyCounting(7);
  EXPECT_TRUE(source);

  // C++98 载体移动：cxx14::move(f) → tag<function>；移动后源为空（B 类契约）。
  cxx14::function<int()> moved(cxx14::move(source));
  EXPECT_TRUE(moved);
  EXPECT_FALSE(source);
  EXPECT_EQ(7, moved());
  EXPECT_TRUE(source.target_type() == typeid(void));
  EXPECT_TRUE(moved.target<functional_test::CopyCounting>() != 0);
}

// CONTRACT: functional:37
TEST(FunctionalFunction, ConstructFromFunctorAndCall)
{
  // 保存可调用体副本；调用转发到副本。
  functional_test::CopyCounting functor(5);
  cxx14::function<int()> callable(functor);
  EXPECT_TRUE(callable);
  EXPECT_EQ(5, callable());
  functor.value = 9;
  EXPECT_EQ(5, callable());

  // 模板构造也接受成员函数指针（由调用形态决定）。
  functional_test::Widget widget(3);
  cxx14::function<int(functional_test::Widget&, int)> member(
      &functional_test::Widget::add);
  int argument = 4;
  EXPECT_EQ(7, member(widget, argument));

  // 函数左值按 std 语义 decay 为函数指针（A-R4-FUNCTIONAL-001）。
  cxx14::function<int(int)> from_function_lvalue(functional_test::free_unary);
  int input = 1;
  EXPECT_EQ(12, from_function_lvalue(input));

  // 返回类型转换：int→long 提升、int→void 丢弃。
  cxx14::function<long(int)> widened(functional_test::free_unary);
  EXPECT_EQ(12, widened(input));
  cxx14::function<void(int)> discarded(&functional_test::free_unary);
  discarded(input);   // 返回值丢弃，调用合法

  // 成员数据指针作为可调用体（INVOKE 语义，返回 R&）。
  cxx14::function<int&(functional_test::Widget&)> data(
      &functional_test::Widget::value);
  int& reference = data(widget);
  reference = 21;
  EXPECT_EQ(21, widget.value);
}

// CONTRACT: functional:38
TEST(FunctionalFunction, ConstructFromFunctionAndMemberPointers)
{
  // 0 元专用函数指针构造。
  int (*nullary_pointer)() = &functional_test::free_nullary;
  cxx14::function<int()> nullary(nullary_pointer);
  EXPECT_TRUE(nullary);
  EXPECT_EQ(11, nullary());
  EXPECT_TRUE(nullary.target_type() ==
              typeid(int (*)()));

  // 通用函数指针构造 + target 查询。
  int (*unary_pointer)(int) = &functional_test::free_unary;
  cxx14::function<int(int)> unary(unary_pointer);
  int argument = 2;
  EXPECT_EQ(13, unary(argument));
  EXPECT_TRUE(unary.target_type() == typeid(int (*)(int)));
  EXPECT_TRUE(unary.target<int (*)(int)>() != 0);
  EXPECT_TRUE(*unary.target<int (*)(int)>() == &functional_test::free_unary);

  // 成员函数指针构造（经 handler 族 INVOKE 调用）。
  functional_test::Widget widget(4);
  cxx14::function<int(functional_test::Widget&, int)> member_function(
      &functional_test::Widget::add);
  int increment = 6;
  EXPECT_EQ(10, member_function(widget, increment));
  EXPECT_TRUE(member_function.target_type() ==
              typeid(int (functional_test::Widget::*)(int)));
  EXPECT_TRUE(member_function.target<
              int (functional_test::Widget::*)(int)>() != 0);

  // 成员数据指针构造：target_type 报告成员指针类型。
  cxx14::function<int&(functional_test::Widget&)> member_data(
      &functional_test::Widget::value);
  int& data_reference = member_data(widget);
  data_reference = 31;
  EXPECT_EQ(31, widget.value);
  EXPECT_TRUE(member_data.target_type() ==
              typeid(int functional_test::Widget::*));
}

// CONTRACT: functional:39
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

  // 引用语义：原对象状态变化对 function 调用可见。
  functor.value = 9;
  EXPECT_EQ(9, callable());
}

// CONTRACT: functional:40
TEST(FunctionalFunction, TemplateAssignment)
{
  cxx14::function<int()> callable = functional_test::CopyCounting(5);
  EXPECT_EQ(5, callable());

  // 模板赋值：临时构造 + swap（旧目标被替换）。
  callable = functional_test::CopyCounting(9);
  EXPECT_EQ(9, callable());

  // 函数指针赋值。
  cxx14::function<int(int)> unary = functional_test::Unary();
  int argument = 1;
  EXPECT_EQ(2, unary(argument));
  unary = &functional_test::free_unary;
  EXPECT_EQ(12, unary(argument));
  EXPECT_TRUE(unary.target_type() == typeid(int (*)(int)));
}

// CONTRACT: functional:41
TEST(FunctionalFunction, TagMoveAssignment)
{
  cxx14::function<int()> source = functional_test::CopyCounting(7);
  cxx14::function<int()> target = functional_test::CopyCounting(3);
  EXPECT_EQ(3, target());

  // tag 移动赋值：源变空，目标获得存储（B 类契约）。
  target = cxx14::move(source);
  EXPECT_EQ(7, target());
  EXPECT_FALSE(source);
  EXPECT_TRUE(source.target_type() == typeid(void));
}

// CONTRACT: functional:42
TEST(FunctionalFunction, Swap)
{
  cxx14::function<int(int)> left = functional_test::Unary();
  cxx14::function<int(int)> right = &functional_test::free_unary;
  int argument = 1;

  EXPECT_EQ(2, left(argument));
  EXPECT_EQ(12, right(argument));

  // 成员 swap：目标与 invoker/manager 交换。
  left.swap(right);
  EXPECT_EQ(12, left(argument));
  EXPECT_EQ(2, right(argument));

  // 非成员 swap 委托成员 swap。
  cxx14::swap(left, right);
  EXPECT_EQ(2, left(argument));
  EXPECT_EQ(12, right(argument));

  // 空/非空交换：空态标志随目标转移。
  cxx14::function<int(int)> empty;
  cxx14::swap(left, empty);
  EXPECT_FALSE(left);
  EXPECT_TRUE(empty);
  EXPECT_EQ(2, empty(argument));
}

// CONTRACT: functional:43
TEST(FunctionalFunction, BoolConversion)
{
  cxx14::function<int()> empty;
  cxx14::function<int()> callable = functional_test::Nullary();

  // 空为 false、非空为 true；!f 判空。
  EXPECT_FALSE(static_cast<bool>(empty));
  EXPECT_TRUE(static_cast<bool>(callable));
  EXPECT_TRUE(!empty);
  EXPECT_FALSE(!callable);

  // B 类边界：C++98 无 explicit operator bool，f == 0 经隐式 bool 转换可编译
  // 且语义正确（空 == 0 为 true；判空推荐 !f）。
  EXPECT_TRUE(empty == 0);
  EXPECT_FALSE(callable == 0);
}

// CONTRACT: functional:55
TEST(FunctionalFunction, NullFunctionPointerGivesEmpty)
{
  // 0~8 元 9 档空函数指针构造 → 空 function，调用抛 bad_function_call。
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

  // 空成员指针同样得到空 function（判空门禁覆盖成员指针形态）。
  int (functional_test::Widget::*null_member_function)() = 0;
  cxx14::function<int(functional_test::Widget&)> member(
      null_member_function);
  EXPECT_FALSE(member);
  EXPECT_TRUE(member.target_type() == typeid(void));

  int functional_test::Widget::*null_member_data = 0;
  cxx14::function<int&(functional_test::Widget&)> data(null_member_data);
  EXPECT_FALSE(data);
}

// CONTRACT: functional:56
TEST(FunctionalFunction, ConstructorSfinaeConstraint)
{
  // 不可调用体在重载决议阶段被拒绝（TB-FUNCTIONAL-01 已修复）。
  EXPECT_FALSE((cxx14::is_constructible<
                cxx14::function<int(int)>, int>::value));
  EXPECT_FALSE((cxx14::is_constructible<
                cxx14::function<int(int)>,
                functional_test::Binary>::value));   // 二元体非一元可调用

  // 可调用体 / 兼容函数指针可构造。
  EXPECT_TRUE((cxx14::is_constructible<
               cxx14::function<int(int)>,
               functional_test::Unary>::value));
  EXPECT_TRUE((cxx14::is_constructible<
               cxx14::function<int(int)>,
               int (*)(int)>::value));

  // 返回类型不兼容：void 调用结果不能转 int；int→void 丢弃则允许。
  EXPECT_FALSE((cxx14::is_constructible<
                cxx14::function<int(int)>,
                void (*)(int)>::value));
  EXPECT_TRUE((cxx14::is_constructible<
               cxx14::function<void(int)>,
               int (*)(int)>::value));

  // 成员指针无对象形态被拒绝；对象形态可构造（A-004 修复的 is_constructible
  // 矩阵 0/0/1/1 与 std 一致）。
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

// CONTRACT: functional:33
// CONTRACT: functional:38
// CONTRACT: functional:44
// CONTRACT: functional:46
// CONTRACT: functional:47
// CONTRACT: functional:55
// 9 档偏特化逐一走完整的“构造/拷贝/调用/目标查询/空态/空指针门禁”生命周期矩阵：
// 每档独立的定长成员函数体（C++98 无共享基类模板实现）都必须被真实实例化。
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

  // ---- 0 元 ----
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

  // ---- 1 元 ----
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

  // ---- 2 元 ----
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

  // ---- 3 元 ----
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

  // ---- 4 元 ----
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

  // ---- 5 元 ----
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

  // ---- 6 元 ----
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

  // ---- 7 元 ----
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

  // ---- 8 元 ----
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

// CONTRACT: functional:35
// CONTRACT: functional:38
// CONTRACT: functional:46
// CONTRACT: functional:47
// 空 function 拷贝（clone 不加锁路径）与 const target 查询的 9 档矩阵。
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

// CONTRACT: functional:38
// 成员函数指针作为 function 目标的 3~8 元 handler 族（对象 + 2~7 实参）。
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

// CONTRACT: functional:47
// 空 function 的 const target 查询：9 档逐档走 `_M_empty()` 短路臂。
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
