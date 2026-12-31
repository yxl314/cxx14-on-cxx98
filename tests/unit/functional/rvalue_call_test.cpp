// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/functional/functional.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include "unit/functional/support_functional_fixtures.hpp"

namespace
{

struct ConstRefSink
{
  typedef int result_type;
  int operator()(const int &value) const { return value; }
  int operator()(const int &left, const int &right) const
  {
    return left + right;
  }
};

struct Widget
{
  int value;
  Widget() : value(20) { }
};

template <typename _Binder, typename _A1>
int call_const1(const _Binder &b, _A1 &a1)
{
  return b(a1);
}

struct ObservedStatefulUnary
{
  typedef int result_type;
  int calls;
  int *observed_calls;
  int *last_arg;
  ObservedStatefulUnary(int *calls_out, int *arg_out)
      : calls(0), observed_calls(calls_out), last_arg(arg_out) { }
  int operator()(int __a1)
  {
    ++calls;
    ++*observed_calls;
    *last_arg = __a1;
    return __a1 + calls;
  }
};

struct Negate
{
  typedef int result_type;
  int operator()(int value) const { return -value; }
};

}

TEST(FunctionalRValueCall, BindRvalueCallArguments)
{
  EXPECT_EQ(1, cxx14::bind(&functional_test::free_sum1,
                           cxx14::placeholders::_1)(1));
  EXPECT_EQ(1 + 2, cxx14::bind(&functional_test::free_sum2,
                               cxx14::placeholders::_1,
                               cxx14::placeholders::_2)(1, 2));
  EXPECT_EQ(1 + 2 + 3,
            cxx14::bind(&functional_test::free_sum3,
                        cxx14::placeholders::_1, cxx14::placeholders::_2,
                        cxx14::placeholders::_3)(1, 2, 3));
  EXPECT_EQ(1 + 2 + 3 + 4,
            cxx14::bind(&functional_test::free_sum4,
                        cxx14::placeholders::_1, cxx14::placeholders::_2,
                        cxx14::placeholders::_3,
                        cxx14::placeholders::_4)(1, 2, 3, 4));
  EXPECT_EQ(1 + 2 + 3 + 4 + 5,
            cxx14::bind(&functional_test::free_sum5,
                        cxx14::placeholders::_1, cxx14::placeholders::_2,
                        cxx14::placeholders::_3, cxx14::placeholders::_4,
                        cxx14::placeholders::_5)(1, 2, 3, 4, 5));
  EXPECT_EQ(1 + 2 + 3 + 4 + 5 + 6,
            cxx14::bind(&functional_test::free_sum6,
                        cxx14::placeholders::_1, cxx14::placeholders::_2,
                        cxx14::placeholders::_3, cxx14::placeholders::_4,
                        cxx14::placeholders::_5,
                        cxx14::placeholders::_6)(1, 2, 3, 4, 5, 6));
  EXPECT_EQ(1 + 2 + 3 + 4 + 5 + 6 + 7,
            cxx14::bind(&functional_test::free_sum7,
                        cxx14::placeholders::_1, cxx14::placeholders::_2,
                        cxx14::placeholders::_3, cxx14::placeholders::_4,
                        cxx14::placeholders::_5, cxx14::placeholders::_6,
                        cxx14::placeholders::_7)(1, 2, 3, 4, 5, 6, 7));
  EXPECT_EQ(1 + 2 + 3 + 4 + 5 + 6 + 7 + 8,
            cxx14::bind(&functional_test::free_sum8,
                        cxx14::placeholders::_1, cxx14::placeholders::_2,
                        cxx14::placeholders::_3, cxx14::placeholders::_4,
                        cxx14::placeholders::_5, cxx14::placeholders::_6,
                        cxx14::placeholders::_7,
                        cxx14::placeholders::_8)(1, 2, 3, 4, 5, 6, 7, 8));

  EXPECT_EQ(12, cxx14::bind(&functional_test::free_sum2, 5,
                            cxx14::placeholders::_1)(7));

  EXPECT_EQ(42, cxx14::bind(ConstRefSink(),
                            cxx14::placeholders::_1)(42));
  EXPECT_EQ(3, cxx14::bind(ConstRefSink(), cxx14::placeholders::_1,
                           cxx14::placeholders::_2)(1, 2));
}

TEST(FunctionalRValueCall, BindResultRvalueCallArguments)
{
  EXPECT_EQ(10L, cxx14::bind<long>(&functional_test::free_sum1,
                                   cxx14::placeholders::_1)(10));
  EXPECT_EQ(30L, cxx14::bind<long>(&functional_test::free_sum2,
                                   cxx14::placeholders::_1,
                                   cxx14::placeholders::_2)(10, 20));
  EXPECT_EQ(36L, cxx14::bind<long>(&functional_test::free_sum8,
                                   cxx14::placeholders::_1,
                                   cxx14::placeholders::_2,
                                   cxx14::placeholders::_3,
                                   cxx14::placeholders::_4,
                                   cxx14::placeholders::_5,
                                   cxx14::placeholders::_6,
                                   cxx14::placeholders::_7,
                                   cxx14::placeholders::_8)(1, 2, 3, 4, 5,
                                                            6, 7, 8));
}

