// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/cstddef.hpp>

#include <cstddef>

namespace
{

struct align_probe
{
  char prefix;
  cxx14::max_align_t value;
};

struct align_probe_pointer
{
  char prefix;
  void *value;
};

struct offset_probe
{
  char first;
  int second;
  long third;
  double fourth;
};

}

namespace cstddef_odr98
{

cxx14::max_align_t *max_align_identity_tu2(cxx14::max_align_t *p);
cxx14::size_t *size_identity_tu2(cxx14::size_t *p);
cxx14::ptrdiff_t *diff_identity_tu2(cxx14::ptrdiff_t *p);
::size_t *host_size_identity_tu2(::size_t *p);
::ptrdiff_t *host_diff_identity_tu2(::ptrdiff_t *p);
::size_t max_align_sizeof_tu2();
::size_t max_align_member_offset_tu2();
::size_t offsetof_second_tu2();
::size_t offsetof_third_tu2();
::size_t offsetof_fourth_tu2();

}

TEST(CstddefOdrLink, SizeAndDifferenceAliasesMatchHostAcrossTUs)
{
  cxx14::size_t lib_from_host = 0;
  ::size_t *host_view = cstddef_odr98::host_size_identity_tu2(&lib_from_host);
  EXPECT_EQ(&lib_from_host, host_view);

  ::size_t host_size = 0;
  cxx14::size_t *lib_view = cstddef_odr98::size_identity_tu2(&host_size);
  EXPECT_EQ(&host_size, lib_view);

  cxx14::ptrdiff_t lib_diff = 0;
  ::ptrdiff_t *host_diff_view =
      cstddef_odr98::host_diff_identity_tu2(&lib_diff);
  EXPECT_EQ(&lib_diff, host_diff_view);

  ::ptrdiff_t host_diff = 0;
  cxx14::ptrdiff_t *lib_diff_view =
      cstddef_odr98::diff_identity_tu2(&host_diff);
  EXPECT_EQ(&host_diff, lib_diff_view);

  EXPECT_EQ(sizeof(::size_t), sizeof(cxx14::size_t));
  EXPECT_EQ(sizeof(::ptrdiff_t), sizeof(cxx14::ptrdiff_t));
  EXPECT_TRUE(static_cast<cxx14::size_t>(-1) > 0);
  EXPECT_TRUE(static_cast<cxx14::ptrdiff_t>(-1) < 0);
}

TEST(CstddefOdrLink, MaxAlignEntityAndLayoutAgreeAcrossTUs)
{
  cxx14::max_align_t object = cxx14::max_align_t();
  cxx14::max_align_t *same =
      cstddef_odr98::max_align_identity_tu2(&object);
  EXPECT_EQ(&object, same);

  EXPECT_EQ(sizeof(cxx14::max_align_t),
            cstddef_odr98::max_align_sizeof_tu2());

  const ::size_t alignment = offsetof(align_probe, value);
  EXPECT_GT(alignment, 0u);
  EXPECT_EQ(alignment, cstddef_odr98::max_align_member_offset_tu2());
  EXPECT_GE(alignment, offsetof(align_probe_pointer, value));
  EXPECT_EQ(0u, sizeof(cxx14::max_align_t) % alignment);
}

TEST(CstddefOdrLink, OffsetofMacroAgreesAcrossTUs)
{
  const ::size_t second = offsetof(offset_probe, second);
  const ::size_t third = offsetof(offset_probe, third);
  const ::size_t fourth = offsetof(offset_probe, fourth);

  EXPECT_EQ(second, cstddef_odr98::offsetof_second_tu2());
  EXPECT_EQ(third, cstddef_odr98::offsetof_third_tu2());
  EXPECT_EQ(fourth, cstddef_odr98::offsetof_fourth_tu2());
  EXPECT_LT(second, third);
  EXPECT_LT(third, fourth);
  EXPECT_LT(fourth, sizeof(offset_probe));
}

TEST(CstddefOdrLink, DifferentHostIncludeOrdersAgreeAcrossTUs)
{
  EXPECT_EQ(sizeof(cxx14::max_align_t),
            cstddef_odr98::max_align_sizeof_tu2());
  EXPECT_EQ(offsetof(align_probe, value),
            cstddef_odr98::max_align_member_offset_tu2());
  EXPECT_EQ(offsetof(offset_probe, fourth),
            cstddef_odr98::offsetof_fourth_tu2());

  cxx14::size_t value = 7;
  ::size_t *roundtrip = cstddef_odr98::host_size_identity_tu2(&value);
  EXPECT_EQ(&value, roundtrip);
  EXPECT_EQ(static_cast< ::size_t>(7), *roundtrip);
}
