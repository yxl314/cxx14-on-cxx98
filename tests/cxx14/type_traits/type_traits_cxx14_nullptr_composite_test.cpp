// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/type_traits/type_traits.hpp>

#include <gtest/gtest.h>
#include <cstddef>
#include <type_traits>

#include "support_strict_checks.hpp"

namespace
{

enum std14_nullptr_enum
{
	std14_nullptr_e0
};

STRICT_VALUE_EQ(is_fundamental, std::nullptr_t);
STRICT_VALUE_EQ(is_fundamental, const std::nullptr_t);
STRICT_VALUE_EQ(is_fundamental, volatile std::nullptr_t);
STRICT_VALUE_EQ(is_fundamental, const volatile std::nullptr_t);
STRICT_VALUE_EQ(is_scalar, std::nullptr_t);
STRICT_VALUE_EQ(is_scalar, const std::nullptr_t);
STRICT_VALUE_EQ(is_scalar, const volatile std::nullptr_t);
STRICT_VALUE_EQ(is_compound, std::nullptr_t);
STRICT_VALUE_EQ(is_compound, const std::nullptr_t);
STRICT_VALUE_EQ(is_object, std::nullptr_t);
STRICT_VALUE_EQ(is_object, const std::nullptr_t);
STRICT_VALUE_EQ(is_arithmetic, std::nullptr_t);
STRICT_VALUE_EQ(is_integral, std::nullptr_t);
STRICT_VALUE_EQ(is_pointer, std::nullptr_t);
STRICT_VALUE_EQ(is_enum, std::nullptr_t);
STRICT_VALUE_EQ(is_void, std::nullptr_t);

STRICT_TYPE_EQ(common_type, std14_nullptr_enum, long);

TEST(TypeTraitsCxx14NullptrComposite, CompositeCategoryPredicatesMatchStd)
{
	EXPECT_TRUE(cxx14::is_fundamental<std::nullptr_t>::value);
	EXPECT_TRUE(cxx14::is_scalar<std::nullptr_t>::value);
	EXPECT_FALSE(cxx14::is_compound<std::nullptr_t>::value);
	EXPECT_TRUE(cxx14::is_object<std::nullptr_t>::value);
	EXPECT_FALSE(cxx14::is_arithmetic<std::nullptr_t>::value);
}

TEST(TypeTraitsCxx14NullptrComposite, CommonTypeEnumArithmeticIsExact)
{
	EXPECT_TRUE((cxx14::is_same<cxx14::common_type<std14_nullptr_enum, long>::type,
	                            long>::value));
}

}
