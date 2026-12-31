// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/type_traits/type_traits.hpp>

namespace
{

enum hunt_r2_enum_a
{
	hunt_r2_a0,
	hunt_r2_a1
};

enum hunt_r2_enum_b
{
	hunt_r2_b0
};

TEST(RegressionTypeTraitsR2CommonTypeEnum, EnumWithIntegerOperandIsIntegerType)
{
	typedef cxx14::common_type<hunt_r2_enum_a, long>::type with_long;
	typedef cxx14::common_type<hunt_r2_enum_a, unsigned long>::type with_ulong;
	typedef cxx14::common_type<hunt_r2_enum_a, int>::type with_int;
	typedef cxx14::common_type<const hunt_r2_enum_a&, long>::type with_cref;

	EXPECT_TRUE((cxx14::is_same<with_long, long>::value));
	EXPECT_TRUE((cxx14::is_same<with_ulong, unsigned long>::value));
	EXPECT_TRUE((cxx14::is_same<with_int, int>::value));
	EXPECT_TRUE((cxx14::is_same<with_cref, long>::value));
}

TEST(RegressionTypeTraitsR2CommonTypeEnum, EnumWithFloatingOperandIsFloatingType)
{
	typedef cxx14::common_type<hunt_r2_enum_a, double>::type with_double;
	typedef cxx14::common_type<hunt_r2_enum_a, float>::type with_float;

	EXPECT_TRUE((cxx14::is_same<with_double, double>::value));
	EXPECT_TRUE((cxx14::is_same<with_float, float>::value));
}

TEST(RegressionTypeTraitsR2CommonTypeEnum, EnumWithItselfKeepsEnumType)
{
	typedef cxx14::common_type<hunt_r2_enum_a, hunt_r2_enum_a>::type with_self;

	EXPECT_TRUE((cxx14::is_same<with_self, hunt_r2_enum_a>::value));
}

}
