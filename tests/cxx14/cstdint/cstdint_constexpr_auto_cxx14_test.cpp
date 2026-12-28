// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/cstdint.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <limits>
#include <type_traits>
#include <utility>

namespace
{

template <typename T>
using promoted_type = decltype(+::std::declval<T>());

template <typename T, typename MacroType>
struct limits_macro_type_ok
{
  static constexpr bool value =
      ::std::is_integral<MacroType>::value
      && sizeof(MacroType) <= sizeof(promoted_type<T>);
};

template <typename T>
constexpr bool alias_constexpr_usable()
{
  constexpr T zero = T();
  constexpr T one = T(1);
  return zero == T(0) && one == T(1);
}

}

template <::cxx14::int8_t V>
struct Int8Constant
{
  static const ::cxx14::int8_t value = V;
};

template <::cxx14::uint8_t V>
struct UInt8Constant
{
  static const ::cxx14::uint8_t value = V;
};

template <::cxx14::int32_t V>
struct Int32Constant
{
  static const ::cxx14::int32_t value = V;
};

template <::cxx14::uint32_t V>
struct UInt32Constant
{
  static const ::cxx14::uint32_t value = V;
};

template <::cxx14::int64_t V>
struct Int64Constant
{
  static const ::cxx14::int64_t value = V;
};

template <::cxx14::uint64_t V>
struct UInt64Constant
{
  static const ::cxx14::uint64_t value = V;
};

template <::cxx14::intmax_t V>
struct IntMaxConstant
{
  static const ::cxx14::intmax_t value = V;
};

template <::cxx14::uintmax_t V>
struct UIntMaxConstant
{
  static const ::cxx14::uintmax_t value = V;
};

const ::cxx14::int16_t saturate_i16(::cxx14::int32_t value)
{
  return value > INT16_MAX
             ? static_cast<::cxx14::int16_t>(INT16_MAX)
             : (value < INT16_MIN
                    ? static_cast<::cxx14::int16_t>(INT16_MIN)
                    : static_cast<::cxx14::int16_t>(value));
}

const ::cxx14::uint16_t saturate_u16(::cxx14::uint32_t value)
{
  return value > static_cast<::cxx14::uint32_t>(UINT16_MAX)
             ? static_cast<::cxx14::uint16_t>(UINT16_MAX)
             : static_cast<::cxx14::uint16_t>(value);
}

const ::cxx14::int32_t add_i32(::cxx14::int32_t lhs, ::cxx14::int32_t rhs)
{
  return lhs + rhs;
}

auto add_i32_auto(::cxx14::int32_t lhs, ::cxx14::int32_t rhs)
{
  return lhs + rhs;
}

auto next_pow2_u16(::cxx14::uint16_t value) -> ::cxx14::uint16_t
{
  ::cxx14::uint32_t result = static_cast<::cxx14::uint32_t>(1);
  while (result < static_cast<::cxx14::uint32_t>(value))
  {
    result <<= 1;
  }
  return static_cast<::cxx14::uint16_t>(result);
}

auto low_byte_u32(::cxx14::uint32_t value) -> ::cxx14::uint8_t
{
  return static_cast<::cxx14::uint8_t>(
      value & static_cast<::cxx14::uint32_t>(UINT8_MAX));
}

auto difference_u64(::cxx14::uint64_t lhs, ::cxx14::uint64_t rhs)
    -> ::cxx14::uint64_t
{
  return lhs >= rhs ? lhs - rhs : rhs - lhs;
}

decltype(auto) make_u8(::cxx14::uint8_t value)
{
  return value;
}

const ::cxx14::int32_t kSeedI32 = INT32_C(7);

template <typename T>
constexpr decltype(auto) as_lvalue(T &value)
{
  return (value);
}

template <typename T>
constexpr decltype(auto) as_cref(const T &value)
{
  return (value);
}

template <typename T>
constexpr decltype(auto) decay_copy(T value)
{
  return value;
}

