// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// type_traits 单元测试 · 指针 / 符号 / 数组变换
//
// 契约行：A40–A41（[meta.trans.ptr]：remove_pointer / add_pointer）、
// A42–A43（[meta.trans.sign]：make_signed / make_unsigned）、
// A44–A45（[meta.trans.arr]：remove_extent / remove_all_extents）。
// 只使用公开聚合头。wchar_t 的宽度/符号性由实现定义（BUG-TT-007）：只断言
// 「make_signed/unsigned 后符号性正确且宽度不变」这类跨平台稳定关系，
// 不硬编码 short/int（契约 §9）。

#include <gtest/gtest.h>

#include <cxx14/type_traits/type_traits.hpp>

#include "unit/type_traits/support_type_traits_fixtures.hpp"

// CONTRACT: type_traits:A40
TEST(TypeTraitsTransformPointer, RemovePointer)
{
  ttfix::static_check<cxx14::is_same<
      cxx14::remove_pointer<int*>::type, int>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::remove_pointer<const int*>::type, const int>::value>();
  // 指针自身的顶层 cv 被剥除。
  ttfix::static_check<cxx14::is_same<
      cxx14::remove_pointer<int* const>::type, int>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::remove_pointer<int**>::type, int*>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::remove_pointer<int>::type, int>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::remove_pointer<void*>::type, void>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::remove_pointer<void (*)()>::type, void ()>::value>();

  EXPECT_TRUE((cxx14::is_same<cxx14::remove_pointer<int*>::type, int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::remove_pointer<const int*>::type,
                              const int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::remove_pointer<int* const>::type,
                              int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::remove_pointer<int**>::type, int*>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::remove_pointer<int>::type, int>::value));
}

// CONTRACT: type_traits:A41
TEST(TypeTraitsTransformPointer, AddPointer)
{
  ttfix::static_check<cxx14::is_same<
      cxx14::add_pointer<int>::type, int*>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::add_pointer<int&>::type, int*>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::add_pointer<void>::type, void*>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::add_pointer<int*>::type, int**>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::add_pointer<const int>::type, const int*>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::add_pointer<void ()>::type, void (*)()>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::add_pointer<int[3]>::type, int (*)[3]>::value>();

  EXPECT_TRUE((cxx14::is_same<cxx14::add_pointer<int>::type, int*>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::add_pointer<int&>::type, int*>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::add_pointer<void>::type, void*>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::add_pointer<const int>::type,
                              const int*>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::add_pointer<void ()>::type,
                              void (*)()>::value));
}

// CONTRACT: type_traits:A42
TEST(TypeTraitsTransformSign, MakeSigned)
{
  ttfix::static_check<cxx14::is_same<
      cxx14::make_signed<int>::type, int>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::make_signed<unsigned int>::type, int>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::make_signed<short>::type, short>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::make_signed<unsigned short>::type, short>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::make_signed<unsigned char>::type, signed char>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::make_signed<char>::type, signed char>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::make_signed<long>::type, long>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::make_signed<unsigned long>::type, long>::value>();
  // cv 保留（std 语义）。
  ttfix::static_check<cxx14::is_same<
      cxx14::make_signed<const int>::type, const int>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::make_signed<volatile unsigned int>::type, volatile int>::value>();

  // wchar_t 的底层宽度实现定义：结果必须有符号且宽度不变。
  ttfix::static_check<
      cxx14::is_signed<cxx14::make_signed<wchar_t>::type>::value>();
  ttfix::static_check<
      sizeof(cxx14::make_signed<wchar_t>::type) == sizeof(wchar_t)>();

  EXPECT_TRUE((cxx14::is_same<cxx14::make_signed<int>::type, int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::make_signed<unsigned int>::type,
                              int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::make_signed<char>::type,
                              signed char>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::make_signed<const int>::type,
                              const int>::value));
  EXPECT_TRUE(cxx14::is_signed<cxx14::make_signed<wchar_t>::type>::value);
  EXPECT_EQ(sizeof(wchar_t), sizeof(cxx14::make_signed<wchar_t>::type));
}

// CONTRACT: type_traits:A43
TEST(TypeTraitsTransformSign, MakeUnsigned)
{
  ttfix::static_check<cxx14::is_same<
      cxx14::make_unsigned<int>::type, unsigned int>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::make_unsigned<unsigned int>::type, unsigned int>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::make_unsigned<signed char>::type, unsigned char>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::make_unsigned<char>::type, unsigned char>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::make_unsigned<short>::type, unsigned short>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::make_unsigned<const int>::type, const unsigned int>::value>();

  ttfix::static_check<
      cxx14::is_unsigned<cxx14::make_unsigned<wchar_t>::type>::value>();
  ttfix::static_check<
      sizeof(cxx14::make_unsigned<wchar_t>::type) == sizeof(wchar_t)>();

  EXPECT_TRUE((cxx14::is_same<cxx14::make_unsigned<int>::type,
                              unsigned int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::make_unsigned<signed char>::type,
                              unsigned char>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::make_unsigned<const int>::type,
                              const unsigned int>::value));
  EXPECT_TRUE(cxx14::is_unsigned<cxx14::make_unsigned<wchar_t>::type>::value);
  EXPECT_EQ(sizeof(wchar_t), sizeof(cxx14::make_unsigned<wchar_t>::type));
}

// CONTRACT: type_traits:A44
TEST(TypeTraitsTransformArray, RemoveExtent)
{
  ttfix::static_check<cxx14::is_same<
      cxx14::remove_extent<int[3]>::type, int>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::remove_extent<int[3][4]>::type, int[4]>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::remove_extent<int[]>::type, int>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::remove_extent<int>::type, int>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::remove_extent<const int[3]>::type, const int>::value>();

  EXPECT_TRUE((cxx14::is_same<cxx14::remove_extent<int[3]>::type, int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::remove_extent<int[3][4]>::type,
                              int[4]>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::remove_extent<int[]>::type, int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::remove_extent<int>::type, int>::value));
}

// CONTRACT: type_traits:A45
TEST(TypeTraitsTransformArray, RemoveAllExtents)
{
  ttfix::static_check<cxx14::is_same<
      cxx14::remove_all_extents<int[3][4]>::type, int>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::remove_all_extents<int[][4]>::type, int>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::remove_all_extents<int[2][3][4]>::type, int>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::remove_all_extents<int>::type, int>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::remove_all_extents<const int[2][3]>::type, const int>::value>();

  EXPECT_TRUE((cxx14::is_same<cxx14::remove_all_extents<int[3][4]>::type,
                              int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::remove_all_extents<int[][4]>::type,
                              int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::remove_all_extents<int[2][3][4]>::type,
                              int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::remove_all_extents<int>::type,
                              int>::value));
}
