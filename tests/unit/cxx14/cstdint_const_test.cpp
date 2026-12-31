// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cstddef>
#include <stdint.h>

#include <cxx14/cstdint.hpp>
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

cxx14::int64_t int64_echo(cxx14::int64_t __v) { return __v; }

}

TEST(CstdintConst, AllAliasesAreHostTypesWithCvIdentity)
{
  EXPECT_TRUE((bool)(same_type<cxx14::int8_t, ::int8_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::int16_t, ::int16_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::int32_t, ::int32_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::int64_t, ::int64_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::uint8_t, ::uint8_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::uint16_t, ::uint16_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::uint32_t, ::uint32_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::uint64_t, ::uint64_t>::value));

  EXPECT_TRUE((bool)(same_type<cxx14::int_least8_t, ::int_least8_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::int_least16_t, ::int_least16_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::int_least32_t, ::int_least32_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::int_least64_t, ::int_least64_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::uint_least8_t, ::uint_least8_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::uint_least16_t, ::uint_least16_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::uint_least32_t, ::uint_least32_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::uint_least64_t, ::uint_least64_t>::value));

  EXPECT_TRUE((bool)(same_type<cxx14::int_fast8_t, ::int_fast8_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::int_fast16_t, ::int_fast16_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::int_fast32_t, ::int_fast32_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::int_fast64_t, ::int_fast64_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::uint_fast8_t, ::uint_fast8_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::uint_fast16_t, ::uint_fast16_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::uint_fast32_t, ::uint_fast32_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::uint_fast64_t, ::uint_fast64_t>::value));

  EXPECT_TRUE((bool)(same_type<cxx14::intptr_t, ::intptr_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::uintptr_t, ::uintptr_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::intmax_t, ::intmax_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::uintmax_t, ::uintmax_t>::value));

  EXPECT_TRUE((bool)(same_type<const cxx14::int8_t, const ::int8_t>::value));
  EXPECT_TRUE((bool)(same_type<volatile cxx14::int64_t, volatile ::int64_t>::value));
  EXPECT_TRUE((bool)(same_type<const volatile cxx14::uint_fast16_t,
                               const volatile ::uint_fast16_t>::value));
  EXPECT_TRUE((bool)(same_type<const cxx14::intmax_t, const ::intmax_t>::value));
  EXPECT_TRUE((bool)(same_type<volatile cxx14::uintmax_t,
                               volatile ::uintmax_t>::value));

  EXPECT_FALSE((bool)(cxx14::is_const<cxx14::int64_t>::value));
  EXPECT_FALSE((bool)(cxx14::is_volatile<cxx14::int64_t>::value));
  EXPECT_FALSE((bool)(cxx14::is_const<cxx14::uint_fast16_t>::value));
  EXPECT_FALSE((bool)(cxx14::is_volatile<cxx14::uint_fast16_t>::value));
  EXPECT_FALSE((bool)(cxx14::is_const<cxx14::intptr_t>::value));
  EXPECT_FALSE((bool)(cxx14::is_volatile<cxx14::intmax_t>::value));

  EXPECT_TRUE((bool)(same_type<cxx14::remove_cv<const volatile cxx14::int64_t>::type,
                               cxx14::int64_t>::value));
}

TEST(CstdintConst, IntegralCategorySignAndWidthAttributes)
{
  EXPECT_TRUE((bool)(cxx14::is_integral<cxx14::int8_t>::value));
  EXPECT_TRUE((bool)(cxx14::is_integral<cxx14::uint64_t>::value));
  EXPECT_TRUE((bool)(cxx14::is_integral<cxx14::int_least16_t>::value));
  EXPECT_TRUE((bool)(cxx14::is_integral<cxx14::uint_fast64_t>::value));
  EXPECT_TRUE((bool)(cxx14::is_integral<cxx14::intptr_t>::value));
  EXPECT_TRUE((bool)(cxx14::is_integral<cxx14::uintmax_t>::value));

  EXPECT_TRUE((bool)(cxx14::is_signed<cxx14::int8_t>::value));
  EXPECT_TRUE((bool)(cxx14::is_signed<cxx14::int64_t>::value));
  EXPECT_TRUE((bool)(cxx14::is_signed<cxx14::intmax_t>::value));
  EXPECT_TRUE((bool)(cxx14::is_signed<cxx14::intptr_t>::value));
  EXPECT_FALSE((bool)(cxx14::is_signed<cxx14::uint8_t>::value));
  EXPECT_FALSE((bool)(cxx14::is_unsigned<cxx14::int_least32_t>::value));
  EXPECT_TRUE((bool)(cxx14::is_unsigned<cxx14::uint_fast32_t>::value));
  EXPECT_TRUE((bool)(cxx14::is_unsigned<cxx14::uintmax_t>::value));

  EXPECT_EQ(static_cast<cxx14::size_t>(1), sizeof(cxx14::int8_t));
  EXPECT_EQ(static_cast<cxx14::size_t>(2), sizeof(cxx14::int16_t));
  EXPECT_EQ(static_cast<cxx14::size_t>(4), sizeof(cxx14::int32_t));
  EXPECT_EQ(static_cast<cxx14::size_t>(8), sizeof(cxx14::int64_t));
  EXPECT_EQ(static_cast<cxx14::size_t>(1), sizeof(cxx14::uint8_t));
  EXPECT_EQ(static_cast<cxx14::size_t>(2), sizeof(cxx14::uint16_t));
  EXPECT_EQ(static_cast<cxx14::size_t>(4), sizeof(cxx14::uint32_t));
  EXPECT_EQ(static_cast<cxx14::size_t>(8), sizeof(cxx14::uint64_t));

  EXPECT_GE(sizeof(cxx14::int_least8_t) * 8, static_cast<cxx14::size_t>(8));
  EXPECT_GE(sizeof(cxx14::int_least16_t) * 8, static_cast<cxx14::size_t>(16));
  EXPECT_GE(sizeof(cxx14::int_least32_t) * 8, static_cast<cxx14::size_t>(32));
  EXPECT_GE(sizeof(cxx14::int_least64_t) * 8, static_cast<cxx14::size_t>(64));
  EXPECT_GE(sizeof(cxx14::uint_fast8_t) * 8, static_cast<cxx14::size_t>(8));
  EXPECT_GE(sizeof(cxx14::uint_fast16_t) * 8, static_cast<cxx14::size_t>(16));
  EXPECT_GE(sizeof(cxx14::uint_fast32_t) * 8, static_cast<cxx14::size_t>(32));
  EXPECT_GE(sizeof(cxx14::uint_fast64_t) * 8, static_cast<cxx14::size_t>(64));

  EXPECT_EQ(sizeof(void *), sizeof(cxx14::intptr_t));
  EXPECT_EQ(sizeof(void *), sizeof(cxx14::uintptr_t));
  EXPECT_GE(sizeof(cxx14::intmax_t), sizeof(cxx14::int64_t));
  EXPECT_GE(sizeof(cxx14::intmax_t), sizeof(cxx14::int_fast64_t));
  EXPECT_GE(sizeof(cxx14::uintmax_t), sizeof(cxx14::uint_least64_t));

  EXPECT_TRUE((bool)(same_type<cxx14::make_unsigned<cxx14::int64_t>::type,
                               ::uint64_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::make_signed<cxx14::uint32_t>::type,
                               ::int32_t>::value));
}

