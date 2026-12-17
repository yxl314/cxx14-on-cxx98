// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// functional 单元测试：bind / _Bind / _Bind_result / 占位符（契约驱动，从
// docs/test-contract/functional.md 的 A/B 契约行出发）。
//
// 契约行：#24（placeholders _1.._29）、#25（is_placeholder）、
//          #26（is_bind_expression）、#27（is_reference_wrapper）、
//          #28（bind 0~8 个绑定实参 + tag 移动形参族）、
//          #29（bind<R> 显式结果类型，B 类 TR1 扩展）、
//          #30（const operator() 0~8 元）、#31（成员指针自动包装）。
// 只使用公开接口：<cxx14/functional/functional.hpp>。
// 无平台/编译器分支：绑定实参均为具名左值（§2 差异 #4/#11 的 C++98 口径）。

#include <gtest/gtest.h>

#include <cxx14/functional/functional.hpp>

#include <string>

#include "unit/functional/support_functional_fixtures.hpp"

// CONTRACT: functional:24
TEST(FunctionalBind, PlaceholdersAndArity)
{
  // _1.._29 全部存在（公开常量对象）；引用即占用，值语义为占位符类型。
  (void)cxx14::placeholders::_1;
  (void)cxx14::placeholders::_2;
  (void)cxx14::placeholders::_3;
  (void)cxx14::placeholders::_4;
  (void)cxx14::placeholders::_5;
  (void)cxx14::placeholders::_6;
  (void)cxx14::placeholders::_7;
  (void)cxx14::placeholders::_8;
  (void)cxx14::placeholders::_9;
  (void)cxx14::placeholders::_10;
  (void)cxx14::placeholders::_11;
  (void)cxx14::placeholders::_12;
  (void)cxx14::placeholders::_13;
  (void)cxx14::placeholders::_14;
  (void)cxx14::placeholders::_15;
  (void)cxx14::placeholders::_16;
  (void)cxx14::placeholders::_17;
  (void)cxx14::placeholders::_18;
  (void)cxx14::placeholders::_19;
  (void)cxx14::placeholders::_20;
  (void)cxx14::placeholders::_21;
  (void)cxx14::placeholders::_22;
  (void)cxx14::placeholders::_23;
  (void)cxx14::placeholders::_24;
  (void)cxx14::placeholders::_25;
  (void)cxx14::placeholders::_26;
  (void)cxx14::placeholders::_27;
  (void)cxx14::placeholders::_28;
  (void)cxx14::placeholders::_29;

  // 占位符实参映射：_N 取第 N 个调用实参（重排、重复皆可观察）。
  int a1 = 10;
  int a2 = 20;
  EXPECT_EQ(20, cxx14::bind(&functional_test::free_sum1,
                            cxx14::placeholders::_2)(a1, a2));
  EXPECT_EQ(30, cxx14::bind(&functional_test::free_sum2,
                            cxx14::placeholders::_2,
                            cxx14::placeholders::_1)(a1, a2));
  EXPECT_EQ(20, cxx14::bind(&functional_test::free_sum2,
                            cxx14::placeholders::_1,
                            cxx14::placeholders::_1)(a1, a2));

  // 高编号占位符仅 trait 可判（§8-7：bind 绑定实参上限 8）。
  EXPECT_EQ(9, cxx14::is_placeholder<
               const cxx14::_Placeholder<9> >::value);
  EXPECT_EQ(29, cxx14::is_placeholder<
                const cxx14::_Placeholder<29> >::value);
}

