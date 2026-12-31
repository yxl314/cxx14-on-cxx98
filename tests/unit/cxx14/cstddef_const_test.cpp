// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cstddef>
#include <new>

#include <cxx14/cstddef.hpp>
#include <cxx14/type_traits/type_traits.hpp>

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

struct align_probe_max_align
{
  char prefix;
  cxx14::max_align_t value;
};

struct align_probe_long_double
{
  char prefix;
  long double value;
};

struct align_probe_double
{
  char prefix;
  double value;
};

struct align_probe_data_pointer
{
  char prefix;
  void *value;
};

struct align_probe_function_pointer
{
  char prefix;
  void (*value)();
};

struct align_probe_member_object_pointer
{
  char prefix;
  int align_probe_max_align::*value;
};

struct align_probe_member_function_pointer
{
  char prefix;
  int (align_probe_max_align::*value)();
};

struct offset_probe_with_max_align
{
  char first;
  cxx14::max_align_t aligned;
  double last;
};

}

TEST(CstddefConst, SizeAndPtrdiffAreHostTypesWithCvIdentity)
{
  EXPECT_TRUE((bool)(same_type<cxx14::size_t, ::size_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::ptrdiff_t, ::ptrdiff_t>::value));

  EXPECT_TRUE((bool)(same_type<const cxx14::size_t, const ::size_t>::value));
  EXPECT_TRUE((bool)(same_type<volatile cxx14::size_t, volatile ::size_t>::value));
  EXPECT_TRUE((bool)(same_type<const volatile cxx14::size_t,
                               const volatile ::size_t>::value));
  EXPECT_TRUE((bool)(same_type<const cxx14::ptrdiff_t,
                               const ::ptrdiff_t>::value));

  EXPECT_TRUE((bool)(cxx14::is_const<const cxx14::size_t>::value));
  EXPECT_FALSE((bool)(cxx14::is_volatile<const cxx14::size_t>::value));
  EXPECT_TRUE((bool)(cxx14::is_volatile<volatile cxx14::ptrdiff_t>::value));
  EXPECT_TRUE((bool)(cxx14::is_same<
                     cxx14::remove_cv<const volatile cxx14::size_t>::type,
                     cxx14::size_t>::value));
  EXPECT_TRUE((bool)(cxx14::is_same<
                     cxx14::add_const<cxx14::ptrdiff_t>::type,
                     const cxx14::ptrdiff_t>::value));
}

TEST(CstddefConst, ConstSizeAndPtrdiffUsable)
{
  const cxx14::size_t size = sizeof(double);
  const cxx14::ptrdiff_t difference = -1;
  const cxx14::size_t copied_size = size;
  const cxx14::ptrdiff_t copied_difference = difference;

  EXPECT_EQ(sizeof(double), copied_size);
  EXPECT_EQ(-1, copied_difference);
  EXPECT_TRUE(size > 0);
  EXPECT_TRUE(difference < 0);
  EXPECT_EQ(static_cast<cxx14::size_t>(-1),
            static_cast<cxx14::size_t>(static_cast<cxx14::ptrdiff_t>(-1)));

  const cxx14::size_t &size_ref = size;
  EXPECT_EQ(size, size_ref);

  volatile cxx14::size_t volatile_size = 0;
  (void)volatile_size;
}