TEST(FunctionalRValueCall, ConstBindObjectRvalueArguments)
{
  int value3 = 3;
  EXPECT_EQ(3, call_const1(cxx14::bind(&functional_test::free_sum1,
                                       cxx14::placeholders::_1), value3));

  typedef cxx14::_Bind<functional_test::InOutUnary (cxx14::_Placeholder<1>)>
      writer_binder_type;
  const writer_binder_type writer_binder =
      cxx14::bind(functional_test::InOutUnary(), cxx14::placeholders::_1);
  int value = 7;
  EXPECT_EQ(12, writer_binder(value));
  EXPECT_EQ(12, value);

  int plain = 5;
  const int &const_ref = plain;
  EXPECT_EQ(5, call_const1(cxx14::bind(&functional_test::free_sum1,
                                       cxx14::placeholders::_1),
                           const_cast<int &>(const_ref)));
}

TEST(FunctionalRValueCall, BindRvalueObjectCall)
{
  EXPECT_EQ(1, (cxx14::bind(&functional_test::free_sum1,
                            cxx14::placeholders::_1))(1));
  EXPECT_EQ(7L, (cxx14::bind<long>(&functional_test::free_sum1,
                                   cxx14::placeholders::_1))(7));
}

TEST(FunctionalRValueCall, BindMixedLvalueRvalueArguments)
{
  int left = 3;
  EXPECT_EQ(3 * 10 + 4, cxx14::bind(&functional_test::free_binary,
                                    cxx14::placeholders::_1,
                                    cxx14::placeholders::_2)(left, 4));

  int value = 1;
  EXPECT_EQ(6, cxx14::bind(functional_test::InOutUnary(),
                           cxx14::placeholders::_1)(value));
  EXPECT_EQ(6, value);
}

TEST(FunctionalRValueCall, BindNestedRvalueArguments)
{
  EXPECT_EQ(-3, cxx14::bind(Negate(),
                            cxx14::bind(&functional_test::free_sum2,
                                        cxx14::placeholders::_1,
                                        cxx14::placeholders::_2))(1, 2));
}

TEST(FunctionalRValueCall, BindMemberDataConstObject)
{
  const Widget widget;
  const int *read_only = &cxx14::bind(&Widget::value,
                                      cxx14::placeholders::_1)(widget);
  EXPECT_EQ(20, *read_only);
  EXPECT_TRUE(read_only == &widget.value);

  Widget mutable_widget;
  int &writable = cxx14::bind(&Widget::value,
                              cxx14::placeholders::_1)(mutable_widget);
  writable = 33;
  EXPECT_EQ(33, mutable_widget.value);
}

TEST(FunctionalRValueCall, ReferenceWrapperRvalueArguments)
{
  EXPECT_EQ(1 + 11, cxx14::ref(functional_test::free_unary)(1));

  EXPECT_EQ(1 + 2, cxx14::ref(functional_test::free_sum2)(1, 2));

  int value = 5;
  EXPECT_EQ(5 + 11, cxx14::ref(functional_test::free_unary)(value));
  EXPECT_EQ(5, value);

  EXPECT_EQ(1 + 2 + 3 + 4 + 5 + 6 + 7 + 8,
            cxx14::ref(functional_test::free_sum8)(1, 2, 3, 4, 5, 6, 7, 8));
}

TEST(FunctionalRValueCall, ConstReferenceWrapperRvalueArguments)
{
  const cxx14::reference_wrapper<int(int)> wrapper =
      cxx14::ref(functional_test::free_unary);
  EXPECT_EQ(42 + 11, wrapper(42));

  int plain = 7;
  const int &const_ref = plain;
  EXPECT_EQ(7 + 11, wrapper(const_ref));
}

TEST(FunctionalRValueCall, ReferenceWrapperNonConstLvalueMutable)
{
  int value = 1;
  // 2.0.0 v22（u26 asan+ubsan 面实测）：原实现 `cxx14::ref(*(new InOutUnary()))`
  // 无 delete，LeakSanitizer 确定性报 1 字节泄漏（O2 因优化吞掉分配而假绿）。
  // reference_wrapper 非拥有语义不依赖堆——改栈对象，用例语义逐位保持、泄漏归零。
  functional_test::InOutUnary target;
  cxx14::reference_wrapper<functional_test::InOutUnary> writer =
      cxx14::ref(target);
  EXPECT_EQ(6, writer(value));
  EXPECT_EQ(6, value);
}

TEST(FunctionalRValueCall, ReferenceWrapperRvalueObjectCall)
{
  EXPECT_EQ(8 + 11, cxx14::ref(functional_test::free_unary)(8));
}

TEST(FunctionalRValueCall, FunctionRvalueObjectAndArguments)
{
  EXPECT_EQ(5, static_cast<cxx14::function<int(int)> >(
                   functional_test::Unary())(4));
  EXPECT_EQ(7, static_cast<cxx14::function<int()> >(
                   functional_test::Nullary())());
}

TEST(FunctionalRValueCall, BindStatefulTargetRvalueArguments)
{
  typedef cxx14::_Bind<functional_test::MutableUnary(cxx14::_Placeholder<1>)>
      mutable_binder_type;
  mutable_binder_type mutable_bound =
      cxx14::bind(functional_test::MutableUnary(),
                  cxx14::placeholders::_1);
  EXPECT_EQ(6, mutable_bound(5));
  EXPECT_EQ(8, mutable_bound(6));

  int calls = 0;
  int last_arg = -1;
  typedef cxx14::_Bind<ObservedStatefulUnary(cxx14::_Placeholder<1>)>
      observed_binder_type;
  observed_binder_type observed_bound =
      cxx14::bind(ObservedStatefulUnary(&calls, &last_arg),
                  cxx14::placeholders::_1);
  EXPECT_EQ(6, observed_bound(5));
  EXPECT_EQ(1, calls);
  EXPECT_EQ(5, last_arg);
  EXPECT_EQ(8, observed_bound(6));
  EXPECT_EQ(2, calls);
  EXPECT_EQ(6, last_arg);
}