TEST(CstdintConst, ConstAndVolatileObjectsAreUsable)
{
  const cxx14::int64_t int64_max_value =
      static_cast<cxx14::int64_t>(cxx14::uint64_t(-1) / 2);
  const cxx14::int64_t ci = int64_max_value;
  cxx14::int64_t copy_of_ci = ci;
  EXPECT_TRUE(copy_of_ci == ci);
  EXPECT_EQ(int64_max_value, int64_echo(ci));
  EXPECT_TRUE(ci > 0);

  volatile cxx14::uint32_t vu = UINT32_MAX;
  cxx14::uint32_t copy_of_vu = vu;
  EXPECT_EQ(UINT32_MAX, copy_of_vu);
  vu = static_cast<cxx14::uint32_t>(0);
  EXPECT_EQ(static_cast<cxx14::uint32_t>(0), vu);

  const cxx14::intptr_t intptr_min_value =
      static_cast<cxx14::intptr_t>(static_cast<cxx14::uintptr_t>(-1) / 2 + 1);
  const volatile cxx14::intptr_t cvi = intptr_min_value;
  EXPECT_EQ(intptr_min_value, static_cast<cxx14::intptr_t>(cvi));

  const cxx14::int64_t *pci = &ci;
  volatile cxx14::uint32_t *pvu = &vu;
  const volatile cxx14::intptr_t *pcvi = &cvi;
  EXPECT_TRUE(pci == &ci);
  EXPECT_TRUE(pvu == &vu);
  EXPECT_TRUE(pcvi == &cvi);

  EXPECT_TRUE((bool)(same_type<const cxx14::int64_t *, const ::int64_t *>::value));
  EXPECT_TRUE((bool)(same_type<volatile cxx14::uint32_t *,
                               volatile ::uint32_t *>::value));
}

TEST(CstdintConst, LimitsMacrosMatchWidthsAndConstantTypes)
{
  EXPECT_EQ(-INT8_MAX - 1, INT8_MIN);
  EXPECT_EQ(127, INT8_MAX);
  EXPECT_EQ(255, UINT8_MAX);

  EXPECT_GE(INT_LEAST8_MAX, 127);
  EXPECT_GE(INT_LEAST16_MAX, 32767);
  EXPECT_GE(INT_LEAST32_MAX, 2147483647L);
  EXPECT_GE(UINT_LEAST16_MAX, 65535UL);
  EXPECT_GE(UINT_LEAST32_MAX, 4294967295UL);
  EXPECT_GE(INT_FAST8_MAX, 127);
  EXPECT_GE(INT_FAST16_MAX, 32767);
  EXPECT_GE(INT_FAST32_MAX, 2147483647L);
  EXPECT_GE(UINT_FAST8_MAX, 255U);
  EXPECT_GE(UINT_FAST16_MAX, 65535UL);
  EXPECT_GE(UINT_FAST32_MAX, 4294967295UL);

}

TEST(CstdintConst, CrossModuleSizeTypesMatchCstddef)
{
  EXPECT_TRUE((bool)(same_type<cxx14::size_t, ::size_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::ptrdiff_t, ::ptrdiff_t>::value));
  EXPECT_TRUE((bool)(same_type<const cxx14::size_t, const ::size_t>::value));
}
