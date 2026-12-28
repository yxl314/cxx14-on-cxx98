// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cstddef>
#include <new>

#include <cxx14/cstddef.hpp>

namespace
{

template <typename A, typename B>
struct same_type
{
  enum { value = 0 };
};

template <typename A>
struct same_type<A, A>
{
  enum { value = 1 };
};

cxx14::size_t take_value(cxx14::size_t value) { return value; }
const cxx14::size_t& take_const_ref(const cxx14::size_t& value) { return value; }
cxx14::size_t& take_lvalue_ref(cxx14::size_t& value) { return value; }
cxx14::ptrdiff_t take_ptrdiff_value(cxx14::ptrdiff_t value) { return value; }

cxx14::size_t& size_ref_identity(cxx14::size_t& value) { return value; }
cxx14::max_align_t& max_align_ref_identity(cxx14::max_align_t& value)
{ return value; }
const cxx14::max_align_t& max_align_const_ref_identity(
    const cxx14::max_align_t& value)
{ return value; }

struct offset_holder
{
  char first;
  long second;
  double third;
};

struct align_holder
{
  char prefix;
  cxx14::max_align_t value;
};

}

TEST(CstddefRef, SizeAndDifferenceTypesAreHostTypes)
{
  EXPECT_EQ(sizeof(::size_t), sizeof(cxx14::size_t));
  EXPECT_EQ(sizeof(::ptrdiff_t), sizeof(cxx14::ptrdiff_t));
  EXPECT_LT(cxx14::ptrdiff_t(-1), cxx14::ptrdiff_t(0));
  EXPECT_GT(cxx14::size_t(-1), cxx14::size_t(0));
}

TEST(CstddefRef, SizeTypesReferenceBinding)
{
  cxx14::size_t value = 5;
  cxx14::size_t host_value = 6;

  cxx14::size_t& ref = value;
  const cxx14::size_t& const_ref = value;
  cxx14::size_t& host_ref = host_value;
  EXPECT_EQ(&value, &ref);
  EXPECT_EQ(&value, &const_ref);
  EXPECT_EQ(&host_value, &host_ref);
  EXPECT_EQ(5u, static_cast<cxx14::size_t>(ref));
  EXPECT_EQ(6u, static_cast<cxx14::size_t>(host_ref));

  cxx14::size_t values[3] = { 7, 8, 9 };
  cxx14::size_t& element = values[1];
  cxx14::size_t* pointer = values;
  EXPECT_EQ(&values[1], &element);
  EXPECT_EQ(&values[2], pointer + 2);
  element = 80;
  EXPECT_EQ(80u, static_cast<cxx14::size_t>(values[1]));
}

TEST(CstddefRef, SizeTypesValueCategoryArguments)
{
  cxx14::size_t lvalue = 4;
  const cxx14::size_t const_lvalue = 5;

  EXPECT_EQ(4u, static_cast<cxx14::size_t>(take_value(lvalue)));
  EXPECT_EQ(5u, static_cast<cxx14::size_t>(take_value(const_lvalue)));
  EXPECT_EQ(6u, static_cast<cxx14::size_t>(take_value(cxx14::size_t(6))));
  EXPECT_EQ(4u, static_cast<cxx14::size_t>(take_const_ref(lvalue)));
  EXPECT_EQ(6u, static_cast<cxx14::size_t>(take_const_ref(cxx14::size_t(6))));
  EXPECT_EQ(&lvalue, &take_lvalue_ref(lvalue));
  EXPECT_EQ(-7, static_cast<int>(take_ptrdiff_value(cxx14::ptrdiff_t(-7))));

  EXPECT_EQ(&lvalue, &size_ref_identity(lvalue));
  size_ref_identity(lvalue) = 40;
  EXPECT_EQ(40u, static_cast<cxx14::size_t>(lvalue));
}