TEST(CstddefConst, MaxAlignTypeIsPodAndConstUsable)
{
  const cxx14::max_align_t constant_value = cxx14::max_align_t();
  cxx14::max_align_t copy = constant_value;
  const cxx14::max_align_t &constant_ref = constant_value;
  (void)copy;
  (void)constant_ref;

  EXPECT_TRUE((bool)(cxx14::is_trivial<cxx14::max_align_t>::value));
  EXPECT_TRUE((bool)(cxx14::is_standard_layout<cxx14::max_align_t>::value));
  EXPECT_TRUE((bool)(cxx14::is_trivially_copyable<cxx14::max_align_t>::value));
  EXPECT_TRUE((bool)(cxx14::is_trivially_default_constructible<
                     cxx14::max_align_t>::value));
  EXPECT_FALSE((bool)(cxx14::is_empty<cxx14::max_align_t>::value));

  EXPECT_TRUE((bool)(cxx14::is_const<const cxx14::max_align_t>::value));
  EXPECT_TRUE((bool)(cxx14::is_volatile<volatile cxx14::max_align_t>::value));
  EXPECT_TRUE((bool)(cxx14::is_same<
                     cxx14::remove_cv<const volatile cxx14::max_align_t>::type,
                     cxx14::max_align_t>::value));

  EXPECT_GE(sizeof(cxx14::max_align_t), sizeof(long double));
}

TEST(CstddefConst, MaxAlignAlignmentAtLeastEveryScalar)
{
  const cxx14::size_t max_align = offsetof(align_probe_max_align, value);

  EXPECT_GE(max_align, offsetof(align_probe_long_double, value));
  EXPECT_GE(max_align, offsetof(align_probe_double, value));
  EXPECT_GE(max_align, offsetof(align_probe_data_pointer, value));
  EXPECT_GE(max_align, offsetof(align_probe_function_pointer, value));
  EXPECT_GE(max_align, offsetof(align_probe_member_object_pointer, value));
  EXPECT_GE(max_align, offsetof(align_probe_member_function_pointer, value));
  EXPECT_GE(max_align, 1u);

  EXPECT_EQ(0u, sizeof(cxx14::max_align_t) % max_align);

  EXPECT_GE(offsetof(offset_probe_with_max_align, aligned),
            offsetof(align_probe_long_double, value));
  EXPECT_GE(offsetof(offset_probe_with_max_align, last),
            offsetof(offset_probe_with_max_align, aligned));
  EXPECT_LE(sizeof(offset_probe_with_max_align),
            offsetof(offset_probe_with_max_align, last) + sizeof(double) + max_align);
}

TEST(CstddefConst, MaxAlignObjectAddressSatisfiesAbiAlignment)
{
  cxx14::max_align_t* buffer = new cxx14::max_align_t[2];
  const cxx14::size_t max_align = offsetof(align_probe_max_align, value);
  const cxx14::size_t long_double_align = offsetof(align_probe_long_double, value);

  EXPECT_EQ(0u, reinterpret_cast<cxx14::size_t>(&buffer[0]) % max_align);
  EXPECT_EQ(0u, reinterpret_cast<cxx14::size_t>(&buffer[1]) % max_align);
  EXPECT_EQ(0u, reinterpret_cast<cxx14::size_t>(&buffer[0]) % long_double_align);
  EXPECT_EQ(0u, (reinterpret_cast<cxx14::size_t>(&buffer[1])
                 - reinterpret_cast<cxx14::size_t>(&buffer[0])) % max_align);

  long double *aligned_storage =
      new (static_cast<void *>(&buffer[0])) long double(1.5L);
  EXPECT_EQ(1.5L, *aligned_storage);
  delete[] buffer;

  static const cxx14::max_align_t const_buffer[2] = {
      cxx14::max_align_t(), cxx14::max_align_t()};
  EXPECT_EQ(0u, reinterpret_cast<cxx14::size_t>(&const_buffer[0]) % max_align);
}

TEST(CstddefConst, OffsetofForwardedWorksOnConstQualifiedStruct)
{
  offset_probe_with_max_align object;
  object.first = 0;
  const offset_probe_with_max_align &const_object = object;

  EXPECT_GE(reinterpret_cast<const char *>(&const_object.aligned)
                - reinterpret_cast<const char *>(&const_object),
            0);
  EXPECT_EQ(static_cast<cxx14::size_t>(offsetof(offset_probe_with_max_align, first)),
            0u);

  void *null_pointer = NULL;
  EXPECT_TRUE(null_pointer == 0);
}