// CONTRACT: functional:25
TEST(FunctionalBind, IsPlaceholderTrait)
{
  // 占位符类型及其 cv：值为 N；其他类型为 0。
  EXPECT_EQ(1, cxx14::is_placeholder<cxx14::_Placeholder<1> >::value);
  EXPECT_EQ(3, cxx14::is_placeholder<cxx14::_Placeholder<3> >::value);
  EXPECT_EQ(7, cxx14::is_placeholder<
               const cxx14::_Placeholder<7> >::value);
  EXPECT_EQ(29, cxx14::is_placeholder<
                const cxx14::_Placeholder<29> >::value);
  EXPECT_EQ(0, cxx14::is_placeholder<int>::value);
  EXPECT_EQ(0, cxx14::is_placeholder<
               cxx14::reference_wrapper<int> >::value);
}

// CONTRACT: functional:26
TEST(FunctionalBind, IsBindExpressionTrait)
{
  typedef cxx14::_Bind<int (*)(int)> plain_bind_type;
  typedef cxx14::_Bind_result<int, int (*)(int)> explicit_bind_type;

  EXPECT_TRUE((cxx14::is_bind_expression<plain_bind_type>::value));
  EXPECT_TRUE((cxx14::is_bind_expression<
               const plain_bind_type>::value));
  EXPECT_TRUE((cxx14::is_bind_expression<explicit_bind_type>::value));
  EXPECT_FALSE((cxx14::is_bind_expression<int>::value));
  EXPECT_FALSE((cxx14::is_bind_expression<
                functional_test::Unary>::value));

  // 运行期同实体：bind 的结果类型就是上面被判为 bind 表达式的类型。
  int a1 = 1;
  int a2 = 2;
  EXPECT_EQ(3, cxx14::bind(&functional_test::free_sum2,
                           cxx14::placeholders::_1,
                           cxx14::placeholders::_2)(a1, a2));
}

// CONTRACT: functional:27
TEST(FunctionalBind, IsReferenceWrapperTrait)
{
  EXPECT_TRUE((cxx14::is_reference_wrapper<
               cxx14::reference_wrapper<int> >::value));
  EXPECT_TRUE((cxx14::is_reference_wrapper<
               cxx14::reference_wrapper<
                   functional_test::Widget> >::value));
  EXPECT_FALSE((cxx14::is_reference_wrapper<int>::value));
  EXPECT_FALSE((cxx14::is_reference_wrapper<int&>::value));

  // 对应运行期语义：ref 绑定实参保持引用（见 BoundArgumentDecay）。
  int value = 3;
  cxx14::reference_wrapper<int> wrapper = cxx14::ref(value);
  EXPECT_TRUE((cxx14::is_reference_wrapper<
               cxx14::reference_wrapper<int> >::value));
  EXPECT_EQ(3, wrapper.get());
}

