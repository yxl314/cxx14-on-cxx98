// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// type_traits 单元测试 · 特殊成员可访问性边界（B01–B26）
//
// 铁面测试规范：私有/删除/抽象类特殊成员的可构造/可赋值/可析构精确矩阵
// （PrivDefault/PrivDtor/PrivCopy/PrivConvOp/AbstractProtCtor/NonTrivialDtor
// 等夹具）已迁至
// tests/cxx14/type_traits/type_traits_cxx14_class_matrix_test.cpp（C++14 严格
// std 对拍）。本文件只保留 C++98 可严格判定的基础类型/数组语言契约断言。

#include <gtest/gtest.h>

#include <cxx14/type_traits/type_traits.hpp>

// CONTRACT: type_traits:B01
// CONTRACT: type_traits:B04
// CONTRACT: type_traits:B07
// CONTRACT: type_traits:B10
TEST(TypeTraitsSpecialMember, SpecialMemberInvariantsAcrossFixtures)
{
  // 基础类型的特殊成员关系：trivial/nothrow ⇒ 可用。
  EXPECT_TRUE(cxx14::is_copy_constructible<int>::value);
  EXPECT_TRUE(cxx14::is_move_constructible<int>::value);
  EXPECT_TRUE(cxx14::is_copy_assignable<int>::value);
  EXPECT_TRUE(cxx14::is_move_assignable<int>::value);
  EXPECT_FALSE(cxx14::is_copy_assignable<const int>::value);
  EXPECT_TRUE(cxx14::is_nothrow_copy_constructible<int>::value);
  EXPECT_TRUE(cxx14::is_trivially_copy_constructible<int>::value);
}

// CONTRACT: type_traits:B01
// CONTRACT: type_traits:B04
TEST(TypeTraitsSpecialMember, ConstructibleInvariantsAcrossFixtures)
{
  EXPECT_TRUE(cxx14::is_constructible<int>::value);
  EXPECT_TRUE((cxx14::is_constructible<int, int>::value));
  EXPECT_FALSE((cxx14::is_constructible<int, void*>::value));
  EXPECT_FALSE((cxx14::is_constructible<int, int, int>::value));
  EXPECT_TRUE(cxx14::is_default_constructible<int>::value);
  EXPECT_FALSE(cxx14::is_default_constructible<int&>::value);
  // 引用绑定构造合法（std: is_constructible<int&, int&> == true）。
  EXPECT_TRUE((cxx14::is_constructible<int&, int&>::value));
}

// CONTRACT: type_traits:B13
// CONTRACT: type_traits:B16
// CONTRACT: type_traits:B19
TEST(TypeTraitsSpecialMember, AssignableInvariantsAcrossFixtures)
{
  EXPECT_TRUE((cxx14::is_assignable<int&, int>::value));
  EXPECT_TRUE((cxx14::is_assignable<int&, const int&>::value));
  EXPECT_FALSE((cxx14::is_assignable<int, int>::value));
  EXPECT_FALSE((cxx14::is_assignable<int&, void*>::value));
  EXPECT_TRUE(cxx14::is_move_assignable<int>::value);
}

// CONTRACT: type_traits:B22
// CONTRACT: type_traits:B23
// CONTRACT: type_traits:B24
TEST(TypeTraitsSpecialMember, BoundedArrayTrivialDestructibleRecurses)
{
  // 有界数组按元素递归：基础类型数组可析构且平凡/不抛。
  EXPECT_TRUE(cxx14::is_destructible<int>::value);
  EXPECT_TRUE(cxx14::is_destructible<int[2][3]>::value);
  EXPECT_TRUE((cxx14::is_destructible<int[2][3]>::value));
  EXPECT_TRUE(cxx14::is_trivially_destructible<int[2][3]>::value);
  EXPECT_TRUE(cxx14::is_nothrow_destructible<int[2][3]>::value);
  EXPECT_TRUE(cxx14::is_trivially_destructible<int*>::value);
}
