// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// tuple 单元测试：布局 / EBO（空 tuple 尺寸、空元素 EBO、嵌套 tuple）。
// 从 docs/test-contract/tuple.md 的 A/B 契约行出发（#22）。
//
// 只使用公开聚合头：<cxx14/tuple/tuple.hpp>。纯 C++98；无平台/编译器分支。
// 布局断言只断契约明确承诺、且 GCC/Clang/MSVC 共同成立的可观察量
//（不硬编码编译器 sizeof 巧合）：
//   * 空 tuple 尺寸 1；
//   * 空元素 EBO（tuple<Empty,int> 与 sizeof(int) 相同）；
//   * 嵌套空 tuple<> 元素同样吃 EBO。
//
// 不在跨平台测试中断言「同类型空元素地址互异」：该形态依赖 Itanium/GNU 布局，
// 传统 MSVC 布局会把同类型空基址合并（1 字节），属契约文档 §7.2 登记的已知
// 平台差异 K4，不是实现缺陷。同类型空元素的构造/访问行为仍由其它 tuple 测试
// 覆盖（此处只锁可移植的 EBO 形态）。

#include <gtest/gtest.h>

#include <cxx14/tuple/tuple.hpp>

#include "unit/tuple/support_tuple_types.hpp"

// CONTRACT: tuple:22 —— 空 tuple 尺寸 1
TEST(TupleLayout, EmptyTupleSize)
{
  EXPECT_EQ(1u, sizeof(cxx14::tuple<>));
  EXPECT_EQ(1u, sizeof(cxx14::tuple<tuple_test_support::empty1>));
  EXPECT_EQ(1u, sizeof(cxx14::tuple<tuple_test_support::empty1,
                                     tuple_test_support::empty2>));
}

// CONTRACT: tuple:22 —— 空元素 EBO（与 sizeof(int) 相同，不额外占字节）
TEST(TupleLayout, EmptyElementEbo)
{
  EXPECT_EQ(sizeof(int), sizeof(cxx14::tuple<tuple_test_support::empty1, int>));
  EXPECT_EQ(sizeof(int), sizeof(cxx14::tuple<int, tuple_test_support::empty1>));
  EXPECT_EQ(sizeof(int), sizeof(cxx14::tuple<tuple_test_support::empty1,
                                             int,
                                             tuple_test_support::empty2>));
}

// CONTRACT: tuple:22 —— 嵌套空 tuple（0 元 tuple<>）元素同样吃 EBO
// （BUG-TUPLE-009 回归；契约只承诺 tuple<> 这一空 tuple 形态）
TEST(TupleLayout, NestedEmptyTupleEbo)
{
  EXPECT_EQ(1u, sizeof(cxx14::tuple<>));
  EXPECT_EQ(sizeof(int), sizeof(cxx14::tuple<cxx14::tuple<>, int>));
  EXPECT_EQ(sizeof(int), sizeof(cxx14::tuple<int, cxx14::tuple<> >));
}

// CONTRACT: tuple:22 —— 同类型空元素：只锁可移植可观察量（可构造、逐元素可读写、
// 取地址可用）。「同类型空元素地址互异」依赖 Itanium/GNU 布局，传统 MSVC 布局会
// 合并同类型空基址（契约 §7.2 K4），不在跨平台测试硬断言。
TEST(TupleLayout, SameTypeEmptyElementsAreUsable)
{
  typedef cxx14::tuple<tuple_test_support::empty1,
                       tuple_test_support::empty1> empty_pair;
  empty_pair value;
  cxx14::get<0>(value) = tuple_test_support::empty1();
  cxx14::get<1>(value) = tuple_test_support::empty1();

  const void *first = &cxx14::get<0>(value);
  const void *second = &cxx14::get<1>(value);
  EXPECT_TRUE(first != 0);
  EXPECT_TRUE(second != 0);

  // 嵌套同类型空 tuple：逐层 get 仍返回可用引用（不断言地址关系/尺寸）。
  cxx14::tuple<empty_pair, empty_pair> nested;
  cxx14::get<0>(nested) = value;
  cxx14::get<1>(nested) = value;
  const void *nested_first = &cxx14::get<0>(cxx14::get<0>(nested));
  EXPECT_TRUE(nested_first != 0);
}

// CONTRACT: tuple:22 —— 嵌套 tuple：逐层 get 与比较
TEST(TupleLayout, NestedTupleComposition)
{
  cxx14::tuple<cxx14::tuple<int, int>, int> value(
    cxx14::make_tuple(1, 2), 3);

  EXPECT_EQ(1, cxx14::get<0>(cxx14::get<0>(value)));
  EXPECT_EQ(2, cxx14::get<1>(cxx14::get<0>(value)));
  EXPECT_EQ(3, cxx14::get<1>(value));

  cxx14::get<0>(cxx14::get<0>(value)) = 10;
  EXPECT_EQ(10, cxx14::get<0>(cxx14::get<0>(value)));

  cxx14::tuple<cxx14::tuple<int, int>, int> other(
    cxx14::make_tuple(1, 2), 4);
  EXPECT_TRUE(other < value);         // 第 0 位 (1,2) < (10,2) 决定
  EXPECT_TRUE(value != other);
}