// CONTRACT: functional:28
TEST(FunctionalBind, BasicFormsAndArity)
{
  // 0 个绑定实参。
  EXPECT_EQ(11, cxx14::bind(&functional_test::free_nullary)());

  // 1~8 个绑定实参（全部按值绑定）。
  EXPECT_EQ(1, cxx14::bind(&functional_test::free_sum1, 1)());
  EXPECT_EQ(3, cxx14::bind(&functional_test::free_sum2, 1, 2)());
  EXPECT_EQ(6, cxx14::bind(&functional_test::free_sum3, 1, 2, 3)());
  EXPECT_EQ(10, cxx14::bind(&functional_test::free_sum4, 1, 2, 3, 4)());
  EXPECT_EQ(15, cxx14::bind(&functional_test::free_sum5, 1, 2, 3, 4, 5)());
  EXPECT_EQ(21, cxx14::bind(&functional_test::free_sum6,
                            1, 2, 3, 4, 5, 6)());
  EXPECT_EQ(28, cxx14::bind(&functional_test::free_sum7,
                            1, 2, 3, 4, 5, 6, 7)());
  EXPECT_EQ(36, cxx14::bind(&functional_test::free_sum8,
                            1, 2, 3, 4, 5, 6, 7, 8)());

  // 0~8 元占位符混合形态（绑定实参 + 调用实参 eva 顺序按成员指针签名）。
  int a1 = 1;
  int a2 = 2;
  int a3 = 3;
  int a4 = 4;
  int a5 = 5;
  int a6 = 6;
  int a7 = 7;
  int a8 = 8;

  EXPECT_EQ(2, cxx14::bind(&functional_test::free_sum1,
                           cxx14::placeholders::_1)(a2));
  EXPECT_EQ(5, cxx14::bind(&functional_test::free_sum2,
                           cxx14::placeholders::_1, a3)(a2));
  EXPECT_EQ(36, cxx14::bind(&functional_test::free_sum8,
                            cxx14::placeholders::_1,
                            cxx14::placeholders::_2,
                            cxx14::placeholders::_3,
                            cxx14::placeholders::_4,
                            cxx14::placeholders::_5,
                            cxx14::placeholders::_6,
                            cxx14::placeholders::_7,
                            cxx14::placeholders::_8)(
                    a1, a2, a3, a4, a5, a6, a7, a8));

  // 嵌套 binder：内层结果作为外层绑定实参求值。
  EXPECT_EQ(14, cxx14::bind(&functional_test::free_sum2,
                            cxx14::bind(&functional_test::free_unary,
                                        cxx14::placeholders::_1),
                            cxx14::placeholders::_2)(a1, a2));

  // 绑定到成员函数：成员指针自动包装（_Maybe_wrap_member_pointer）。
  functional_test::Widget widget(5);
  EXPECT_EQ(8, cxx14::bind(&functional_test::Widget::add,
                           &widget, 3)());
  EXPECT_EQ(8, widget.value);
  EXPECT_EQ(9, cxx14::bind(&functional_test::Widget::add_const,
                           cxx14::cref(widget), 1)());

  // 成员数据指针：bind(&C::m, _1)(obj) 返回 R&（BUG-FUNCTIONAL-009 回归）。
  int& member_reference = cxx14::bind(&functional_test::Widget::value,
                                      cxx14::placeholders::_1)(widget);
  member_reference = 9;
  EXPECT_EQ(9, widget.value);
  int& member_reference_from_pointer = cxx14::bind(
      &functional_test::Widget::value, &widget)();
  member_reference_from_pointer = 10;
  EXPECT_EQ(10, widget.value);
}

// CONTRACT: functional:28
TEST(FunctionalBind, BoundArgumentDecayAndReference)
{
  // 绑定实参按值 decay 保存：绑定后修改源对象不影响已持有的 binder。
  functional_test::CopyCounting counted(5);
  cxx14::function<int()> by_value =
      cxx14::bind(&functional_test::free_copy_value, counted);
  counted.value = 9;
  EXPECT_EQ(5, by_value());

  // ref 绑定实参保持引用：源对象变化对后续调用可见。
  int referenced = 7;
  cxx14::function<int()> by_reference =
      cxx14::bind(&functional_test::free_sum1,
                  cxx14::ref(referenced));
  EXPECT_EQ(7, by_reference());
  referenced = 8;
  EXPECT_EQ(8, by_reference());

  // 字符串字面量 decay 为 const char*（BUG-FUNCTIONAL-008 回归）。
  EXPECT_EQ(4, cxx14::bind(&functional_test::free_string_length, "abcd")());
  EXPECT_EQ(4, cxx14::bind(&functional_test::free_string_length,
                           std::string("wxyz"))());
}