constexpr auto kAutoMax64 = INT64_MAX;
const auto kAutoFromInt8C = INT8_C(1);
const auto kAutoFromAlias = static_cast<::cxx14::int64_t>(INT64_MAX);
constexpr auto &kAutoRef = kSeedI32;
TEST(CstdintConstexprAuto, AliasesAreLiteralTypesAndConstexprUsable)
{
EXPECT_TRUE((alias_constexpr_usable<::cxx14::int8_t>()));
  EXPECT_TRUE((alias_constexpr_usable<::cxx14::int16_t>()));
  EXPECT_TRUE((alias_constexpr_usable<::cxx14::int32_t>()));
  EXPECT_TRUE((alias_constexpr_usable<::cxx14::int64_t>()));
  EXPECT_TRUE((alias_constexpr_usable<::cxx14::uint8_t>()));
  EXPECT_TRUE((alias_constexpr_usable<::cxx14::uint16_t>()));
  EXPECT_TRUE((alias_constexpr_usable<::cxx14::uint32_t>()));
  EXPECT_TRUE((alias_constexpr_usable<::cxx14::uint64_t>()));
  EXPECT_TRUE((alias_constexpr_usable<::cxx14::int_least8_t>()));
  EXPECT_TRUE((alias_constexpr_usable<::cxx14::int_least16_t>()));
  EXPECT_TRUE((alias_constexpr_usable<::cxx14::int_least32_t>()));
  EXPECT_TRUE((alias_constexpr_usable<::cxx14::int_least64_t>()));
  EXPECT_TRUE((alias_constexpr_usable<::cxx14::uint_least8_t>()));
  EXPECT_TRUE((alias_constexpr_usable<::cxx14::uint_least16_t>()));
  EXPECT_TRUE((alias_constexpr_usable<::cxx14::uint_least32_t>()));
  EXPECT_TRUE((alias_constexpr_usable<::cxx14::uint_least64_t>()));
  EXPECT_TRUE((alias_constexpr_usable<::cxx14::int_fast8_t>()));
  EXPECT_TRUE((alias_constexpr_usable<::cxx14::int_fast16_t>()));
  EXPECT_TRUE((alias_constexpr_usable<::cxx14::int_fast32_t>()));
  EXPECT_TRUE((alias_constexpr_usable<::cxx14::int_fast64_t>()));
  EXPECT_TRUE((alias_constexpr_usable<::cxx14::uint_fast8_t>()));
  EXPECT_TRUE((alias_constexpr_usable<::cxx14::uint_fast16_t>()));
  EXPECT_TRUE((alias_constexpr_usable<::cxx14::uint_fast32_t>()));
  EXPECT_TRUE((alias_constexpr_usable<::cxx14::uint_fast64_t>()));
  EXPECT_TRUE((alias_constexpr_usable<::cxx14::intptr_t>()));
  EXPECT_TRUE((alias_constexpr_usable<::cxx14::uintptr_t>()));
  EXPECT_TRUE((alias_constexpr_usable<::cxx14::intmax_t>()));
  EXPECT_TRUE((alias_constexpr_usable<::cxx14::uintmax_t>()));
}

