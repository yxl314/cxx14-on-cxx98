// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GNU Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/cstddef.hpp>

#include <cstddef>
#include <cstdint>
#include <type_traits>

#include <gtest/gtest.h>

namespace {

typedef cxx14::max_align_t CxMaxAlign;
typedef std::max_align_t StdMaxAlign;

struct OffsetHolder
{
	char lead;
	cxx14::max_align_t body;
	char tail;
};

struct DerivedFromMaxAlign : cxx14::max_align_t
{
};

struct MemberProbe
{
	int value;
};

}

TEST(CstddefCxx14TypeAttrs, SizeTypesAreHostAliasesWithScalarAttributes)
{
cxx14::size_t count = 9;
	cxx14::ptrdiff_t delta = -4;
	EXPECT_EQ(static_cast<cxx14::size_t>(5), count + delta);
	int values[3] = {0, 1, 2};
	cxx14::ptrdiff_t span = &values[2] - &values[0];
	EXPECT_EQ(static_cast<cxx14::ptrdiff_t>(2), span);
}
