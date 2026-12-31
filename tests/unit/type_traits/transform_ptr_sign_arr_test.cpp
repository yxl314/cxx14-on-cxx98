// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/type_traits/type_traits.hpp>

#include "unit/type_traits/support_type_traits_fixtures.hpp"

TEST(TypeTraitsTransformPointer, RemovePointer)
{
  ttfix::static_check<cxx14::is_same<
      cxx14::remove_pointer<int*>::type, int>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::remove_pointer<const int*>::type, const int>::value>();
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
  ttfix::static_check<cxx14::is_same<
      cxx14::make_signed<const int>::type, const int>::value>();
  ttfix::static_check<cxx14::is_same<
      cxx14::make_signed<volatile unsigned int>::type, volatile int>::value>();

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