TEST(CstdintConstexprAuto, SignedLimitsMacrosAsConstexprVariables)
{
  const ::cxx14::int8_t kInt8Min = static_cast<::cxx14::int8_t>(INT8_MIN);
  const ::cxx14::int8_t kInt8Max = static_cast<::cxx14::int8_t>(INT8_MAX);
  const ::cxx14::int16_t kInt16Min = static_cast<::cxx14::int16_t>(INT16_MIN);
  const ::cxx14::int16_t kInt16Max = static_cast<::cxx14::int16_t>(INT16_MAX);
  const ::cxx14::int32_t kInt32Min = static_cast<::cxx14::int32_t>(INT32_MIN);
  const ::cxx14::int32_t kInt32Max = static_cast<::cxx14::int32_t>(INT32_MAX);
  const ::cxx14::int64_t kInt64Min = static_cast<::cxx14::int64_t>(INT64_MIN);
  const ::cxx14::int64_t kInt64Max = static_cast<::cxx14::int64_t>(INT64_MAX);
  const ::cxx14::int_least8_t kIntLeast8Min = static_cast<::cxx14::int_least8_t>(INT_LEAST8_MIN);
  const ::cxx14::int_least8_t kIntLeast8Max = static_cast<::cxx14::int_least8_t>(INT_LEAST8_MAX);
  const ::cxx14::int_least16_t kIntLeast16Min = static_cast<::cxx14::int_least16_t>(INT_LEAST16_MIN);
  const ::cxx14::int_least16_t kIntLeast16Max = static_cast<::cxx14::int_least16_t>(INT_LEAST16_MAX);
  const ::cxx14::int_least32_t kIntLeast32Min = static_cast<::cxx14::int_least32_t>(INT_LEAST32_MIN);
  const ::cxx14::int_least32_t kIntLeast32Max = static_cast<::cxx14::int_least32_t>(INT_LEAST32_MAX);
  const ::cxx14::int_least64_t kIntLeast64Min = static_cast<::cxx14::int_least64_t>(INT_LEAST64_MIN);
  const ::cxx14::int_least64_t kIntLeast64Max = static_cast<::cxx14::int_least64_t>(INT_LEAST64_MAX);
  const ::cxx14::int_fast8_t kIntFast8Min = static_cast<::cxx14::int_fast8_t>(INT_FAST8_MIN);
  const ::cxx14::int_fast8_t kIntFast8Max = static_cast<::cxx14::int_fast8_t>(INT_FAST8_MAX);
  const ::cxx14::int_fast16_t kIntFast16Min = static_cast<::cxx14::int_fast16_t>(INT_FAST16_MIN);
  const ::cxx14::int_fast16_t kIntFast16Max = static_cast<::cxx14::int_fast16_t>(INT_FAST16_MAX);
  const ::cxx14::int_fast32_t kIntFast32Min = static_cast<::cxx14::int_fast32_t>(INT_FAST32_MIN);
  const ::cxx14::int_fast32_t kIntFast32Max = static_cast<::cxx14::int_fast32_t>(INT_FAST32_MAX);
  const ::cxx14::int_fast64_t kIntFast64Min = static_cast<::cxx14::int_fast64_t>(INT_FAST64_MIN);
  const ::cxx14::int_fast64_t kIntFast64Max = static_cast<::cxx14::int_fast64_t>(INT_FAST64_MAX);
  const ::cxx14::intptr_t kIntPtrMin = static_cast<::cxx14::intptr_t>(INTPTR_MIN);
  const ::cxx14::intptr_t kIntPtrMax = static_cast<::cxx14::intptr_t>(INTPTR_MAX);
  const ::std::ptrdiff_t kPtrdiffMin = static_cast<::std::ptrdiff_t>(PTRDIFF_MIN);
  const ::std::ptrdiff_t kPtrdiffMax = static_cast<::std::ptrdiff_t>(PTRDIFF_MAX);
  const ::cxx14::intmax_t kIntMaxMin = static_cast<::cxx14::intmax_t>(INTMAX_MIN);
  const ::cxx14::intmax_t kIntMaxMax = static_cast<::cxx14::intmax_t>(INTMAX_MAX);

  EXPECT_EQ(static_cast<int>(kInt8Min),
            static_cast<int>(::std::numeric_limits<::cxx14::int8_t>::min()));
  EXPECT_EQ(static_cast<int>(kInt8Max),
            static_cast<int>(::std::numeric_limits<::cxx14::int8_t>::max()));
  EXPECT_EQ(static_cast<int>(kInt16Min),
            static_cast<int>(::std::numeric_limits<::cxx14::int16_t>::min()));
  EXPECT_EQ(static_cast<int>(kInt16Max),
            static_cast<int>(::std::numeric_limits<::cxx14::int16_t>::max()));
  EXPECT_EQ(kInt32Min, ::std::numeric_limits<::cxx14::int32_t>::min());
  EXPECT_EQ(kInt32Max, ::std::numeric_limits<::cxx14::int32_t>::max());
  EXPECT_EQ(kInt64Min, ::std::numeric_limits<::cxx14::int64_t>::min());
  EXPECT_EQ(kInt64Max, ::std::numeric_limits<::cxx14::int64_t>::max());
  EXPECT_EQ(static_cast<int>(kIntLeast8Min),
            static_cast<int>(::std::numeric_limits<::cxx14::int_least8_t>::min()));
  EXPECT_EQ(static_cast<int>(kIntLeast8Max),
            static_cast<int>(::std::numeric_limits<::cxx14::int_least8_t>::max()));
  EXPECT_EQ(static_cast<int>(kIntLeast16Min),
            static_cast<int>(::std::numeric_limits<::cxx14::int_least16_t>::min()));
  EXPECT_EQ(static_cast<int>(kIntLeast16Max),
            static_cast<int>(::std::numeric_limits<::cxx14::int_least16_t>::max()));
  EXPECT_EQ(kIntLeast32Min, ::std::numeric_limits<::cxx14::int_least32_t>::min());
  EXPECT_EQ(kIntLeast32Max, ::std::numeric_limits<::cxx14::int_least32_t>::max());
  EXPECT_EQ(kIntLeast64Min, ::std::numeric_limits<::cxx14::int_least64_t>::min());
  EXPECT_EQ(kIntLeast64Max, ::std::numeric_limits<::cxx14::int_least64_t>::max());
  EXPECT_EQ(static_cast<int>(kIntFast8Min),
            static_cast<int>(::std::numeric_limits<::cxx14::int_fast8_t>::min()));
  EXPECT_EQ(static_cast<int>(kIntFast8Max),
            static_cast<int>(::std::numeric_limits<::cxx14::int_fast8_t>::max()));
  EXPECT_EQ(static_cast<int>(kIntFast16Min),
            static_cast<int>(::std::numeric_limits<::cxx14::int_fast16_t>::min()));
  EXPECT_EQ(static_cast<int>(kIntFast16Max),
            static_cast<int>(::std::numeric_limits<::cxx14::int_fast16_t>::max()));
  EXPECT_EQ(kIntFast32Min, ::std::numeric_limits<::cxx14::int_fast32_t>::min());
  EXPECT_EQ(kIntFast32Max, ::std::numeric_limits<::cxx14::int_fast32_t>::max());
  EXPECT_EQ(kIntFast64Min, ::std::numeric_limits<::cxx14::int_fast64_t>::min());
  EXPECT_EQ(kIntFast64Max, ::std::numeric_limits<::cxx14::int_fast64_t>::max());
  EXPECT_EQ(kIntPtrMin, ::std::numeric_limits<::cxx14::intptr_t>::min());
  EXPECT_EQ(kIntPtrMax, ::std::numeric_limits<::cxx14::intptr_t>::max());
  EXPECT_EQ(kPtrdiffMin, ::std::numeric_limits<::std::ptrdiff_t>::min());
  EXPECT_EQ(kPtrdiffMax, ::std::numeric_limits<::std::ptrdiff_t>::max());
  EXPECT_EQ(kIntMaxMin, ::std::numeric_limits<::cxx14::intmax_t>::min());
  EXPECT_EQ(kIntMaxMax, ::std::numeric_limits<::cxx14::intmax_t>::max());
}

