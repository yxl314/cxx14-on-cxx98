// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// tuple 单元测试：tuple_cat 54 组合矩阵（单源 9 + 双源 45）与元素类型保留。
// 从 docs/test-contract/tuple.md 的 A/B 契约行出发（#18）。
//
// 只使用公开聚合头：<cxx14/tuple/tuple.hpp>。纯 C++98；无平台/编译器分支。
// 矩阵口径：单源元数 0~8（9 组）+ 双源 (a,b) 且 a+b <= 8（45 组）；
// 结果元素类型 = 源 tuple 的 tuple_element（不 decay），写结果即写源。

#include <gtest/gtest.h>

#include <cxx14/tuple/tuple.hpp>

#include "unit/tuple/support_tuple_types.hpp"

// CONTRACT: tuple:18 —— 单源 0~8 元
TEST(TupleCat, SingleSourceArities)
{
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::tuple<>()) == cxx14::tuple<>());
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::make_tuple(1)) == cxx14::make_tuple(1));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::make_tuple(1, 2)) == cxx14::make_tuple(1, 2));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::make_tuple(1, 2, 3)) == cxx14::make_tuple(1, 2, 3));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::make_tuple(1, 2, 3, 4)) == cxx14::make_tuple(1, 2, 3, 4));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::make_tuple(1, 2, 3, 4, 5)) == cxx14::make_tuple(1, 2, 3, 4, 5));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::make_tuple(1, 2, 3, 4, 5, 6)) == cxx14::make_tuple(1, 2, 3, 4, 5, 6));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::make_tuple(1, 2, 3, 4, 5, 6, 7)) == cxx14::make_tuple(1, 2, 3, 4, 5, 6, 7));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::make_tuple(1, 2, 3, 4, 5, 6, 7, 8)) == cxx14::make_tuple(1, 2, 3, 4, 5, 6, 7, 8));
}

// CONTRACT: tuple:18 —— 双源：第一源为空（0+1 ... 0+8、0+0）
TEST(TupleCat, EmptyFirstSource)
{
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::tuple<>(), cxx14::tuple<>()) == cxx14::tuple<>());
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::tuple<>(), cxx14::make_tuple(1)) == cxx14::make_tuple(1));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::tuple<>(), cxx14::make_tuple(1, 2)) == cxx14::make_tuple(1, 2));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::tuple<>(), cxx14::make_tuple(1, 2, 3)) == cxx14::make_tuple(1, 2, 3));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::tuple<>(), cxx14::make_tuple(1, 2, 3, 4)) == cxx14::make_tuple(1, 2, 3, 4));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::tuple<>(), cxx14::make_tuple(1, 2, 3, 4, 5)) == cxx14::make_tuple(1, 2, 3, 4, 5));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::tuple<>(), cxx14::make_tuple(1, 2, 3, 4, 5, 6)) == cxx14::make_tuple(1, 2, 3, 4, 5, 6));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::tuple<>(), cxx14::make_tuple(1, 2, 3, 4, 5, 6, 7)) == cxx14::make_tuple(1, 2, 3, 4, 5, 6, 7));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::tuple<>(), cxx14::make_tuple(1, 2, 3, 4, 5, 6, 7, 8)) == cxx14::make_tuple(1, 2, 3, 4, 5, 6, 7, 8));
}

