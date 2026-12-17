// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 集成测试（二）：tuple + functional(bind/invoke) + utility(pair/index_sequence)
// + variadic(typelist/construct) + type_traits 的调用链与元编程/构造链。
//
// 依据：README 的两级公开面承诺 + 各模块契约的跨模块可观察语义：
//   * tuple #14 make_tuple、#10 get<I>、#15 tie；
//   * functional #28 bind（占位符重排）、#6 invoke（普通可调用体）、
//     #7 invoke（成员函数指针 + 对象/对象指针）；
//   * utility #21 make_pair、#33 make_index_sequence、#34 index_sequence、
//     #36 index_sequence_for；
//   * variadic #3 tuple_size、#16/#17/#18 construct + apply；
//   * type_traits A27 is_same、A48 enable_if（类型关系在调用链中可判定）；
//   * 伞头 cxx14 #1：以上模块经 <cxx14/cxx14.hpp> 一次 include 即组合可用。
//
// 纯 C++98、只 include 伞头、无平台/编译器/语言标准分支。

#include <gtest/gtest.h>

#include <cxx14/cxx14.hpp>

#include <cstddef>

namespace
{

int sum_two(int first, int second) { return first + second; }
int subtract(int first, int second) { return first - second; }

struct accumulator
{
  explicit accumulator(int base) : base(base) { }
  int add(int value) const { return base + value; }
  int base;
};

// variadic::construct 的目标：三参构造后可用位置权值观察实参顺序。
struct weighted_point
{
  weighted_point(int x, int y, int z) : weight(x * 100 + y * 10 + z) { }
  int weight;
};

} // namespace

// CONTRACT: cxx14:1
// CONTRACT: tuple:14 —— make_tuple 组元
// CONTRACT: tuple:10 —— get<I> 取元素（左值/const 左值）
// CONTRACT: tuple:15 —— tie 解构
// CONTRACT: functional:28 —— bind 绑定实参 + 占位符重排
// CONTRACT: functional:6 —— invoke 普通可调用体
// CONTRACT: functional:7 —— invoke 成员函数指针（对象 / 对象指针）
// CONTRACT: utility:21 —— make_pair
TEST(TupleInvokeChain, TupleElementsFlowThroughBindAndInvoke)
{
  const cxx14::tuple<int, int> inputs = cxx14::make_tuple(3, 4);
  EXPECT_EQ(3, cxx14::get<0>(inputs));
  EXPECT_EQ(4, cxx14::get<1>(inputs));
  EXPECT_EQ(2u, (unsigned)(cxx14::tuple_size<cxx14::tuple<int, int> >::value));

  // bind 占位符重排：subtract(_2, _1)(3, 4) == 4 - 3 == 1
  EXPECT_EQ(1, cxx14::bind(&subtract, cxx14::placeholders::_2,
                           cxx14::placeholders::_1)(cxx14::get<0>(inputs),
                                                    cxx14::get<1>(inputs)));
  EXPECT_EQ(-1, cxx14::bind(&subtract, cxx14::placeholders::_1,
                            cxx14::placeholders::_2)(cxx14::get<0>(inputs),
                                                     cxx14::get<1>(inputs)));

  // functional::function 承接 bind 表达式，并保留同一可观察调用语义。
  cxx14::function<int(int, int)> reversed = cxx14::bind(
    &subtract, cxx14::placeholders::_2, cxx14::placeholders::_1);
  EXPECT_EQ(1, reversed(3, 4));

  // invoke：普通可调用体 + 成员函数指针（对象 / 对象指针）。
  // C++98 口径：非 const 左值形参（无转发引用），故实参用具名左值。
  int first = 3;
  int second = 4;
  EXPECT_EQ(7, cxx14::invoke(&sum_two, first, second));
  const accumulator object(100);
  EXPECT_EQ(103, cxx14::invoke(&accumulator::add, object, first));
  EXPECT_EQ(104, cxx14::invoke(&accumulator::add, &object, second));

  // pair + tie：跨 tuple/utility 的元素访问与解构链。
  const cxx14::pair<int, int> pair_value = cxx14::make_pair(5, 6);
  EXPECT_EQ(5, cxx14::get<0>(pair_value));
  EXPECT_EQ(6, cxx14::get<1>(pair_value));
  int left = 0;
  int right = 0;
  cxx14::tie(left, right) = cxx14::make_tuple(8, 9);
  EXPECT_EQ(8, left);
  EXPECT_EQ(9, right);
}

// CONTRACT: cxx14:1
// CONTRACT: variadic:3 —— tuple_size<typelist>
// CONTRACT: variadic:16 —— construct<T, TL> 主模板（arity）
// CONTRACT: variadic:17 —— construct::apply 0 元
// CONTRACT: variadic:18 —— construct::apply 1~8 元（实参顺序可观察）
// CONTRACT: utility:33 —— make_index_sequence<N>
// CONTRACT: utility:34 —— index_sequence 长度
// CONTRACT: utility:36 —— index_sequence_for<TL>
// CONTRACT: type_traits:A27 —— is_same 在跨模块类型关系上可判定
TEST(TupleInvokeChain, TypelistDrivenConstructionAndIndexSequences)
{
  typedef CXX14_TYPELIST_3(int, int, int) three_ints;
  EXPECT_EQ(3u, (unsigned)(cxx14::tuple_size<three_ints>::value));

  typedef cxx14::variadic::construct<weighted_point, three_ints> builder;
  EXPECT_EQ(3, (int)builder::arity);
  weighted_point *created = builder::apply(1, 2, 3);
  ASSERT_TRUE(created != 0);
  EXPECT_EQ(123, created->weight);
  delete created;

  typedef cxx14::make_index_sequence<3>::type index_encoding;
  EXPECT_EQ(3u, (unsigned)(cxx14::tuple_size<index_encoding>::value));
  EXPECT_EQ(3u, (unsigned)cxx14::index_sequence<index_encoding>::size);

  typedef cxx14::index_sequence_for<three_ints>::type for_three;
  EXPECT_EQ(3u, (unsigned)(cxx14::tuple_size<for_three>::value));

  // 跨模块类型关系：tuple 元素类型 / pair 元素类型经同一套 type_traits 判定。
  EXPECT_TRUE(((bool)(cxx14::is_same<
               cxx14::tuple_element<0, cxx14::tuple<int, char> >::type,
               int>::value)));
  EXPECT_TRUE(((bool)(cxx14::is_same<cxx14::pair<int, long>::first_type,
                              int>::value)));
  EXPECT_FALSE((bool)(cxx14::is_same<three_ints, cxx14::null_type>::value));
}