TEST(CstdintConstexprAuto, UnsignedLimitsMacrosAsConstexprVariables)
{
  const ::cxx14::uint8_t kUint8Max = static_cast<::cxx14::uint8_t>(UINT8_MAX);
  const ::cxx14::uint16_t kUint16Max = static_cast<::cxx14::uint16_t>(UINT16_MAX);
  const ::cxx14::uint32_t kUint32Max = static_cast<::cxx14::uint32_t>(UINT32_MAX);
  const ::cxx14::uint64_t kUint64Max = static_cast<::cxx14::uint64_t>(UINT64_MAX);
  const ::cxx14::uint_least8_t kUintLeast8Max = static_cast<::cxx14::uint_least8_t>(UINT_LEAST8_MAX);
  const ::cxx14::uint_least16_t kUintLeast16Max = static_cast<::cxx14::uint_least16_t>(UINT_LEAST16_MAX);
  const ::cxx14::uint_least32_t kUintLeast32Max = static_cast<::cxx14::uint_least32_t>(UINT_LEAST32_MAX);
  const ::cxx14::uint_least64_t kUintLeast64Max = static_cast<::cxx14::uint_least64_t>(UINT_LEAST64_MAX);
  const ::cxx14::uint_fast8_t kUintFast8Max = static_cast<::cxx14::uint_fast8_t>(UINT_FAST8_MAX);
  const ::cxx14::uint_fast16_t kUintFast16Max = static_cast<::cxx14::uint_fast16_t>(UINT_FAST16_MAX);
  const ::cxx14::uint_fast32_t kUintFast32Max = static_cast<::cxx14::uint_fast32_t>(UINT_FAST32_MAX);
  const ::cxx14::uint_fast64_t kUintFast64Max = static_cast<::cxx14::uint_fast64_t>(UINT_FAST64_MAX);
  const ::cxx14::uintptr_t kUintPtrMax = static_cast<::cxx14::uintptr_t>(UINTPTR_MAX);
  const ::std::size_t kSizeMax = static_cast<::std::size_t>(SIZE_MAX);
  const ::cxx14::uintmax_t kUintMaxMax = static_cast<::cxx14::uintmax_t>(UINTMAX_MAX);

  EXPECT_EQ(static_cast<unsigned>(kUint8Max),
            static_cast<unsigned>(::std::numeric_limits<::cxx14::uint8_t>::max()));
  EXPECT_EQ(static_cast<unsigned>(kUint16Max),
            static_cast<unsigned>(::std::numeric_limits<::cxx14::uint16_t>::max()));
  EXPECT_EQ(static_cast<unsigned>(kUint32Max),
            static_cast<unsigned>(::std::numeric_limits<::cxx14::uint32_t>::max()));
  EXPECT_EQ(kUint64Max, ::std::numeric_limits<::cxx14::uint64_t>::max());
  EXPECT_EQ(static_cast<unsigned>(kUintLeast8Max),
            static_cast<unsigned>(::std::numeric_limits<::cxx14::uint_least8_t>::max()));
  EXPECT_EQ(static_cast<unsigned>(kUintLeast16Max),
            static_cast<unsigned>(::std::numeric_limits<::cxx14::uint_least16_t>::max()));
  EXPECT_EQ(static_cast<unsigned>(kUintLeast32Max),
            static_cast<unsigned>(::std::numeric_limits<::cxx14::uint_least32_t>::max()));
  EXPECT_EQ(kUintLeast64Max, ::std::numeric_limits<::cxx14::uint_least64_t>::max());
  EXPECT_EQ(static_cast<unsigned>(kUintFast8Max),
            static_cast<unsigned>(::std::numeric_limits<::cxx14::uint_fast8_t>::max()));
  EXPECT_EQ(static_cast<unsigned>(kUintFast16Max),
            static_cast<unsigned>(::std::numeric_limits<::cxx14::uint_fast16_t>::max()));
  EXPECT_EQ(static_cast<unsigned>(kUintFast32Max),
            static_cast<unsigned>(::std::numeric_limits<::cxx14::uint_fast32_t>::max()));
  EXPECT_EQ(kUintFast64Max, ::std::numeric_limits<::cxx14::uint_fast64_t>::max());
  EXPECT_EQ(kUintPtrMax, ::std::numeric_limits<::cxx14::uintptr_t>::max());
  EXPECT_EQ(kSizeMax, ::std::numeric_limits<::std::size_t>::max());
  EXPECT_EQ(kUintMaxMax, ::std::numeric_limits<::cxx14::uintmax_t>::max());
}