// CONTRACT: tuple:18 —— 双源：两源均非空且总元数 <= 8（45 - 9 - 8 组）
TEST(TupleCat, NonEmptySourcePairs)
{
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::make_tuple(1), cxx14::make_tuple(2)) == cxx14::make_tuple(1, 2));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::make_tuple(1), cxx14::make_tuple(2, 3)) == cxx14::make_tuple(1, 2, 3));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::make_tuple(1), cxx14::make_tuple(2, 3, 4)) == cxx14::make_tuple(1, 2, 3, 4));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::make_tuple(1), cxx14::make_tuple(2, 3, 4, 5)) == cxx14::make_tuple(1, 2, 3, 4, 5));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::make_tuple(1), cxx14::make_tuple(2, 3, 4, 5, 6)) == cxx14::make_tuple(1, 2, 3, 4, 5, 6));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::make_tuple(1), cxx14::make_tuple(2, 3, 4, 5, 6, 7)) == cxx14::make_tuple(1, 2, 3, 4, 5, 6, 7));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::make_tuple(1), cxx14::make_tuple(2, 3, 4, 5, 6, 7, 8)) == cxx14::make_tuple(1, 2, 3, 4, 5, 6, 7, 8));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::make_tuple(1, 2), cxx14::make_tuple(3)) == cxx14::make_tuple(1, 2, 3));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::make_tuple(1, 2), cxx14::make_tuple(3, 4)) == cxx14::make_tuple(1, 2, 3, 4));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::make_tuple(1, 2), cxx14::make_tuple(3, 4, 5)) == cxx14::make_tuple(1, 2, 3, 4, 5));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::make_tuple(1, 2), cxx14::make_tuple(3, 4, 5, 6)) == cxx14::make_tuple(1, 2, 3, 4, 5, 6));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::make_tuple(1, 2), cxx14::make_tuple(3, 4, 5, 6, 7)) == cxx14::make_tuple(1, 2, 3, 4, 5, 6, 7));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::make_tuple(1, 2), cxx14::make_tuple(3, 4, 5, 6, 7, 8)) == cxx14::make_tuple(1, 2, 3, 4, 5, 6, 7, 8));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::make_tuple(1, 2, 3), cxx14::make_tuple(4)) == cxx14::make_tuple(1, 2, 3, 4));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::make_tuple(1, 2, 3), cxx14::make_tuple(4, 5)) == cxx14::make_tuple(1, 2, 3, 4, 5));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::make_tuple(1, 2, 3), cxx14::make_tuple(4, 5, 6)) == cxx14::make_tuple(1, 2, 3, 4, 5, 6));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::make_tuple(1, 2, 3), cxx14::make_tuple(4, 5, 6, 7)) == cxx14::make_tuple(1, 2, 3, 4, 5, 6, 7));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::make_tuple(1, 2, 3), cxx14::make_tuple(4, 5, 6, 7, 8)) == cxx14::make_tuple(1, 2, 3, 4, 5, 6, 7, 8));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::make_tuple(1, 2, 3, 4), cxx14::make_tuple(5)) == cxx14::make_tuple(1, 2, 3, 4, 5));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::make_tuple(1, 2, 3, 4), cxx14::make_tuple(5, 6)) == cxx14::make_tuple(1, 2, 3, 4, 5, 6));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::make_tuple(1, 2, 3, 4), cxx14::make_tuple(5, 6, 7)) == cxx14::make_tuple(1, 2, 3, 4, 5, 6, 7));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::make_tuple(1, 2, 3, 4), cxx14::make_tuple(5, 6, 7, 8)) == cxx14::make_tuple(1, 2, 3, 4, 5, 6, 7, 8));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::make_tuple(1, 2, 3, 4, 5), cxx14::make_tuple(6)) == cxx14::make_tuple(1, 2, 3, 4, 5, 6));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::make_tuple(1, 2, 3, 4, 5), cxx14::make_tuple(6, 7)) == cxx14::make_tuple(1, 2, 3, 4, 5, 6, 7));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::make_tuple(1, 2, 3, 4, 5), cxx14::make_tuple(6, 7, 8)) == cxx14::make_tuple(1, 2, 3, 4, 5, 6, 7, 8));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::make_tuple(1, 2, 3, 4, 5, 6), cxx14::make_tuple(7)) == cxx14::make_tuple(1, 2, 3, 4, 5, 6, 7));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::make_tuple(1, 2, 3, 4, 5, 6), cxx14::make_tuple(7, 8)) == cxx14::make_tuple(1, 2, 3, 4, 5, 6, 7, 8));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::make_tuple(1, 2, 3, 4, 5, 6, 7), cxx14::make_tuple(8)) == cxx14::make_tuple(1, 2, 3, 4, 5, 6, 7, 8));
}

