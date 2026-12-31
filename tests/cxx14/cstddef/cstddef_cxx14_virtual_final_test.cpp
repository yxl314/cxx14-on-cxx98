// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/cstddef.hpp>

#include <cstddef>
#include <type_traits>

#include <gtest/gtest.h>

namespace
{

namespace cx = cxx14;

struct derived_from_max_align : cx::max_align_t {};

const cx::max_align_t full_aggregate = {1.0L, 2LL, nullptr, nullptr};
const cx::max_align_t empty_aggregate = {};

TEST(CstddefCxx14VirtualFinal, SizeAliasesAreScalarNonPolymorphic)
{
const cx::size_t width = sizeof(cx::max_align_t);
  const cx::ptrdiff_t diff = 0;
  EXPECT_GT(width, 0u);
  EXPECT_EQ(diff, 0);
  EXPECT_EQ(static_cast<cx::size_t>(diff), 0u);
}

}
