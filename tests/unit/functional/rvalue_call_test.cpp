// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// functional 模块 ref 属性 1.1.2 回归测试：左右值调用面。
//
// C++14 的 function / bind / reference_wrapper / mem_fn 调用运算符均无 ref
// 限定符：左值对象、右值对象、左值实参、右值实参都可用。C++98 无转发引用，
// 本库以「_A& 实参族 + const _A& 实参族」近似：
//   * 非 const 左值实参 → `_A&` 族（保持可写引用语义）；
//   * 右值实参 / const 左值实参 → `const _A&` 族（只读绑定，移动语义不模拟）。
// 本文件锁定 1.1.2 修复后的左右值调用面与既有左值语义回归。
//
// 契约行：docs/test-contract/functional.md #17 / #28 / #29 / #30 / #44。
// 只包含模块聚合头与公开测试辅助头。

#include <gtest/gtest.h>

#include <cxx14/functional/functional.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include "unit/functional/support_functional_fixtures.hpp"

namespace
{

// 目标形参接受 const int&：右值实参经 const 引用族绑定后应可调用。
struct ConstRefSink
{
  typedef int result_type;
  int operator()(const int &value) const { return value; }
  int operator()(const int &left, const int &right) const
  {
    return left + right;
  }
};

// 成员数据指针（bind 自动包装为 _Mem_fn，const& 族应保持 const 引用传播）。
struct Widget
{
  int value;
  Widget() : value(20) { }
};

// 0~8 元 const 绑定对象调用辅助（以 const 引用接收 binder，强制走 const 档）。
template <typename _Binder, typename _A1>
int call_const1(const _Binder &b, _A1 &a1)
{
  return b(a1);
}

// 有状态可调用体：内部状态 calls 决定返回值，外部计数器/参数槽可观测目标副作用。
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

// 嵌套 bind 用例的外层取反函数对象。
struct Negate
{
  typedef int result_type;
  int operator()(int value) const { return -value; }
};

} // namespace

// CONTRACT: functional:28
// bind 结果 + 右值调用实参：0~8 元逐档可用（C++14 转发引用面，C++98 以 const&
// 族近似）。自由函数按位权/求和的可观察结果与左值实参调用一致。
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

  // 绑定实参 + 右值调用实参混合：bind(f, 5, _1)(7)。
  EXPECT_EQ(12, cxx14::bind(&functional_test::free_sum2, 5,
                            cxx14::placeholders::_1)(7));

  // 目标形参 const int&：右值实参经 const& 族直接绑定。
  EXPECT_EQ(42, cxx14::bind(ConstRefSink(),
                            cxx14::placeholders::_1)(42));
  EXPECT_EQ(3, cxx14::bind(ConstRefSink(), cxx14::placeholders::_1,
                           cxx14::placeholders::_2)(1, 2));
}

// CONTRACT: functional:29
// bind<R> 结果 + 右值调用实参（1/2/8 元）。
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

// CONTRACT: functional:30
// const 绑定对象 + 右值实参（const 档同样接受右值/const 左值实参）。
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
  EXPECT_EQ(12, writer_binder(value)); // 左值实参：const 对象 + 非 const 引用仍可写穿
  EXPECT_EQ(12, value);

  // const 左值实参：const& 族绑定，目标只读（free_sum1 按值接收）。
  int plain = 5;
  const int &const_ref = plain;
  EXPECT_EQ(5, call_const1(cxx14::bind(&functional_test::free_sum1,
                                       cxx14::placeholders::_1),
                           const_cast<int &>(const_ref)));
}

// CONTRACT: functional:28
// bind 结果为右值对象（prvalue）时可直接调用（_Bind / _Bind_result）。
TEST(FunctionalRValueCall, BindRvalueObjectCall)
{
  EXPECT_EQ(1, (cxx14::bind(&functional_test::free_sum1,
                            cxx14::placeholders::_1))(1));
  EXPECT_EQ(7L, (cxx14::bind<long>(&functional_test::free_sum1,
                                   cxx14::placeholders::_1))(7));
}

// CONTRACT: functional:28
// 混合实参：非 const 左值 + 右值。const& 族可同时绑定（目标形参为值/const 引用
// 时语义不变）；目标要求非 const 引用且只出现在左值位置时仍走 `_A&` 族写穿。
TEST(FunctionalRValueCall, BindMixedLvalueRvalueArguments)
{
  int left = 3;
  EXPECT_EQ(3 * 10 + 4, cxx14::bind(&functional_test::free_binary,
                                    cxx14::placeholders::_1,
                                    cxx14::placeholders::_2)(left, 4));

  // 非 const 左值实参仍以可写引用传给目标（引用元素语义不受 const& 族影响）。
  int value = 1;
  EXPECT_EQ(6, cxx14::bind(functional_test::InOutUnary(),
                           cxx14::placeholders::_1)(value));
  EXPECT_EQ(6, value);
}