// CONTRACT: functional:28
TEST(FunctionalBind, TagMoveFamily)
{
  // move-only 可调用体：tag 形参族（bind(cxx14::move(f), ...)）就地移动存储，
  // 返回 rvalue<_Bind> 载体，调用点 direct-init 消费（§2 差异 #12）。
  functional_test::MoveOnlyFunctor zero_functor(6);
  cxx14::_Bind<functional_test::MoveOnlyFunctor()> zero_binder(
      cxx14::bind(cxx14::move(zero_functor)));
  EXPECT_EQ(6, zero_binder());
  EXPECT_EQ(-1, zero_functor.weight);   // 源被搬空

  functional_test::MoveOnlyFunctor unary_functor(10);
  cxx14::_Bind<functional_test::MoveOnlyFunctor(cxx14::_Placeholder<1>)> unary_binder(
      cxx14::bind(cxx14::move(unary_functor), cxx14::placeholders::_1));
  int a1 = 5;
  EXPECT_EQ(15, unary_binder(a1));
  EXPECT_EQ(-1, unary_functor.weight);

  // 纯拷贝可调用体走 tag 形参时退化为拷贝：源对象不变。
  functional_test::CopyCounting copyable(7);
  cxx14::_Bind<functional_test::CopyCounting(cxx14::_Placeholder<1>)>
      copyable_binder(cxx14::bind(cxx14::move(copyable),
                                  cxx14::placeholders::_1));
  EXPECT_EQ(7, copyable.value);
  EXPECT_EQ(12, copyable_binder(a1));
}

// CONTRACT: functional:29
TEST(FunctionalBind, ExplicitResultType)
{
  // bind<R> 0~8 元：调用结果按 R 存储。
  EXPECT_EQ(3, cxx14::bind<int>(&functional_test::free_sum2, 1, 2)());
  EXPECT_EQ(6, cxx14::bind<long>(&functional_test::free_sum3, 1, 2, 3)());
  EXPECT_EQ(36, cxx14::bind<int>(&functional_test::free_sum8,
                                 1, 2, 3, 4, 5, 6, 7, 8)());

  int a1 = 40;
  int a2 = 2;
  long widened = cxx14::bind<long>(&functional_test::free_sum2,
                                   cxx14::placeholders::_1,
                                   cxx14::placeholders::_2)(a1, a2);
  EXPECT_EQ(42, widened);

  // bind<R> 4~7 元档（0~8 元全覆盖的中间档）。
  EXPECT_EQ(10, cxx14::bind<int>(&functional_test::free_sum4, 1, 2, 3, 4)());
  EXPECT_EQ(15, cxx14::bind<long>(&functional_test::free_sum5,
                                  1, 2, 3, 4, 5)());
  EXPECT_EQ(21, cxx14::bind<int>(&functional_test::free_sum6,
                                 1, 2, 3, 4, 5, 6)());
  EXPECT_EQ(28, cxx14::bind<int>(&functional_test::free_sum7,
                                 1, 2, 3, 4, 5, 6, 7)());

  // R = void：调用表达式合法、返回值丢弃（对齐 libstdc++ __invoke_r<void>）。
  cxx14::bind<void>(&functional_test::free_sum2, 1, 2)();
  cxx14::bind<void>(&functional_test::free_sum1, 3)();
  cxx14::bind<void>(&functional_test::free_sum8, 1, 2, 3, 4, 5, 6, 7, 8)();

  // B 类边界：本实现的 _Bind_result 只提供非 const operator()（契约 #29/#30
  // 写「const operator() 同基类」；实测无 const 重载，见交付报告「差异」）。
  // 因此 bind<R> 结果按非 const 对象调用，由上方用例覆盖。
}

