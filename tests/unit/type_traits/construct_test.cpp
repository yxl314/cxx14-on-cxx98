// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// type_traits 单元测试 · 构造族（[meta.unary.prop] B01–B12）
//
// 契约行：B01 is_constructible、B02 is_trivially_constructible、
// B03 is_nothrow_constructible、B04 is_default_constructible、
// B05 is_trivially_default_constructible、B06 is_nothrow_default_constructible、
// B07 is_copy_constructible、B08 is_trivially_copy_constructible、
// B09 is_nothrow_copy_constructible、B10 is_move_constructible、
// B11 is_trivially_move_constructible、B12 is_nothrow_move_constructible。
//
// B 类边界（契约 §2.2）：无内建老编译器对「多实参类构造」保守假阴性、
// 私有/删除形态假阳性；测试只断言跨编译器稳定的值，并用「同一实现族的
// 两个接口必须一致」的关系覆盖近似档（不硬编码内建可达性）。
// C++98 单一语义：move_constructible 与 copy_constructible 同值（B10/B12）。

#include <gtest/gtest.h>

#include <cxx14/type_traits/type_traits.hpp>

// CONTRACT: type_traits:B01
TEST(TypeTraitsConstruct, IsConstructible)
{
  // 类/枚举/函数形态的类类型精确路径断言已迁至
  // tests/cxx14/type_traits/type_traits_cxx14_class_matrix_test.cpp，
  // 本文件只保留 C++98 可严格判定的基础类型断言（铁面测试规范）。
  // 2~8 元定长特化：整型没有多实参构造（保守方向：假）。

  EXPECT_TRUE(cxx14::is_constructible<int>::value);
  EXPECT_TRUE((cxx14::is_constructible<int, int>::value));
  EXPECT_TRUE((cxx14::is_constructible<int, double>::value));
  EXPECT_FALSE((cxx14::is_constructible<int, void*>::value));
  EXPECT_FALSE((cxx14::is_constructible<int, int, int>::value));
}

// CONTRACT: type_traits:B02
TEST(TypeTraitsConstruct, IsTriviallyConstructible)
{
  // 1 元拷贝形态（const T&）在有无内建的所有档位下都被识别（契约 B02 边界）。

  EXPECT_TRUE(cxx14::is_trivially_constructible<int>::value);
  EXPECT_TRUE(
      (cxx14::is_trivially_constructible<int, const int&>::value));
  EXPECT_FALSE((cxx14::is_trivially_constructible<int, int, int>::value));
}

// CONTRACT: type_traits:B03
TEST(TypeTraitsConstruct, IsNothrowConstructible)
{
  // 1 元拷贝形态在所有档位下由经典 __has_nothrow_* 覆盖（契约 B03 边界）。

  EXPECT_TRUE(cxx14::is_nothrow_constructible<int>::value);
  EXPECT_TRUE((cxx14::is_nothrow_constructible<int, const int&>::value));
  EXPECT_FALSE((cxx14::is_nothrow_constructible<int, void*>::value));
}

// CONTRACT: type_traits:B04
TEST(TypeTraitsConstruct, IsDefaultConstructible)
{

  EXPECT_TRUE(cxx14::is_default_constructible<int>::value);
  EXPECT_FALSE(cxx14::is_default_constructible<int&>::value);
}

// CONTRACT: type_traits:B05
TEST(TypeTraitsConstruct, IsTriviallyDefaultConstructible)
{

  EXPECT_TRUE(cxx14::is_trivially_default_constructible<int>::value);
}

// CONTRACT: type_traits:B06
TEST(TypeTraitsConstruct, IsNothrowDefaultConstructible)
{

  EXPECT_TRUE(cxx14::is_nothrow_default_constructible<int>::value);
}

// CONTRACT: type_traits:B07
TEST(TypeTraitsConstruct, IsCopyConstructible)
{

  // std 定义：is_copy_constructible<T> == is_constructible<T, const T&>。
  // 同一实现族的两个接口必须同值（覆盖 §2.2 #2 的近似档，不锁死档位）。

  EXPECT_TRUE(cxx14::is_copy_constructible<int>::value);
  EXPECT_FALSE(cxx14::is_copy_constructible<void>::value);
  EXPECT_EQ(cxx14::is_copy_constructible<int>::value,
            (cxx14::is_constructible<int, const int&>::value));
}

// CONTRACT: type_traits:B08
TEST(TypeTraitsConstruct, IsTriviallyCopyConstructible)
{

  EXPECT_TRUE(cxx14::is_trivially_copy_constructible<int>::value);
}

// CONTRACT: type_traits:B09
TEST(TypeTraitsConstruct, IsNothrowCopyConstructible)
{

  EXPECT_TRUE(cxx14::is_nothrow_copy_constructible<int>::value);
}

// CONTRACT: type_traits:B10
// CONTRACT: type_traits:B12
TEST(TypeTraitsConstruct, MoveConstructibleFollowsCopyBoundary)
{
  // C++98 单一语义：无移动构造，「移动即拷贝」（契约 B10/B12 边界）。

  EXPECT_TRUE(cxx14::is_move_constructible<int>::value);
  EXPECT_TRUE(cxx14::is_nothrow_move_constructible<int>::value);
}

// CONTRACT: type_traits:B11
TEST(TypeTraitsConstruct, TriviallyMoveConstructibleFollowsTrivialCopy)
{

  EXPECT_TRUE(cxx14::is_trivially_move_constructible<int>::value);
}
