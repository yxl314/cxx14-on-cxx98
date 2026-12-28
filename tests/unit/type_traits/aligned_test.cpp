// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/type_traits/type_traits.hpp>

#include "unit/type_traits/support_type_traits_fixtures.hpp"

namespace
{

::std::size_t address_of(const void* pointer)
{
  return reinterpret_cast< ::std::size_t>(pointer);
}

}

TEST(TypeTraitsAligned, AlignedStorageSatisfiesSizeAndAlignment)
{
  typedef cxx14::aligned_storage<8, 8>::type storage_8_8;
  typedef cxx14::aligned_storage<3, 2>::type storage_3_2;
  typedef cxx14::aligned_storage<16, 16>::type storage_16_16;
  typedef cxx14::aligned_storage<4>::type storage_4_default;

  storage_8_8 eight;
  storage_3_2 three;
  storage_16_16 sixteen;

  EXPECT_EQ(0UL, static_cast<unsigned long>(address_of(&eight) % 8));
  EXPECT_EQ(0UL, static_cast<unsigned long>(address_of(&three) % 2));
  EXPECT_EQ(0UL, static_cast<unsigned long>(address_of(&sixteen) % 16));
  EXPECT_TRUE(sizeof(storage_8_8) >= 8);
  EXPECT_TRUE(sizeof(storage_3_2) >= 3);
  EXPECT_TRUE(sizeof(storage_4_default) >= 4);
}

TEST(TypeTraitsAligned, AlignedUnionSizeAndAlignment)
{
  typedef cxx14::aligned_union<0, int>::type union_int;
  typedef cxx14::aligned_union<0, char, double>::type union_double;
  typedef cxx14::aligned_union<16, char>::type union_at_least_16;
  typedef cxx14::aligned_union<0, char, short, int, long, float, double,
                               void*, int*>::type union_eight;

  union_double value;
  const ::std::size_t align = cxx14::aligned_union<0, char, double>::
      alignment_value;
  EXPECT_EQ(0UL, static_cast<unsigned long>(address_of(&value) % align));
  EXPECT_TRUE(sizeof(union_int) >= sizeof(int));
  EXPECT_TRUE(sizeof(union_eight) >= sizeof(double));
  EXPECT_TRUE(sizeof(union_at_least_16) >= 16);
}

TEST(TypeTraitsAligned, AlignmentOf)
{

  int integer = 0;
  static double real = 0.0;
  EXPECT_EQ(0UL, static_cast<unsigned long>(
                     address_of(&integer) % cxx14::alignment_of<int>::value));
  EXPECT_EQ(0UL, static_cast<unsigned long>(
                     address_of(&real) % cxx14::alignment_of<double>::value));
  EXPECT_EQ(1UL, static_cast<unsigned long>(
                     cxx14::alignment_of<char>::value));
  EXPECT_EQ(0UL, static_cast<unsigned long>(
                     sizeof(double) % cxx14::alignment_of<double>::value));
  EXPECT_LE(static_cast<unsigned long>(cxx14::alignment_of<long double>::value),
            static_cast<unsigned long>(sizeof(long double)));
}