// CONTRACT: functional:30
TEST(FunctionalBind, ConstCallOperator)
{
  int a1 = 1;
  int a2 = 2;
  int a3 = 3;
  int a4 = 4;
  int a5 = 5;
  int a6 = 6;
  int a7 = 7;
  int a8 = 8;

  // 0~8 元 const operator()：绑定对象按 const 引用调用（helpers 取 const _Binder&）。
  EXPECT_EQ(11, functional_test::call_const0(
                    cxx14::bind(&functional_test::free_nullary)));
  EXPECT_EQ(1, functional_test::call_const1(
                   cxx14::bind(&functional_test::free_sum1,
                               cxx14::placeholders::_1), a1));
  EXPECT_EQ(3, functional_test::call_const2(
                   cxx14::bind(&functional_test::free_sum2,
                               cxx14::placeholders::_1,
                               cxx14::placeholders::_2), a1, a2));
  EXPECT_EQ(6, functional_test::call_const3(
                   cxx14::bind(&functional_test::free_sum3,
                               cxx14::placeholders::_1,
                               cxx14::placeholders::_2,
                               cxx14::placeholders::_3), a1, a2, a3));
  EXPECT_EQ(10, functional_test::call_const4(
                    cxx14::bind(&functional_test::free_sum4,
                                cxx14::placeholders::_1,
                                cxx14::placeholders::_2,
                                cxx14::placeholders::_3,
                                cxx14::placeholders::_4), a1, a2, a3, a4));
  EXPECT_EQ(15, functional_test::call_const5(
                    cxx14::bind(&functional_test::free_sum5,
                                cxx14::placeholders::_1,
                                cxx14::placeholders::_2,
                                cxx14::placeholders::_3,
                                cxx14::placeholders::_4,
                                cxx14::placeholders::_5),
                    a1, a2, a3, a4, a5));
  EXPECT_EQ(21, functional_test::call_const6(
                    cxx14::bind(&functional_test::free_sum6,
                                cxx14::placeholders::_1,
                                cxx14::placeholders::_2,
                                cxx14::placeholders::_3,
                                cxx14::placeholders::_4,
                                cxx14::placeholders::_5,
                                cxx14::placeholders::_6),
                    a1, a2, a3, a4, a5, a6));
  EXPECT_EQ(28, functional_test::call_const7(
                    cxx14::bind(&functional_test::free_sum7,
                                cxx14::placeholders::_1,
                                cxx14::placeholders::_2,
                                cxx14::placeholders::_3,
                                cxx14::placeholders::_4,
                                cxx14::placeholders::_5,
                                cxx14::placeholders::_6,
                                cxx14::placeholders::_7),
                    a1, a2, a3, a4, a5, a6, a7));
  EXPECT_EQ(36, functional_test::call_const8(
                    cxx14::bind(&functional_test::free_sum8,
                                cxx14::placeholders::_1,
                                cxx14::placeholders::_2,
                                cxx14::placeholders::_3,
                                cxx14::placeholders::_4,
                                cxx14::placeholders::_5,
                                cxx14::placeholders::_6,
                                cxx14::placeholders::_7,
                                cxx14::placeholders::_8),
                    a1, a2, a3, a4, a5, a6, a7, a8));

  // 绑定全部实参的 const 调用（0 个调用实参）。
  EXPECT_EQ(36, functional_test::call_const0(
                    cxx14::bind(&functional_test::free_sum8,
                                1, 2, 3, 4, 5, 6, 7, 8)));
}

// CONTRACT: functional:31
TEST(FunctionalBind, MemberPointerAutoWrapping)
{
  functional_test::Widget widget(3);
  int a1 = 4;

  // 成员函数指针自动包装成可调用体：对象由绑定实参（指针/ref）提供。
  EXPECT_EQ(7, cxx14::bind(&functional_test::Widget::add,
                           &widget, cxx14::placeholders::_1)(a1));
  EXPECT_EQ(7, widget.value);
  EXPECT_EQ(11, cxx14::bind(&functional_test::Widget::add_const,
                            cxx14::cref(widget),
                            cxx14::placeholders::_1)(a1));

  // 成员数据指针：返回对象 cv 合并后的引用。
  int& data = cxx14::bind(&functional_test::Widget::value,
                          cxx14::placeholders::_1)(widget);
  data = 21;
  EXPECT_EQ(21, widget.value);

  // 成员数据指针 + reference_wrapper：经解引用 INVOKE 返回原对象引用。
  cxx14::reference_wrapper<functional_test::Widget> reference =
      cxx14::ref(widget);
  int& through_reference = cxx14::bind(&functional_test::Widget::value,
                                       reference)();
  through_reference = 22;
  EXPECT_EQ(22, widget.value);
}
