// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/cstddef.hpp>

#include <cstddef>
#include <type_traits>

namespace
{

struct align_probe
{
  char prefix;
  cxx14::max_align_t value;
};

struct offset_probe
{
  char first;
  int second;
  long third;
  double fourth;
};

}

namespace cstddef_odr14
{

cxx14::max_align_t *max_align_identity_tu2(cxx14::max_align_t *p);
cxx14::size_t *size_identity_tu2(cxx14::size_t *p);
cxx14::ptrdiff_t *diff_identity_tu2(cxx14::ptrdiff_t *p);
std::size_t *host_size_identity_tu2(std::size_t *p);
std::ptrdiff_t *host_diff_identity_tu2(std::ptrdiff_t *p);
bool size_alias_is_std_tu2();
bool diff_alias_is_std_tu2();
bool max_align_is_pod_tu2();
std::size_t max_align_sizeof_tu2();
std::size_t max_align_alignof_tu2();
std::size_t max_align_member_offset_tu2();
std::size_t offsetof_second_tu2();
std::size_t offsetof_third_tu2();
std::size_t offsetof_fourth_tu2();

}

TEST(CstddefCxx14OdrLink, SizeAndDifferenceAliasesMatchStdAcrossTUs)
{
  EXPECT_TRUE((std::is_same<cxx14::size_t, std::size_t>::value));
  EXPECT_TRUE((std::is_same<cxx14::ptrdiff_t, std::ptrdiff_t>::value));
  EXPECT_TRUE(cstddef_odr14::size_alias_is_std_tu2());
  EXPECT_TRUE(cstddef_odr14::diff_alias_is_std_tu2());

  cxx14::size_t lib_from_host = 0;
  std::size_t *host_view =
      cstddef_odr14::host_size_identity_tu2(&lib_from_host);
  EXPECT_EQ(&lib_from_host, host_view);

  std::size_t host_size = 0;
  cxx14::size_t *lib_view = cstddef_odr14::size_identity_tu2(&host_size);
  EXPECT_EQ(&host_size, lib_view);

  cxx14::ptrdiff_t lib_diff = 0;
  std::ptrdiff_t *host_diff_view =
      cstddef_odr14::host_diff_identity_tu2(&lib_diff);
  EXPECT_EQ(&lib_diff, host_diff_view);

  std::ptrdiff_t host_diff = 0;
  cxx14::ptrdiff_t *lib_diff_view =
      cstddef_odr14::diff_identity_tu2(&host_diff);
  EXPECT_EQ(&host_diff, lib_diff_view);

  EXPECT_EQ(sizeof(std::size_t), sizeof(cxx14::size_t));
  EXPECT_EQ(sizeof(std::ptrdiff_t), sizeof(cxx14::ptrdiff_t));
  EXPECT_TRUE(static_cast<cxx14::size_t>(-1) > 0);
  EXPECT_TRUE(static_cast<cxx14::ptrdiff_t>(-1) < 0);
}

TEST(CstddefCxx14OdrLink, MaxAlignEntityAndLayoutAgreeAcrossTUs)
{
  cxx14::max_align_t object;
  cxx14::max_align_t *same =
      cstddef_odr14::max_align_identity_tu2(&object);
  EXPECT_EQ(&object, same);

  EXPECT_EQ(sizeof(cxx14::max_align_t),
            cstddef_odr14::max_align_sizeof_tu2());
  EXPECT_EQ(alignof(cxx14::max_align_t),
            cstddef_odr14::max_align_alignof_tu2());
  EXPECT_TRUE((std::is_pod<cxx14::max_align_t>::value));
  EXPECT_TRUE(cstddef_odr14::max_align_is_pod_tu2());
  EXPECT_GE(alignof(cxx14::max_align_t), alignof(std::max_align_t));

  const std::size_t alignment = offsetof(align_probe, value);
  EXPECT_EQ(alignment, cstddef_odr14::max_align_member_offset_tu2());
  EXPECT_EQ(0u, alignment % alignof(cxx14::max_align_t));
}

TEST(CstddefCxx14OdrLink, OffsetofMacroAgreesAcrossTUs)
{
  const std::size_t second = offsetof(offset_probe, second);
  const std::size_t third = offsetof(offset_probe, third);
  const std::size_t fourth = offsetof(offset_probe, fourth);

  EXPECT_EQ(second, cstddef_odr14::offsetof_second_tu2());
  EXPECT_EQ(third, cstddef_odr14::offsetof_third_tu2());
  EXPECT_EQ(fourth, cstddef_odr14::offsetof_fourth_tu2());
  EXPECT_LT(second, third);
  EXPECT_LT(third, fourth);
  EXPECT_LT(fourth, sizeof(offset_probe));
}

TEST(CstddefCxx14OdrLink, DifferentHostIncludeOrdersAgreeAcrossTUs)
{
  EXPECT_TRUE((std::is_same<cxx14::size_t, std::size_t>::value));
  EXPECT_TRUE((std::is_same<cxx14::ptrdiff_t, std::ptrdiff_t>::value));
  EXPECT_EQ(sizeof(cxx14::max_align_t),
            cstddef_odr14::max_align_sizeof_tu2());
  EXPECT_EQ(alignof(cxx14::max_align_t),
            cstddef_odr14::max_align_alignof_tu2());
  EXPECT_EQ(offsetof(align_probe, value),
            cstddef_odr14::max_align_member_offset_tu2());
  EXPECT_EQ(offsetof(offset_probe, fourth),
            cstddef_odr14::offsetof_fourth_tu2());

  cxx14::size_t value = 7;
  std::size_t *roundtrip = cstddef_odr14::host_size_identity_tu2(&value);
  EXPECT_EQ(&value, roundtrip);
  EXPECT_EQ(static_cast<std::size_t>(7), *roundtrip);
}