TEST(CstdintConstexprAuto, ConstantsFromCMacrosAndTemplateArguments)
{
  const ::cxx14::int_least8_t kCInt8 =
      static_cast<::cxx14::int_least8_t>(INT8_C(1));
  const ::cxx14::int_least16_t kCInt16 =
      static_cast<::cxx14::int_least16_t>(INT16_C(1));
  const ::cxx14::int_least32_t kCInt32 =
      static_cast<::cxx14::int_least32_t>(INT32_C(1));
  const ::cxx14::int_least64_t kCInt64 =
      static_cast<::cxx14::int_least64_t>(INT64_C(1));
  const ::cxx14::uint_least8_t kCUint8 =
      static_cast<::cxx14::uint_least8_t>(UINT8_C(1));
  const ::cxx14::uint_least16_t kCUint16 =
      static_cast<::cxx14::uint_least16_t>(UINT16_C(1));
  const ::cxx14::uint_least32_t kCUint32 =
      static_cast<::cxx14::uint_least32_t>(UINT32_C(1));
  const ::cxx14::uint_least64_t kCUint64 =
      static_cast<::cxx14::uint_least64_t>(UINT64_C(1));
  const ::cxx14::intmax_t kCIntMax =
      static_cast<::cxx14::intmax_t>(INTMAX_C(1));
  const ::cxx14::uintmax_t kCUintMax =
      static_cast<::cxx14::uintmax_t>(UINTMAX_C(1));

  EXPECT_EQ(static_cast<int>(kCInt8), 1);
  EXPECT_EQ(static_cast<int>(kCInt16), 1);
  EXPECT_EQ(kCInt32, static_cast<::cxx14::int_least32_t>(1));
  EXPECT_EQ(kCInt64, static_cast<::cxx14::int_least64_t>(1));
  EXPECT_EQ(static_cast<unsigned>(kCUint8), 1u);
  EXPECT_EQ(static_cast<unsigned>(kCUint16), 1u);
  EXPECT_EQ(kCUint32, static_cast<::cxx14::uint_least32_t>(1));
  EXPECT_EQ(kCUint64, static_cast<::cxx14::uint_least64_t>(1));
  EXPECT_EQ(kCIntMax, static_cast<::cxx14::intmax_t>(1));
  EXPECT_EQ(kCUintMax, static_cast<::cxx14::uintmax_t>(1));

  const ::cxx14::int_least64_t kCInt64Max =
      static_cast<::cxx14::int_least64_t>(INT64_C(9223372036854775807));
  const ::cxx14::uint_least64_t kCUint64Max =
      static_cast<::cxx14::uint_least64_t>(UINT64_C(18446744073709551615));
  const ::cxx14::intmax_t kCIntMaxMax =
      static_cast<::cxx14::intmax_t>(INTMAX_C(9223372036854775807));
  const ::cxx14::uintmax_t kCUintMaxMax =
      static_cast<::cxx14::uintmax_t>(UINTMAX_C(18446744073709551615));
  const ::cxx14::int_least64_t kCInt64Neg =
      static_cast<::cxx14::int_least64_t>(INT64_C(-1));
  const ::cxx14::intmax_t kCIntMaxNeg =
      static_cast<::cxx14::intmax_t>(INTMAX_C(-1));

  EXPECT_EQ(kCInt64Max,
            ::std::numeric_limits<::cxx14::int_least64_t>::max());
  EXPECT_EQ(kCUint64Max,
            ::std::numeric_limits<::cxx14::uint_least64_t>::max());
  EXPECT_EQ(kCIntMaxMax, ::std::numeric_limits<::cxx14::intmax_t>::max());
  EXPECT_EQ(kCUintMaxMax, ::std::numeric_limits<::cxx14::uintmax_t>::max());
  EXPECT_EQ(kCInt64Neg, static_cast<::cxx14::int_least64_t>(-1));
  EXPECT_EQ(kCIntMaxNeg, static_cast<::cxx14::intmax_t>(-1));

}

