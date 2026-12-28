// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/type_traits/type_traits.hpp>

#include <gtest/gtest.h>

#include "support_strict_checks.hpp"

STRICT_VALUE_EQ(is_integral, char16_t);
STRICT_VALUE_EQ(is_integral, char32_t);
STRICT_VALUE_EQ(is_integral, const char16_t);
STRICT_VALUE_EQ(is_integral, volatile char32_t);
STRICT_VALUE_EQ(is_integral, const volatile char16_t);
STRICT_VALUE_EQ(is_integral, char16_t*);
STRICT_VALUE_EQ(is_integral, decltype(u'a'));
STRICT_VALUE_EQ(is_integral, decltype(U'a'));

STRICT_VALUE_EQ(is_arithmetic, char16_t);
STRICT_VALUE_EQ(is_arithmetic, char32_t);
STRICT_VALUE_EQ(is_fundamental, char16_t);
STRICT_VALUE_EQ(is_fundamental, char32_t);
STRICT_VALUE_EQ(is_scalar, char16_t);
STRICT_VALUE_EQ(is_scalar, char32_t);
STRICT_VALUE_EQ(is_compound, char16_t);
STRICT_VALUE_EQ(is_compound, char32_t);
STRICT_VALUE_EQ(is_signed, char16_t);
STRICT_VALUE_EQ(is_signed, char32_t);
STRICT_VALUE_EQ(is_unsigned, char16_t);
STRICT_VALUE_EQ(is_unsigned, char32_t);

STRICT_TYPE_EQ(make_signed, char16_t);
STRICT_TYPE_EQ(make_unsigned, char16_t);
STRICT_TYPE_EQ(make_signed, char32_t);
STRICT_TYPE_EQ(make_unsigned, char32_t);
STRICT_TYPE_EQ(make_signed, const char16_t);
STRICT_TYPE_EQ(make_unsigned, const char16_t);
STRICT_TYPE_EQ(make_signed, const char32_t);
STRICT_TYPE_EQ(make_unsigned, const char32_t);

TEST(TypeTraitsCxx14A2, UnicodeCharacterTypesAreIntegral) {
  EXPECT_TRUE((cxx14::is_integral<char16_t>::value));
  EXPECT_TRUE((cxx14::is_integral<char32_t>::value));
  EXPECT_TRUE((cxx14::is_integral<const char16_t>::value));
  EXPECT_FALSE((cxx14::is_integral<char16_t*>::value));
  EXPECT_TRUE((cxx14::is_arithmetic<char16_t>::value));
  EXPECT_TRUE((cxx14::is_scalar<char32_t>::value));
}

TEST(TypeTraitsCxx14A2, MakeSignedUnsignedMapByWidth) {
  EXPECT_TRUE((std::is_same<cxx14::make_signed<char16_t>::type,
                            short>::value));
  EXPECT_TRUE((std::is_same<cxx14::make_unsigned<char16_t>::type,
                            unsigned short>::value));
  EXPECT_TRUE((std::is_same<cxx14::make_signed<char32_t>::type, int>::value));
  EXPECT_TRUE((std::is_same<cxx14::make_unsigned<char32_t>::type,
                            unsigned int>::value));
}