TEST(CstddefRef, PtrdiffReferenceAndValueCategories)
{
  cxx14::ptrdiff_t difference = -9;
  const cxx14::ptrdiff_t const_difference = 12;
  cxx14::ptrdiff_t& ref = difference;
  EXPECT_EQ(&difference, &ref);
  EXPECT_EQ(-9, static_cast<int>(ref));
  EXPECT_EQ(12, static_cast<int>(const_difference));
  EXPECT_EQ(12, static_cast<int>(cxx14::ptrdiff_t(12)));
  ref = -10;
  EXPECT_EQ(-10, static_cast<int>(difference));
}

TEST(CstddefRef, MaxAlignReferenceBinding)
{
  cxx14::max_align_t object;
  cxx14::max_align_t& ref = max_align_ref_identity(object);
  const cxx14::max_align_t& const_ref = max_align_const_ref_identity(object);
  EXPECT_EQ(&object, &ref);
  EXPECT_EQ(&object, &const_ref);

  const cxx14::max_align_t& temporary_ref = cxx14::max_align_t();
  EXPECT_EQ(sizeof(cxx14::max_align_t), sizeof(temporary_ref));

  cxx14::max_align_t array[2];
  cxx14::max_align_t& element = array[1];
  EXPECT_EQ(&array[1], &element);
}

TEST(CstddefRef, MaxAlignAggregateAndPointerForms)
{
  cxx14::max_align_t zero = cxx14::max_align_t();
  cxx14::max_align_t aggregate = {0, 0, 0, 0};
  EXPECT_EQ(sizeof(cxx14::max_align_t), sizeof(zero));
  EXPECT_EQ(sizeof(cxx14::max_align_t), sizeof(aggregate));

  cxx14::max_align_t array[3];
  cxx14::max_align_t* pointer = array;
  EXPECT_EQ(&array[0], pointer);
  EXPECT_EQ(&array[2], pointer + 2);

  // 2.0.0 P5（centos6 -m32 实测）：max_align_t 的口径是【对齐】下限，与
  // long double 的 12 字节【尺寸】无关（i386 align=4/size=12，旧断言必红，
  // 64 位通过属 16>=16 巧合）；正确比较对象是标量对齐需求（三编译器通用
  // 内建 __alignof）。同前 cstddef_const_test 的 MaxAlign 修复同一批。
  EXPECT_GE(offsetof(align_holder, value), __alignof(long double));
  EXPECT_GE(offsetof(align_holder, value), __alignof(void*));
}

TEST(CstddefRef, OffsetofResultValueCategories)
{
  const cxx14::size_t second = offsetof(offset_holder, second);
  const cxx14::size_t third = offsetof(offset_holder, third);

  const cxx14::size_t& ref = offsetof(offset_holder, second);
  EXPECT_EQ(second, ref);
  EXPECT_GT(second, 0u);
  EXPECT_GE(third, second);
  EXPECT_EQ(offsetof(offset_holder, third) + sizeof(double),
            third + sizeof(double));
}

TEST(CstddefRef, CvReferenceBinding)
{
  cxx14::size_t value = 3;
  const cxx14::size_t const_value = 4;
  volatile cxx14::size_t volatile_value = 5;

  cxx14::size_t& ref = value;
  const cxx14::size_t& const_ref = const_value;
  volatile cxx14::size_t& volatile_ref = volatile_value;
  const volatile cxx14::size_t& cv_ref = volatile_value;
  EXPECT_EQ(&value, &ref);
  EXPECT_EQ(&const_value, &const_ref);
  EXPECT_TRUE(&volatile_value == &volatile_ref);
  EXPECT_TRUE(&volatile_value == &cv_ref);
}

TEST(CstddefRef, ReferenceSizeProperties)
{
  EXPECT_EQ(sizeof(cxx14::size_t), sizeof(cxx14::size_t&));
  EXPECT_EQ(sizeof(cxx14::ptrdiff_t), sizeof(cxx14::ptrdiff_t&));
  EXPECT_EQ(sizeof(cxx14::max_align_t), sizeof(cxx14::max_align_t&));
  EXPECT_EQ(sizeof(cxx14::max_align_t),
            sizeof(const cxx14::max_align_t&));
}