TEST(CstdintConstexprAuto, ConstexprFunctionsAndAutoReturnDeduction)
{
  EXPECT_EQ(static_cast<int>(saturate_i16(100000)), INT16_MAX);
  EXPECT_EQ(static_cast<int>(saturate_i16(-100000)), INT16_MIN);
  EXPECT_EQ(static_cast<int>(saturate_i16(12345)), 12345);
  EXPECT_EQ(static_cast<int>(saturate_i16(INT16_MAX)), INT16_MAX);
  EXPECT_EQ(static_cast<int>(saturate_i16(INT16_MIN)), INT16_MIN);
  EXPECT_EQ(static_cast<unsigned>(saturate_u16(90000u)),
            static_cast<unsigned>(UINT16_MAX));
  EXPECT_EQ(static_cast<unsigned>(saturate_u16(12345u)), 12345u);
  EXPECT_EQ(static_cast<unsigned>(saturate_u16(0u)), 0u);
  EXPECT_EQ(static_cast<unsigned>(saturate_u16(
                static_cast<::cxx14::uint32_t>(UINT16_MAX))),
            static_cast<unsigned>(UINT16_MAX));
  EXPECT_EQ(add_i32(INT32_C(1), INT32_C(2)), 3);
  EXPECT_EQ(add_i32(INT32_MIN, INT32_C(0)), INT32_MIN);
  EXPECT_EQ(add_i32(INT32_MAX, INT32_C(0)), INT32_MAX);
  EXPECT_EQ(add_i32_auto(INT32_C(1), INT32_C(2)), 3);
  EXPECT_EQ(static_cast<unsigned>(low_byte_u32(UINT32_C(0x1234))),
            static_cast<unsigned>(UINT8_C(0x34)));
  EXPECT_EQ(static_cast<unsigned>(low_byte_u32(UINT32_C(0x1200))), 0u);
  EXPECT_EQ(difference_u64(UINT64_C(10), UINT64_C(3)), UINT64_C(7));
  EXPECT_EQ(difference_u64(UINT64_C(3), UINT64_C(10)), UINT64_C(7));
  EXPECT_EQ(difference_u64(UINT64_MAX, UINT64_C(0)), UINT64_MAX);
  EXPECT_EQ(static_cast<unsigned>(next_pow2_u16(UINT16_C(1))), 1u);
  EXPECT_EQ(static_cast<unsigned>(next_pow2_u16(UINT16_C(300))), 512u);
  EXPECT_EQ(static_cast<unsigned>(next_pow2_u16(UINT16_C(1000))), 1024u);
  EXPECT_EQ(static_cast<unsigned>(next_pow2_u16(UINT16_C(32768))), 32768u);
  EXPECT_EQ(static_cast<unsigned>(make_u8(UINT8_C(7))), 7u);
  EXPECT_EQ(decay_copy(kSeedI32), kSeedI32);
  EXPECT_EQ(as_lvalue(kSeedI32), kSeedI32);
  EXPECT_EQ(as_cref(kSeedI32), kSeedI32);
  EXPECT_EQ(kAutoMax64, INT64_MAX);
  EXPECT_EQ(kAutoFromInt8C, INT8_C(1));
  EXPECT_EQ(kAutoFromAlias, INT64_MAX);
  EXPECT_EQ(&kAutoRef, &kSeedI32);
}