// CONTRACT: tuple:18 —— 双源：第二源为空（1+0 ... 8+0）
TEST(TupleCat, EmptySecondSource)
{
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::make_tuple(1), cxx14::tuple<>()) == cxx14::make_tuple(1));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::make_tuple(1, 2), cxx14::tuple<>()) == cxx14::make_tuple(1, 2));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::make_tuple(1, 2, 3), cxx14::tuple<>()) == cxx14::make_tuple(1, 2, 3));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::make_tuple(1, 2, 3, 4), cxx14::tuple<>()) == cxx14::make_tuple(1, 2, 3, 4));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::make_tuple(1, 2, 3, 4, 5), cxx14::tuple<>()) == cxx14::make_tuple(1, 2, 3, 4, 5));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::make_tuple(1, 2, 3, 4, 5, 6), cxx14::tuple<>()) == cxx14::make_tuple(1, 2, 3, 4, 5, 6));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::make_tuple(1, 2, 3, 4, 5, 6, 7), cxx14::tuple<>()) == cxx14::make_tuple(1, 2, 3, 4, 5, 6, 7));
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::make_tuple(1, 2, 3, 4, 5, 6, 7, 8), cxx14::tuple<>()) == cxx14::make_tuple(1, 2, 3, 4, 5, 6, 7, 8));
}

// CONTRACT: tuple:18 —— 结果元素类型 = 源 tuple 元素类型（引用/const 保留）
TEST(TupleCat, KeepsReferenceAndConstElementTypes)
{
  int x = 1;
  cxx14::tuple<int &> ref_source(x);
  cxx14::tuple<int &> ref_cat = cxx14::tuple_cat(ref_source);
  EXPECT_EQ(1, tuple_test_support::cat_type_code(cxx14::tuple_cat(ref_source)));
  cxx14::get<0>(ref_cat) = 42;
  EXPECT_EQ(42, x);                              // 写结果即写源

  const int constant = 7;
  cxx14::tuple<const int &> cref_source(constant);
  cxx14::tuple<const int &> cref_cat = cxx14::tuple_cat(cref_source);
  EXPECT_EQ(4, tuple_test_support::cat_type_code(cxx14::tuple_cat(cref_source)));
  EXPECT_EQ(7, cxx14::get<0>(cref_cat));

  cxx14::tuple<const int> value_const(5);
  EXPECT_EQ(2, tuple_test_support::cat_type_code(cxx14::tuple_cat(value_const)));

  // 双源：引用 + 顶层 const 均保留
  cxx14::tuple<int &, const int> mixed =
    cxx14::tuple_cat(cxx14::tuple<int &>(x), cxx14::tuple<const int>(9));
  EXPECT_EQ(3, tuple_test_support::cat_type_code(
                 cxx14::tuple_cat(cxx14::tuple<int &>(x),
                                  cxx14::tuple<const int>(9))));
  cxx14::get<0>(mixed) = 43;
  EXPECT_EQ(43, x);
  EXPECT_EQ(9, cxx14::get<1>(mixed));

  // 值源仍为值类型
  cxx14::tuple<int> value_source(1);
  EXPECT_EQ(5, tuple_test_support::cat_type_code(cxx14::tuple_cat(value_source)));
}

// CONTRACT: tuple:18 —— 空源合法 + 混合值类型
TEST(TupleCat, EmptySourcesAndMixedValueTypes)
{
  EXPECT_TRUE(cxx14::tuple_cat(cxx14::tuple<>(), cxx14::tuple<>()) ==
              cxx14::tuple<>());

  cxx14::tuple<int, long> left(1, 2);
  cxx14::tuple<double, char> right(3.5, 'a');
  cxx14::tuple<int, long, double, char> combined =
    cxx14::tuple_cat(left, right);
  EXPECT_EQ(1, cxx14::get<0>(combined));
  EXPECT_EQ(2, cxx14::get<1>(combined));
  EXPECT_EQ(3.5, cxx14::get<2>(combined));
  EXPECT_EQ('a', cxx14::get<3>(combined));

  cxx14::tuple<short, unsigned> ints(short(5), 6u);
  cxx14::tuple<float> floats(7.5f);
  cxx14::tuple<short, unsigned, float> promoted =
    cxx14::tuple_cat(ints, floats);
  EXPECT_EQ(5, cxx14::get<0>(promoted));
  EXPECT_EQ(6u, cxx14::get<1>(promoted));
  EXPECT_EQ(7.5f, cxx14::get<2>(promoted));
}
