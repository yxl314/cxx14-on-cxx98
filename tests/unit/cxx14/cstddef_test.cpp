// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/cstddef.hpp>

#include "unit/cxx14/support_cstddef.hpp"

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

struct align_probe_long_double
{
  char prefix;
  long double value;
};

struct align_probe_pointer
{
  char prefix;
  void *value;
};

struct align_probe_function
{
  char prefix;
  void (*value)();
};

struct align_probe_max_align
{
  char prefix;
  cxx14::max_align_t value;
};

struct offset_probe
{
  char first;
  long second;
  double third;
};

}

TEST(Cstddef, SizeAndDifferenceTypesMatchHost)
{
  EXPECT_EQ(sizeof(::size_t), sizeof(cxx14::size_t));
  EXPECT_EQ(sizeof(::ptrdiff_t), sizeof(cxx14::ptrdiff_t));

  EXPECT_TRUE(static_cast<cxx14::size_t>(-1) > 0);
  EXPECT_TRUE(static_cast<cxx14::ptrdiff_t>(-1) < 0);

  cxx14::size_t count = 0;
  EXPECT_EQ(0u, (unsigned)count);
}

TEST(Cstddef, MaxAlignTypeHasGreatestScalarAlignment)
{
  cxx14::max_align_t first = cxx14::max_align_t();
  cxx14::max_align_t second = first;
  (void)second;

  EXPECT_GE(sizeof(cxx14::max_align_t), sizeof(long double));

  EXPECT_GE(offsetof(align_probe_max_align, value),
            offsetof(align_probe_long_double, value));
  EXPECT_GE(offsetof(align_probe_max_align, value),
            offsetof(align_probe_pointer, value));
  EXPECT_GE(offsetof(align_probe_max_align, value),
            offsetof(align_probe_function, value));
  EXPECT_GE(offsetof(align_probe_long_double, value), 1u);
}

TEST(Cstddef, OffsetofIsForwardedFromHost)
{
  EXPECT_EQ(0u, (unsigned)offsetof(offset_probe, first));
  EXPECT_GT(offsetof(offset_probe, second), 0u);
  EXPECT_GE(offsetof(offset_probe, third), offsetof(offset_probe, second));
  EXPECT_LE(sizeof(offset_probe),
            offsetof(offset_probe, third) + sizeof(double));
}

TEST(Cstddef, CoexistsWithHostCstddefHeaderInBothOrders)
{
  EXPECT_EQ(1, cxx14_test_cstddef::host_header_first_probe());
  EXPECT_EQ(1, cxx14_test_cstddef::lib_header_first_probe());
}