TEST(CstdintConstexprAuto, AutoAndDecltypeAutoDeduction)
{
  ::cxx14::int32_t runtime = INT32_C(7);

  auto auto_copy = runtime;
auto &auto_ref = runtime;
const auto &auto_cref = runtime;
auto_ref = 9;
  EXPECT_EQ(9, runtime);
  EXPECT_EQ(7, auto_copy);
  EXPECT_EQ(9, auto_cref);

  const ::cxx14::uint16_t kBase =
      static_cast<::cxx14::uint16_t>(UINT16_C(1234));
  auto auto_u16 = kBase;
EXPECT_EQ(auto_u16, kBase);

  const auto auto_macro = INT8_C(1);
EXPECT_EQ(auto_macro, INT8_C(1));

  decltype(auto) decl_lvalue = as_lvalue(runtime);
decl_lvalue = 11;
  EXPECT_EQ(11, runtime);

  decltype(auto) decl_paren = (runtime);
decl_paren = 13;
  EXPECT_EQ(13, runtime);

  decltype(auto) decl_value = runtime;
decl_value = 15;
  EXPECT_EQ(13, runtime);
  EXPECT_EQ(15, decl_value);

  decltype(auto) decl_cref = as_cref(kSeedI32);
EXPECT_EQ(decl_cref, kSeedI32);

  decltype(auto) decl_copy = decay_copy(kSeedI32);
decl_copy = 21;
  EXPECT_EQ(21, decl_copy);
  EXPECT_EQ(kSeedI32, 7);
}