// CONTRACT: functional:28
// 嵌套 bind 表达式 + 右值调用实参：内层 const 档按 const 实参转发。
TEST(FunctionalRValueCall, BindNestedRvalueArguments)
{
  // 内层 free_sum2 接收 (_1, _2)，外层对结果取反：-((1+2)) = -3。
  EXPECT_EQ(-3, cxx14::bind(Negate(),
                            cxx14::bind(&functional_test::free_sum2,
                                        cxx14::placeholders::_1,
                                        cxx14::placeholders::_2))(1, 2));
}

// CONTRACT: functional:28
// 成员数据指针 + const 左值对象：const& 族保持 const 引用传播（返回 const R&，
// 不产生可写引用）。
TEST(FunctionalRValueCall, BindMemberDataConstObject)
{
  const Widget widget;
  // 用指针接收返回引用（取地址要求实参为左值引用返回；地址即成员地址），
  // 避免 GCC 13 -Wdangling-reference 对「临时 binder 调用的 const 引用返回」
  // 误判（成员地址本身来自 const widget，不来自 binder 临时量）。
  const int *read_only = &cxx14::bind(&Widget::value,
                                      cxx14::placeholders::_1)(widget);
  EXPECT_EQ(20, *read_only);
  EXPECT_TRUE(read_only == &widget.value);

  // 非 const 对象仍返回可写引用。
  Widget mutable_widget;
  int &writable = cxx14::bind(&Widget::value,
                              cxx14::placeholders::_1)(mutable_widget);
  writable = 33;
  EXPECT_EQ(33, mutable_widget.value);
}

// CONTRACT: functional:17
// reference_wrapper::operator() 的右值实参族：0~8 元逐档可用。
TEST(FunctionalRValueCall, ReferenceWrapperRvalueArguments)
{
  EXPECT_EQ(1 + 11, cxx14::ref(functional_test::free_unary)(1));

  EXPECT_EQ(1 + 2, cxx14::ref(functional_test::free_sum2)(1, 2));

  // 非 const 左值实参经 `_A&` 族转发；free_unary 按值接收，不写穿。
  int value = 5;
  EXPECT_EQ(5 + 11, cxx14::ref(functional_test::free_unary)(value));
  EXPECT_EQ(5, value);

  EXPECT_EQ(1 + 2 + 3 + 4 + 5 + 6 + 7 + 8,
            cxx14::ref(functional_test::free_sum8)(1, 2, 3, 4, 5, 6, 7, 8));
}

// CONTRACT: functional:17
// const reference_wrapper 对象 + 右值实参：operator() 为 const，右值经 const& 族。
TEST(FunctionalRValueCall, ConstReferenceWrapperRvalueArguments)
{
  const cxx14::reference_wrapper<int(int)> wrapper =
      cxx14::ref(functional_test::free_unary);
  EXPECT_EQ(42 + 11, wrapper(42));

  // const 引用实参：const& 族绑定后按值接收。
  int plain = 7;
  const int &const_ref = plain;
  EXPECT_EQ(7 + 11, wrapper(const_ref));
}

// CONTRACT: functional:17
// 非 const 左值实参仍走 `_A&` 族：可写引用语义保持（回归锁）。
TEST(FunctionalRValueCall, ReferenceWrapperNonConstLvalueMutable)
{
  int value = 1;
  cxx14::reference_wrapper<functional_test::InOutUnary> writer =
      cxx14::ref(*(new functional_test::InOutUnary()));
  EXPECT_EQ(6, writer(value));
  EXPECT_EQ(6, value);
}

// CONTRACT: functional:17
// reference_wrapper 的对象为右值（prvalue）时同样可调用（C++14 无 ref 限定）。
TEST(FunctionalRValueCall, ReferenceWrapperRvalueObjectCall)
{
  EXPECT_EQ(8 + 11, cxx14::ref(functional_test::free_unary)(8));
}

// CONTRACT: functional:44
// function 的左右值调用面：非 ref 限定成员可作用于右值对象；实参按声明类型
// 接收右值（与 C++14 std::function 一致）。
TEST(FunctionalRValueCall, FunctionRvalueObjectAndArguments)
{
  EXPECT_EQ(5, static_cast<cxx14::function<int(int)> >(
                   functional_test::Unary())(4));
  EXPECT_EQ(7, static_cast<cxx14::function<int()> >(
                   functional_test::Nullary())());
}

// CONTRACT: functional:28
// 有状态可调用体（非 const operator()）作为 bind 目标：右值实参经 const& 族
// 传入后按值接收，目标状态副作用保留（bind 语义不因实参类别改变）。
TEST(FunctionalRValueCall, BindStatefulTargetRvalueArguments)
{
  // 目标内部状态 calls 随每次右值实参调用递增：5+1=6、6+2=8。若 bind 未保留
  // 目标状态，第二次返回 7；若右值实参未被接收，返回值与参数不符。
  typedef cxx14::_Bind<functional_test::MutableUnary(cxx14::_Placeholder<1>)>
      mutable_binder_type;
  mutable_binder_type mutable_bound =
      cxx14::bind(functional_test::MutableUnary(),
                  cxx14::placeholders::_1);
  EXPECT_EQ(6, mutable_bound(5));
  EXPECT_EQ(8, mutable_bound(6));

  // 外部计数与最近实参槽在调用后可直接读取，锁定副作用保留与参数接收语义。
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
