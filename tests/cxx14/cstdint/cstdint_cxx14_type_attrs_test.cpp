// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/cstddef.hpp>
#include <cxx14/cstdint.hpp>

#include <cstddef>
#include <cstdint>
#include <limits>
#include <type_traits>

#include <gtest/gtest.h>

namespace
{

const std::size_t kBitsPerByte = static_cast<std::size_t>(
    std::numeric_limits<unsigned char>::digits);

template<typename T>
struct scalar_type_attrs
{
	static_assert(std::is_integral<T>::value, "alias must be integral");
	static_assert(std::is_arithmetic<T>::value, "alias must be arithmetic");
	static_assert(std::is_scalar<T>::value, "alias must be scalar");
	static_assert(std::is_trivial<T>::value, "alias must be trivial");
	static_assert(std::is_trivially_copyable<T>::value,
	              "alias must be trivially copyable");
	static_assert(std::is_standard_layout<T>::value,
	              "alias must be standard-layout");
	static_assert(std::is_pod<T>::value, "alias must be POD");
	static_assert(std::is_literal_type<T>::value, "alias must be literal");
	static_assert(std::is_default_constructible<T>::value,
	              "alias must be default constructible");
	static_assert(std::is_copy_constructible<T>::value,
	              "alias must be copy constructible");
	static_assert(std::is_nothrow_default_constructible<T>::value,
	              "alias default construction must be nothrow");
	static_assert(std::is_nothrow_copy_constructible<T>::value,
	              "alias copy construction must be nothrow");
	static_assert(std::is_trivially_destructible<T>::value,
	              "alias must be trivially destructible");
	static_assert(!std::is_class<T>::value, "alias must not be a class");
	static_assert(!std::is_enum<T>::value, "alias must not be an enum");
	static_assert(!std::is_union<T>::value, "alias must not be a union");
	static_assert(!std::is_final<T>::value, "alias must not be final");
	static_assert(!std::is_empty<T>::value, "alias must not be empty");
	static_assert(!std::is_polymorphic<T>::value,
	              "alias must not be polymorphic");
	static_assert(!std::is_abstract<T>::value, "alias must not be abstract");
	static_assert(!std::is_pointer<T>::value, "alias must not be a pointer");
	static_assert(!std::is_array<T>::value, "alias must not be an array");
	static_assert(!std::is_void<T>::value, "alias must not be void");
	static_assert(!std::is_volatile<T>::value, "alias must not be volatile");
	enum { value = 1 };
};

template<typename T>
struct size_align_invariants
{
	static_assert(sizeof(T) >= 1, "alias size must be positive");
	static_assert(alignof(T) >= 1, "alias alignment must be positive");
	static_assert(alignof(T) <= sizeof(T),
	              "alias alignment must not exceed its size");
	static_assert(sizeof(T) % alignof(T) == 0,
	              "alias size must be a multiple of its alignment");
	enum { value = 1 };
};

template<typename T, int Bits, bool Signed>
struct min_width_and_sign
{
	static_assert(std::is_integral<T>::value, "alias must be integral");
	static_assert(sizeof(T) * kBitsPerByte >= static_cast<std::size_t>(Bits),
	              "alias must be at least N bits wide");
	static_assert(std::numeric_limits<T>::digits + (Signed ? 1 : 0) >= Bits,
	              "numeric_limits digits must be at least N");
	static_assert(std::is_signed<T>::value == Signed,
	              "alias signedness must match the family");
	enum { value = 1 };
};

template<typename Max, typename Other>
struct widest_at_least
{
	static_assert(sizeof(Max) >= sizeof(Other),
	              "intmax_t/uintmax_t must not be narrower than any sibling");
	enum { value = 1 };
};

template<typename MacroType, int Bits, bool Negative>
struct limit_macro_base
{
	static_assert(std::is_integral<MacroType>::value,
	              "limits macro must expand to an integral expression");
	static_assert(sizeof(MacroType) * kBitsPerByte >=
	                  static_cast<std::size_t>(Bits),
	              "limits macro expression must be wide enough");
	static_assert(!Negative || std::is_signed<MacroType>::value,
	              "negative limits macro must have a signed type");
	enum { value = 1 };
};

template<typename MacroType, int Bits>
struct constant_macro_base
{
	static_assert(std::is_integral<MacroType>::value,
	              "constant macro must expand to an integral expression");
	static_assert(sizeof(MacroType) * kBitsPerByte >=
	                  static_cast<std::size_t>(Bits),
	              "constant macro expression must be wide enough");
	enum { value = 1 };
};

template<typename T, int Digits, bool Signed>
struct limits_specialization
{
	static_assert(std::numeric_limits<T>::is_specialized,
	              "numeric_limits must be specialized");
	static_assert(std::numeric_limits<T>::is_integer,
	              "numeric_limits must be integer");
	static_assert(std::numeric_limits<T>::is_exact,
	              "numeric_limits must be exact");
	static_assert(std::numeric_limits<T>::radix == 2,
	              "numeric_limits radix must be 2");
	static_assert(std::numeric_limits<T>::digits + (Signed ? 1 : 0) >= Digits,
	              "numeric_limits digits must cover the required value bits");
	static_assert(std::numeric_limits<T>::is_signed == Signed,
	              "numeric_limits signedness must match the alias");
	static_assert(std::numeric_limits<T>::is_modulo == !Signed,
	              "unsigned aliases are modulo, signed aliases are not");
	enum { value = 1 };
};

}

TEST(CstdintCxx14TypeAttrs, AliasesAreHostAndStdIdenticalAcrossAllTwentyEightNames)
{
	static_assert(std::is_same<cxx14::int8_t, ::int8_t>::value, "int8_t host identity");
	static_assert(std::is_same<cxx14::int8_t, std::int8_t>::value, "int8_t std identity");
	static_assert(std::is_same<cxx14::int16_t, ::int16_t>::value, "int16_t host identity");
	static_assert(std::is_same<cxx14::int16_t, std::int16_t>::value, "int16_t std identity");
	static_assert(std::is_same<cxx14::int32_t, ::int32_t>::value, "int32_t host identity");
	static_assert(std::is_same<cxx14::int32_t, std::int32_t>::value, "int32_t std identity");
	static_assert(std::is_same<cxx14::int64_t, ::int64_t>::value, "int64_t host identity");
	static_assert(std::is_same<cxx14::int64_t, std::int64_t>::value, "int64_t std identity");
	static_assert(std::is_same<cxx14::uint8_t, ::uint8_t>::value, "uint8_t host identity");
	static_assert(std::is_same<cxx14::uint8_t, std::uint8_t>::value, "uint8_t std identity");
	static_assert(std::is_same<cxx14::uint16_t, ::uint16_t>::value, "uint16_t host identity");
	static_assert(std::is_same<cxx14::uint16_t, std::uint16_t>::value, "uint16_t std identity");
	static_assert(std::is_same<cxx14::uint32_t, ::uint32_t>::value, "uint32_t host identity");
	static_assert(std::is_same<cxx14::uint32_t, std::uint32_t>::value, "uint32_t std identity");
	static_assert(std::is_same<cxx14::uint64_t, ::uint64_t>::value, "uint64_t host identity");
	static_assert(std::is_same<cxx14::uint64_t, std::uint64_t>::value, "uint64_t std identity");

	static_assert(std::is_same<cxx14::int_least8_t, ::int_least8_t>::value, "int_least8_t host identity");
	static_assert(std::is_same<cxx14::int_least8_t, std::int_least8_t>::value, "int_least8_t std identity");
	static_assert(std::is_same<cxx14::int_least16_t, ::int_least16_t>::value, "int_least16_t host identity");
	static_assert(std::is_same<cxx14::int_least16_t, std::int_least16_t>::value, "int_least16_t std identity");
	static_assert(std::is_same<cxx14::int_least32_t, ::int_least32_t>::value, "int_least32_t host identity");
	static_assert(std::is_same<cxx14::int_least32_t, std::int_least32_t>::value, "int_least32_t std identity");
	static_assert(std::is_same<cxx14::int_least64_t, ::int_least64_t>::value, "int_least64_t host identity");
	static_assert(std::is_same<cxx14::int_least64_t, std::int_least64_t>::value, "int_least64_t std identity");
	static_assert(std::is_same<cxx14::uint_least8_t, ::uint_least8_t>::value, "uint_least8_t host identity");
	static_assert(std::is_same<cxx14::uint_least8_t, std::uint_least8_t>::value, "uint_least8_t std identity");
	static_assert(std::is_same<cxx14::uint_least16_t, ::uint_least16_t>::value, "uint_least16_t host identity");
	static_assert(std::is_same<cxx14::uint_least16_t, std::uint_least16_t>::value, "uint_least16_t std identity");
	static_assert(std::is_same<cxx14::uint_least32_t, ::uint_least32_t>::value, "uint_least32_t host identity");
	static_assert(std::is_same<cxx14::uint_least32_t, std::uint_least32_t>::value, "uint_least32_t std identity");
	static_assert(std::is_same<cxx14::uint_least64_t, ::uint_least64_t>::value, "uint_least64_t host identity");
	static_assert(std::is_same<cxx14::uint_least64_t, std::uint_least64_t>::value, "uint_least64_t std identity");

	static_assert(std::is_same<cxx14::int_fast8_t, ::int_fast8_t>::value, "int_fast8_t host identity");
	static_assert(std::is_same<cxx14::int_fast8_t, std::int_fast8_t>::value, "int_fast8_t std identity");
	static_assert(std::is_same<cxx14::int_fast16_t, ::int_fast16_t>::value, "int_fast16_t host identity");
	static_assert(std::is_same<cxx14::int_fast16_t, std::int_fast16_t>::value, "int_fast16_t std identity");
	static_assert(std::is_same<cxx14::int_fast32_t, ::int_fast32_t>::value, "int_fast32_t host identity");
	static_assert(std::is_same<cxx14::int_fast32_t, std::int_fast32_t>::value, "int_fast32_t std identity");
	static_assert(std::is_same<cxx14::int_fast64_t, ::int_fast64_t>::value, "int_fast64_t host identity");
	static_assert(std::is_same<cxx14::int_fast64_t, std::int_fast64_t>::value, "int_fast64_t std identity");
	static_assert(std::is_same<cxx14::uint_fast8_t, ::uint_fast8_t>::value, "uint_fast8_t host identity");
	static_assert(std::is_same<cxx14::uint_fast8_t, std::uint_fast8_t>::value, "uint_fast8_t std identity");
	static_assert(std::is_same<cxx14::uint_fast16_t, ::uint_fast16_t>::value, "uint_fast16_t host identity");
	static_assert(std::is_same<cxx14::uint_fast16_t, std::uint_fast16_t>::value, "uint_fast16_t std identity");
	static_assert(std::is_same<cxx14::uint_fast32_t, ::uint_fast32_t>::value, "uint_fast32_t host identity");
	static_assert(std::is_same<cxx14::uint_fast32_t, std::uint_fast32_t>::value, "uint_fast32_t std identity");
	static_assert(std::is_same<cxx14::uint_fast64_t, ::uint_fast64_t>::value, "uint_fast64_t host identity");
	static_assert(std::is_same<cxx14::uint_fast64_t, std::uint_fast64_t>::value, "uint_fast64_t std identity");

	static_assert(std::is_same<cxx14::intptr_t, ::intptr_t>::value, "intptr_t host identity");
	static_assert(std::is_same<cxx14::intptr_t, std::intptr_t>::value, "intptr_t std identity");
	static_assert(std::is_same<cxx14::uintptr_t, ::uintptr_t>::value, "uintptr_t host identity");
	static_assert(std::is_same<cxx14::uintptr_t, std::uintptr_t>::value, "uintptr_t std identity");
	static_assert(std::is_same<cxx14::intmax_t, ::intmax_t>::value, "intmax_t host identity");
	static_assert(std::is_same<cxx14::intmax_t, std::intmax_t>::value, "intmax_t std identity");
	static_assert(std::is_same<cxx14::uintmax_t, ::uintmax_t>::value, "uintmax_t host identity");
	static_assert(std::is_same<cxx14::uintmax_t, std::uintmax_t>::value, "uintmax_t std identity");

	static_assert(std::is_same<const cxx14::int32_t, const ::int32_t>::value,
	              "const int32_t identity");
	static_assert(std::is_same<volatile cxx14::int64_t, volatile ::int64_t>::value,
	              "volatile int64_t identity");
	static_assert(std::is_same<const volatile cxx14::uintptr_t,
	                           const volatile ::uintptr_t>::value,
	              "const volatile uintptr_t identity");
	static_assert(std::is_same<cxx14::intmax_t *, ::intmax_t *>::value,
	              "pointer to intmax_t identity");
	static_assert(std::is_same<const cxx14::uint8_t &, const ::uint8_t &>::value,
	              "reference to uint8_t identity");

	EXPECT_EQ(std::size_t(1), sizeof(cxx14::int8_t));
	EXPECT_EQ(std::size_t(8), sizeof(cxx14::int64_t));
	EXPECT_EQ(std::size_t(8), sizeof(cxx14::uintmax_t));
}

TEST(CstdintCxx14TypeAttrs, AliasesCarryFullTrivialScalarTypeAttributes)
{
	static_assert(scalar_type_attrs<cxx14::int8_t>::value == 1, "int8_t attrs");
	static_assert(scalar_type_attrs<cxx14::int16_t>::value == 1, "int16_t attrs");
	static_assert(scalar_type_attrs<cxx14::int32_t>::value == 1, "int32_t attrs");
	static_assert(scalar_type_attrs<cxx14::int64_t>::value == 1, "int64_t attrs");
	static_assert(scalar_type_attrs<cxx14::uint8_t>::value == 1, "uint8_t attrs");
	static_assert(scalar_type_attrs<cxx14::uint16_t>::value == 1, "uint16_t attrs");
	static_assert(scalar_type_attrs<cxx14::uint32_t>::value == 1, "uint32_t attrs");
	static_assert(scalar_type_attrs<cxx14::uint64_t>::value == 1, "uint64_t attrs");
	static_assert(scalar_type_attrs<cxx14::int_least8_t>::value == 1, "int_least8_t attrs");
	static_assert(scalar_type_attrs<cxx14::int_least16_t>::value == 1, "int_least16_t attrs");
	static_assert(scalar_type_attrs<cxx14::int_least32_t>::value == 1, "int_least32_t attrs");
	static_assert(scalar_type_attrs<cxx14::int_least64_t>::value == 1, "int_least64_t attrs");
	static_assert(scalar_type_attrs<cxx14::uint_least8_t>::value == 1, "uint_least8_t attrs");
	static_assert(scalar_type_attrs<cxx14::uint_least16_t>::value == 1, "uint_least16_t attrs");
	static_assert(scalar_type_attrs<cxx14::uint_least32_t>::value == 1, "uint_least32_t attrs");
	static_assert(scalar_type_attrs<cxx14::uint_least64_t>::value == 1, "uint_least64_t attrs");
	static_assert(scalar_type_attrs<cxx14::int_fast8_t>::value == 1, "int_fast8_t attrs");
	static_assert(scalar_type_attrs<cxx14::int_fast16_t>::value == 1, "int_fast16_t attrs");
	static_assert(scalar_type_attrs<cxx14::int_fast32_t>::value == 1, "int_fast32_t attrs");
	static_assert(scalar_type_attrs<cxx14::int_fast64_t>::value == 1, "int_fast64_t attrs");
	static_assert(scalar_type_attrs<cxx14::uint_fast8_t>::value == 1, "uint_fast8_t attrs");
	static_assert(scalar_type_attrs<cxx14::uint_fast16_t>::value == 1, "uint_fast16_t attrs");
	static_assert(scalar_type_attrs<cxx14::uint_fast32_t>::value == 1, "uint_fast32_t attrs");
	static_assert(scalar_type_attrs<cxx14::uint_fast64_t>::value == 1, "uint_fast64_t attrs");
	static_assert(scalar_type_attrs<cxx14::intptr_t>::value == 1, "intptr_t attrs");
	static_assert(scalar_type_attrs<cxx14::uintptr_t>::value == 1, "uintptr_t attrs");
	static_assert(scalar_type_attrs<cxx14::intmax_t>::value == 1, "intmax_t attrs");
	static_assert(scalar_type_attrs<cxx14::uintmax_t>::value == 1, "uintmax_t attrs");

	static_assert(std::is_signed<cxx14::int8_t>::value, "int8_t signed");
	static_assert(std::is_signed<cxx14::int16_t>::value, "int16_t signed");
	static_assert(std::is_signed<cxx14::int32_t>::value, "int32_t signed");
	static_assert(std::is_signed<cxx14::int64_t>::value, "int64_t signed");
	static_assert(std::is_signed<cxx14::int_least8_t>::value, "int_least8_t signed");
	static_assert(std::is_signed<cxx14::int_least16_t>::value, "int_least16_t signed");
	static_assert(std::is_signed<cxx14::int_least32_t>::value, "int_least32_t signed");
	static_assert(std::is_signed<cxx14::int_least64_t>::value, "int_least64_t signed");
	static_assert(std::is_signed<cxx14::int_fast8_t>::value, "int_fast8_t signed");
	static_assert(std::is_signed<cxx14::int_fast16_t>::value, "int_fast16_t signed");
	static_assert(std::is_signed<cxx14::int_fast32_t>::value, "int_fast32_t signed");
	static_assert(std::is_signed<cxx14::int_fast64_t>::value, "int_fast64_t signed");
	static_assert(std::is_signed<cxx14::intptr_t>::value, "intptr_t signed");
	static_assert(std::is_signed<cxx14::intmax_t>::value, "intmax_t signed");
	static_assert(std::is_unsigned<cxx14::uint8_t>::value, "uint8_t unsigned");
	static_assert(std::is_unsigned<cxx14::uint16_t>::value, "uint16_t unsigned");
	static_assert(std::is_unsigned<cxx14::uint32_t>::value, "uint32_t unsigned");
	static_assert(std::is_unsigned<cxx14::uint64_t>::value, "uint64_t unsigned");
	static_assert(std::is_unsigned<cxx14::uint_least8_t>::value, "uint_least8_t unsigned");
	static_assert(std::is_unsigned<cxx14::uint_least16_t>::value, "uint_least16_t unsigned");
	static_assert(std::is_unsigned<cxx14::uint_least32_t>::value, "uint_least32_t unsigned");
	static_assert(std::is_unsigned<cxx14::uint_least64_t>::value, "uint_least64_t unsigned");
	static_assert(std::is_unsigned<cxx14::uint_fast8_t>::value, "uint_fast8_t unsigned");
	static_assert(std::is_unsigned<cxx14::uint_fast16_t>::value, "uint_fast16_t unsigned");
	static_assert(std::is_unsigned<cxx14::uint_fast32_t>::value, "uint_fast32_t unsigned");
	static_assert(std::is_unsigned<cxx14::uint_fast64_t>::value, "uint_fast64_t unsigned");
	static_assert(std::is_unsigned<cxx14::uintptr_t>::value, "uintptr_t unsigned");
	static_assert(std::is_unsigned<cxx14::uintmax_t>::value, "uintmax_t unsigned");

	EXPECT_EQ(std::size_t(1), sizeof(cxx14::int8_t));
	EXPECT_EQ(std::size_t(1), sizeof(cxx14::uint8_t));
	EXPECT_TRUE(std::is_trivial<cxx14::intmax_t>::value);
}

TEST(CstdintCxx14TypeAttrs, ExactWidthAliasesHaveExactSizesAndAlignmentInvariants)
{
	static_assert(sizeof(cxx14::int8_t) == 1, "int8_t size 1");
	static_assert(sizeof(cxx14::int16_t) == 2, "int16_t size 2");
	static_assert(sizeof(cxx14::int32_t) == 4, "int32_t size 4");
	static_assert(sizeof(cxx14::int64_t) == 8, "int64_t size 8");
	static_assert(sizeof(cxx14::uint8_t) == 1, "uint8_t size 1");
	static_assert(sizeof(cxx14::uint16_t) == 2, "uint16_t size 2");
	static_assert(sizeof(cxx14::uint32_t) == 4, "uint32_t size 4");
	static_assert(sizeof(cxx14::uint64_t) == 8, "uint64_t size 8");
	static_assert(sizeof(cxx14::int8_t) * kBitsPerByte == 8, "int8_t 8 bits");
	static_assert(sizeof(cxx14::int16_t) * kBitsPerByte == 16, "int16_t 16 bits");
	static_assert(sizeof(cxx14::int32_t) * kBitsPerByte == 32, "int32_t 32 bits");
	static_assert(sizeof(cxx14::int64_t) * kBitsPerByte == 64, "int64_t 64 bits");
	static_assert(sizeof(cxx14::uint8_t) * kBitsPerByte == 8, "uint8_t 8 bits");
	static_assert(sizeof(cxx14::uint16_t) * kBitsPerByte == 16, "uint16_t 16 bits");
	static_assert(sizeof(cxx14::uint32_t) * kBitsPerByte == 32, "uint32_t 32 bits");
	static_assert(sizeof(cxx14::uint64_t) * kBitsPerByte == 64, "uint64_t 64 bits");

	static_assert(size_align_invariants<cxx14::int8_t>::value == 1, "int8_t layout");
	static_assert(size_align_invariants<cxx14::int16_t>::value == 1, "int16_t layout");
	static_assert(size_align_invariants<cxx14::int32_t>::value == 1, "int32_t layout");
	static_assert(size_align_invariants<cxx14::int64_t>::value == 1, "int64_t layout");
	static_assert(size_align_invariants<cxx14::uint8_t>::value == 1, "uint8_t layout");
	static_assert(size_align_invariants<cxx14::uint16_t>::value == 1, "uint16_t layout");
	static_assert(size_align_invariants<cxx14::uint32_t>::value == 1, "uint32_t layout");
	static_assert(size_align_invariants<cxx14::uint64_t>::value == 1, "uint64_t layout");
	static_assert(size_align_invariants<cxx14::int_least8_t>::value == 1, "int_least8_t layout");
	static_assert(size_align_invariants<cxx14::int_least16_t>::value == 1, "int_least16_t layout");
	static_assert(size_align_invariants<cxx14::int_least32_t>::value == 1, "int_least32_t layout");
	static_assert(size_align_invariants<cxx14::int_least64_t>::value == 1, "int_least64_t layout");
	static_assert(size_align_invariants<cxx14::uint_least8_t>::value == 1, "uint_least8_t layout");
	static_assert(size_align_invariants<cxx14::uint_least16_t>::value == 1, "uint_least16_t layout");
	static_assert(size_align_invariants<cxx14::uint_least32_t>::value == 1, "uint_least32_t layout");
	static_assert(size_align_invariants<cxx14::uint_least64_t>::value == 1, "uint_least64_t layout");
	static_assert(size_align_invariants<cxx14::int_fast8_t>::value == 1, "int_fast8_t layout");
	static_assert(size_align_invariants<cxx14::int_fast16_t>::value == 1, "int_fast16_t layout");
	static_assert(size_align_invariants<cxx14::int_fast32_t>::value == 1, "int_fast32_t layout");
	static_assert(size_align_invariants<cxx14::int_fast64_t>::value == 1, "int_fast64_t layout");
	static_assert(size_align_invariants<cxx14::uint_fast8_t>::value == 1, "uint_fast8_t layout");
	static_assert(size_align_invariants<cxx14::uint_fast16_t>::value == 1, "uint_fast16_t layout");
	static_assert(size_align_invariants<cxx14::uint_fast32_t>::value == 1, "uint_fast32_t layout");
	static_assert(size_align_invariants<cxx14::uint_fast64_t>::value == 1, "uint_fast64_t layout");
	static_assert(size_align_invariants<cxx14::intptr_t>::value == 1, "intptr_t layout");
	static_assert(size_align_invariants<cxx14::uintptr_t>::value == 1, "uintptr_t layout");
	static_assert(size_align_invariants<cxx14::intmax_t>::value == 1, "intmax_t layout");
	static_assert(size_align_invariants<cxx14::uintmax_t>::value == 1, "uintmax_t layout");

	static_assert(alignof(cxx14::int8_t) == 1, "int8_t align 1");
	static_assert(alignof(cxx14::uint8_t) == 1, "uint8_t align 1");
	static_assert(alignof(cxx14::int16_t) >= 1, "int16_t align >= 1");
	static_assert(alignof(cxx14::int32_t) >= 1, "int32_t align >= 1");
	static_assert(alignof(cxx14::int64_t) >= 1, "int64_t align >= 1");
	static_assert(alignof(cxx14::int64_t) == alignof(::int64_t), "int64_t align host");
	static_assert(alignof(cxx14::intptr_t) == alignof(::intptr_t), "intptr_t align host");
	static_assert(alignof(cxx14::intmax_t) == alignof(::intmax_t), "intmax_t align host");
	static_assert(alignof(cxx14::int64_t) <= sizeof(cxx14::int64_t), "int64_t align<=size");

	EXPECT_EQ(std::size_t(1), sizeof(cxx14::int8_t));
	EXPECT_EQ(std::size_t(2), sizeof(cxx14::int16_t));
	EXPECT_EQ(std::size_t(4), sizeof(cxx14::int32_t));
	EXPECT_EQ(std::size_t(8), sizeof(cxx14::int64_t));
	EXPECT_EQ(static_cast<std::size_t>(1), static_cast<std::size_t>(alignof(cxx14::int8_t)));
	EXPECT_EQ(static_cast<std::size_t>(sizeof(cxx14::int64_t)) % static_cast<std::size_t>(alignof(cxx14::int64_t)),
	          std::size_t(0));
}

TEST(CstdintCxx14TypeAttrs, LeastAndFastFamiliesMeetMinimumWidthAndSign)
{
	static_assert(min_width_and_sign<cxx14::int_least8_t, 8, true>::value == 1, "int_least8_t width");
	static_assert(min_width_and_sign<cxx14::int_least16_t, 16, true>::value == 1, "int_least16_t width");
	static_assert(min_width_and_sign<cxx14::int_least32_t, 32, true>::value == 1, "int_least32_t width");
	static_assert(min_width_and_sign<cxx14::int_least64_t, 64, true>::value == 1, "int_least64_t width");
	static_assert(min_width_and_sign<cxx14::uint_least8_t, 8, false>::value == 1, "uint_least8_t width");
	static_assert(min_width_and_sign<cxx14::uint_least16_t, 16, false>::value == 1, "uint_least16_t width");
	static_assert(min_width_and_sign<cxx14::uint_least32_t, 32, false>::value == 1, "uint_least32_t width");
	static_assert(min_width_and_sign<cxx14::uint_least64_t, 64, false>::value == 1, "uint_least64_t width");
	static_assert(min_width_and_sign<cxx14::int_fast8_t, 8, true>::value == 1, "int_fast8_t width");
	static_assert(min_width_and_sign<cxx14::int_fast16_t, 16, true>::value == 1, "int_fast16_t width");
	static_assert(min_width_and_sign<cxx14::int_fast32_t, 32, true>::value == 1, "int_fast32_t width");
	static_assert(min_width_and_sign<cxx14::int_fast64_t, 64, true>::value == 1, "int_fast64_t width");
	static_assert(min_width_and_sign<cxx14::uint_fast8_t, 8, false>::value == 1, "uint_fast8_t width");
	static_assert(min_width_and_sign<cxx14::uint_fast16_t, 16, false>::value == 1, "uint_fast16_t width");
	static_assert(min_width_and_sign<cxx14::uint_fast32_t, 32, false>::value == 1, "uint_fast32_t width");
	static_assert(min_width_and_sign<cxx14::uint_fast64_t, 64, false>::value == 1, "uint_fast64_t width");

	static_assert(sizeof(cxx14::int_least8_t) >= sizeof(cxx14::int8_t), "least8 >= exact8");
	static_assert(sizeof(cxx14::int_least16_t) >= sizeof(cxx14::int16_t), "least16 >= exact16");
	static_assert(sizeof(cxx14::int_least32_t) >= sizeof(cxx14::int32_t), "least32 >= exact32");
	static_assert(sizeof(cxx14::int_least64_t) >= sizeof(cxx14::int64_t), "least64 >= exact64");
	static_assert(sizeof(cxx14::uint_least8_t) >= sizeof(cxx14::uint8_t), "uleast8 >= exact8");
	static_assert(sizeof(cxx14::uint_least16_t) >= sizeof(cxx14::uint16_t), "uleast16 >= exact16");
	static_assert(sizeof(cxx14::uint_least32_t) >= sizeof(cxx14::uint32_t), "uleast32 >= exact32");
	static_assert(sizeof(cxx14::uint_least64_t) >= sizeof(cxx14::uint64_t), "uleast64 >= exact64");

	EXPECT_GE(sizeof(cxx14::int_least16_t), std::size_t(2));
	EXPECT_GE(sizeof(cxx14::int_least32_t), std::size_t(4));
	EXPECT_GE(sizeof(cxx14::int_least64_t), std::size_t(8));
	EXPECT_GE(sizeof(cxx14::int_fast16_t), std::size_t(2));
	EXPECT_GE(sizeof(cxx14::int_fast32_t), std::size_t(4));
	EXPECT_GE(sizeof(cxx14::int_fast64_t), std::size_t(8));
	EXPECT_GE(sizeof(cxx14::uint_fast16_t), std::size_t(2));
	EXPECT_GE(sizeof(cxx14::uint_fast32_t), std::size_t(4));
	EXPECT_GE(sizeof(cxx14::uint_fast64_t), std::size_t(8));
	EXPECT_EQ(sizeof(cxx14::int_fast16_t), sizeof(::int_fast16_t));
}

TEST(CstdintCxx14TypeAttrs, PointerAndMaxFamiliesCoverPointerAndAllIntegerWidths)
{
	static_assert(sizeof(cxx14::intptr_t) == sizeof(void *), "intptr_t == void* size");
	static_assert(sizeof(cxx14::uintptr_t) == sizeof(void *), "uintptr_t == void* size");
	static_assert(sizeof(cxx14::intptr_t) >= sizeof(void *), "intptr_t holds void*");
	static_assert(sizeof(cxx14::uintptr_t) >= sizeof(void *), "uintptr_t holds void*");
	static_assert(std::is_signed<cxx14::intptr_t>::value, "intptr_t signed");
	static_assert(std::is_unsigned<cxx14::uintptr_t>::value, "uintptr_t unsigned");

	static_assert(widest_at_least<cxx14::intmax_t, cxx14::int8_t>::value == 1, "intmax >= int8");
	static_assert(widest_at_least<cxx14::intmax_t, cxx14::int16_t>::value == 1, "intmax >= int16");
	static_assert(widest_at_least<cxx14::intmax_t, cxx14::int32_t>::value == 1, "intmax >= int32");
	static_assert(widest_at_least<cxx14::intmax_t, cxx14::int64_t>::value == 1, "intmax >= int64");
	static_assert(widest_at_least<cxx14::intmax_t, cxx14::int_least8_t>::value == 1, "intmax >= least8");
	static_assert(widest_at_least<cxx14::intmax_t, cxx14::int_least16_t>::value == 1, "intmax >= least16");
	static_assert(widest_at_least<cxx14::intmax_t, cxx14::int_least32_t>::value == 1, "intmax >= least32");
	static_assert(widest_at_least<cxx14::intmax_t, cxx14::int_least64_t>::value == 1, "intmax >= least64");
	static_assert(widest_at_least<cxx14::intmax_t, cxx14::int_fast8_t>::value == 1, "intmax >= fast8");
	static_assert(widest_at_least<cxx14::intmax_t, cxx14::int_fast16_t>::value == 1, "intmax >= fast16");
	static_assert(widest_at_least<cxx14::intmax_t, cxx14::int_fast32_t>::value == 1, "intmax >= fast32");
	static_assert(widest_at_least<cxx14::intmax_t, cxx14::int_fast64_t>::value == 1, "intmax >= fast64");
	static_assert(widest_at_least<cxx14::intmax_t, cxx14::intptr_t>::value == 1, "intmax >= intptr");
	static_assert(widest_at_least<cxx14::uintmax_t, cxx14::uint8_t>::value == 1, "uintmax >= uint8");
	static_assert(widest_at_least<cxx14::uintmax_t, cxx14::uint16_t>::value == 1, "uintmax >= uint16");
	static_assert(widest_at_least<cxx14::uintmax_t, cxx14::uint32_t>::value == 1, "uintmax >= uint32");
	static_assert(widest_at_least<cxx14::uintmax_t, cxx14::uint64_t>::value == 1, "uintmax >= uint64");
	static_assert(widest_at_least<cxx14::uintmax_t, cxx14::uint_least8_t>::value == 1, "uintmax >= uleast8");
	static_assert(widest_at_least<cxx14::uintmax_t, cxx14::uint_least16_t>::value == 1, "uintmax >= uleast16");
	static_assert(widest_at_least<cxx14::uintmax_t, cxx14::uint_least32_t>::value == 1, "uintmax >= uleast32");
	static_assert(widest_at_least<cxx14::uintmax_t, cxx14::uint_least64_t>::value == 1, "uintmax >= uleast64");
	static_assert(widest_at_least<cxx14::uintmax_t, cxx14::uint_fast8_t>::value == 1, "uintmax >= ufast8");
	static_assert(widest_at_least<cxx14::uintmax_t, cxx14::uint_fast16_t>::value == 1, "uintmax >= ufast16");
	static_assert(widest_at_least<cxx14::uintmax_t, cxx14::uint_fast32_t>::value == 1, "uintmax >= ufast32");
	static_assert(widest_at_least<cxx14::uintmax_t, cxx14::uint_fast64_t>::value == 1, "uintmax >= ufast64");
	static_assert(widest_at_least<cxx14::uintmax_t, cxx14::uintptr_t>::value == 1, "uintmax >= uintptr");
	static_assert(widest_at_least<cxx14::intmax_t, cxx14::uintmax_t>::value == 1, "intmax >= uintmax");
	static_assert(widest_at_least<cxx14::uintmax_t, cxx14::intmax_t>::value == 1, "uintmax >= intmax");

	int anchor_value = 0;
	void *anchor = &anchor_value;
	const cxx14::intptr_t as_int = reinterpret_cast<cxx14::intptr_t>(anchor);
	const cxx14::uintptr_t as_uint = reinterpret_cast<cxx14::uintptr_t>(anchor);
	EXPECT_EQ(anchor, reinterpret_cast<void *>(as_int));
	EXPECT_EQ(anchor, reinterpret_cast<void *>(as_uint));
	EXPECT_EQ(static_cast<cxx14::uintptr_t>(as_int), as_uint);
	EXPECT_EQ(std::size_t(sizeof(void *)), sizeof(cxx14::intptr_t));
	EXPECT_EQ(std::size_t(sizeof(void *)), sizeof(cxx14::uintptr_t));

	const cxx14::intmax_t big = static_cast<cxx14::intmax_t>(0x123456789ABCDEF0LL);
	EXPECT_NE(static_cast<cxx14::intmax_t>(0), big);
	EXPECT_EQ(static_cast<cxx14::int64_t>(big), static_cast<cxx14::int64_t>(0x123456789ABCDEF0LL));
}

TEST(CstdintCxx14TypeAttrs, Int8AndUint8AreCharacterTypesDistinctFromPlainChar)
{
	static_assert(std::is_same<cxx14::int8_t, signed char>::value,
	              "int8_t must be signed char");
	static_assert(std::is_same<cxx14::uint8_t, unsigned char>::value,
	              "uint8_t must be unsigned char");
	static_assert(!std::is_same<cxx14::int8_t, char>::value,
	              "int8_t must not be plain char");
	static_assert(!std::is_same<cxx14::uint8_t, char>::value,
	              "uint8_t must not be plain char");
	static_assert(!std::is_same<cxx14::int8_t, cxx14::uint8_t>::value,
	              "int8_t and uint8_t are distinct types");
	static_assert(sizeof(cxx14::int8_t) == 1, "int8_t one byte");
	static_assert(sizeof(cxx14::uint8_t) == 1, "uint8_t one byte");
	static_assert(alignof(cxx14::int8_t) == 1, "int8_t align 1");
	static_assert(alignof(cxx14::uint8_t) == 1, "uint8_t align 1");
	static_assert(std::is_signed<cxx14::int8_t>::value, "int8_t signed");
	static_assert(std::is_unsigned<cxx14::uint8_t>::value, "uint8_t unsigned");
	static_assert(std::numeric_limits<cxx14::int8_t>::digits == 7, "int8_t 7 value bits");
	static_assert(std::numeric_limits<cxx14::uint8_t>::digits == 8, "uint8_t 8 value bits");

	const char plain = 'A';
	const cxx14::int8_t s = static_cast<cxx14::int8_t>(plain);
	const cxx14::uint8_t u = static_cast<cxx14::uint8_t>(plain);
	EXPECT_EQ(65, static_cast<int>(s));
	EXPECT_EQ(65, static_cast<int>(u));
	EXPECT_EQ(-128, static_cast<int>(std::numeric_limits<cxx14::int8_t>::min()));
	EXPECT_EQ(127, static_cast<int>(std::numeric_limits<cxx14::int8_t>::max()));
	EXPECT_EQ(0, static_cast<int>(std::numeric_limits<cxx14::uint8_t>::min()));
	EXPECT_EQ(255, static_cast<int>(std::numeric_limits<cxx14::uint8_t>::max()));
	EXPECT_EQ(static_cast<int>(plain), static_cast<int>(s));
}

TEST(CstdintCxx14TypeAttrs, LimitMacrosAgreeWithNumericLimitsAndKeepTypeContract)
{
	static_assert(INT8_MIN == std::numeric_limits<cxx14::int8_t>::min(), "INT8_MIN");
	static_assert(INT8_MAX == std::numeric_limits<cxx14::int8_t>::max(), "INT8_MAX");
	static_assert(INT16_MIN == std::numeric_limits<cxx14::int16_t>::min(), "INT16_MIN");
	static_assert(INT16_MAX == std::numeric_limits<cxx14::int16_t>::max(), "INT16_MAX");
	static_assert(INT32_MIN == std::numeric_limits<cxx14::int32_t>::min(), "INT32_MIN");
	static_assert(INT32_MAX == std::numeric_limits<cxx14::int32_t>::max(), "INT32_MAX");
	static_assert(INT64_MIN == std::numeric_limits<cxx14::int64_t>::min(), "INT64_MIN");
	static_assert(INT64_MAX == std::numeric_limits<cxx14::int64_t>::max(), "INT64_MAX");
	static_assert(UINT8_MAX == std::numeric_limits<cxx14::uint8_t>::max(), "UINT8_MAX");
	static_assert(UINT16_MAX == std::numeric_limits<cxx14::uint16_t>::max(), "UINT16_MAX");
	static_assert(UINT32_MAX == std::numeric_limits<cxx14::uint32_t>::max(), "UINT32_MAX");
	static_assert(UINT64_MAX == std::numeric_limits<cxx14::uint64_t>::max(), "UINT64_MAX");
	static_assert(INT_LEAST8_MIN == std::numeric_limits<cxx14::int_least8_t>::min(), "INT_LEAST8_MIN");
	static_assert(INT_LEAST8_MAX == std::numeric_limits<cxx14::int_least8_t>::max(), "INT_LEAST8_MAX");
	static_assert(INT_LEAST16_MIN == std::numeric_limits<cxx14::int_least16_t>::min(), "INT_LEAST16_MIN");
	static_assert(INT_LEAST16_MAX == std::numeric_limits<cxx14::int_least16_t>::max(), "INT_LEAST16_MAX");
	static_assert(INT_LEAST32_MIN == std::numeric_limits<cxx14::int_least32_t>::min(), "INT_LEAST32_MIN");
	static_assert(INT_LEAST32_MAX == std::numeric_limits<cxx14::int_least32_t>::max(), "INT_LEAST32_MAX");
	static_assert(INT_LEAST64_MIN == std::numeric_limits<cxx14::int_least64_t>::min(), "INT_LEAST64_MIN");
	static_assert(INT_LEAST64_MAX == std::numeric_limits<cxx14::int_least64_t>::max(), "INT_LEAST64_MAX");
	static_assert(UINT_LEAST8_MAX == std::numeric_limits<cxx14::uint_least8_t>::max(), "UINT_LEAST8_MAX");
	static_assert(UINT_LEAST16_MAX == std::numeric_limits<cxx14::uint_least16_t>::max(), "UINT_LEAST16_MAX");
	static_assert(UINT_LEAST32_MAX == std::numeric_limits<cxx14::uint_least32_t>::max(), "UINT_LEAST32_MAX");
	static_assert(UINT_LEAST64_MAX == std::numeric_limits<cxx14::uint_least64_t>::max(), "UINT_LEAST64_MAX");
	static_assert(INT_FAST8_MIN == std::numeric_limits<cxx14::int_fast8_t>::min(), "INT_FAST8_MIN");
	static_assert(INT_FAST8_MAX == std::numeric_limits<cxx14::int_fast8_t>::max(), "INT_FAST8_MAX");
	static_assert(INT_FAST16_MIN == std::numeric_limits<cxx14::int_fast16_t>::min(), "INT_FAST16_MIN");
	static_assert(INT_FAST16_MAX == std::numeric_limits<cxx14::int_fast16_t>::max(), "INT_FAST16_MAX");
	static_assert(INT_FAST32_MIN == std::numeric_limits<cxx14::int_fast32_t>::min(), "INT_FAST32_MIN");
	static_assert(INT_FAST32_MAX == std::numeric_limits<cxx14::int_fast32_t>::max(), "INT_FAST32_MAX");
	static_assert(INT_FAST64_MIN == std::numeric_limits<cxx14::int_fast64_t>::min(), "INT_FAST64_MIN");
	static_assert(INT_FAST64_MAX == std::numeric_limits<cxx14::int_fast64_t>::max(), "INT_FAST64_MAX");
	static_assert(UINT_FAST8_MAX == std::numeric_limits<cxx14::uint_fast8_t>::max(), "UINT_FAST8_MAX");
	static_assert(UINT_FAST16_MAX == std::numeric_limits<cxx14::uint_fast16_t>::max(), "UINT_FAST16_MAX");
	static_assert(UINT_FAST32_MAX == std::numeric_limits<cxx14::uint_fast32_t>::max(), "UINT_FAST32_MAX");
	static_assert(UINT_FAST64_MAX == std::numeric_limits<cxx14::uint_fast64_t>::max(), "UINT_FAST64_MAX");
	static_assert(INTPTR_MIN == std::numeric_limits<cxx14::intptr_t>::min(), "INTPTR_MIN");
	static_assert(INTPTR_MAX == std::numeric_limits<cxx14::intptr_t>::max(), "INTPTR_MAX");
	static_assert(UINTPTR_MAX == std::numeric_limits<cxx14::uintptr_t>::max(), "UINTPTR_MAX");
	static_assert(INTMAX_MIN == std::numeric_limits<cxx14::intmax_t>::min(), "INTMAX_MIN");
	static_assert(INTMAX_MAX == std::numeric_limits<cxx14::intmax_t>::max(), "INTMAX_MAX");
	static_assert(UINTMAX_MAX == std::numeric_limits<cxx14::uintmax_t>::max(), "UINTMAX_MAX");
	static_assert(PTRDIFF_MIN == std::numeric_limits<cxx14::ptrdiff_t>::min(), "PTRDIFF_MIN");
	static_assert(PTRDIFF_MAX == std::numeric_limits<cxx14::ptrdiff_t>::max(), "PTRDIFF_MAX");
	static_assert(SIZE_MAX == std::numeric_limits<cxx14::size_t>::max(), "SIZE_MAX");

	static_assert(limit_macro_base<decltype(INT8_MIN), 8, true>::value == 1, "INT8_MIN type");
	static_assert(limit_macro_base<decltype(INT8_MAX), 8, true>::value == 1, "INT8_MAX type");
	static_assert(limit_macro_base<decltype(INT16_MIN), 16, true>::value == 1, "INT16_MIN type");
	static_assert(limit_macro_base<decltype(INT16_MAX), 16, true>::value == 1, "INT16_MAX type");
	static_assert(limit_macro_base<decltype(INT32_MIN), 32, true>::value == 1, "INT32_MIN type");
	static_assert(limit_macro_base<decltype(INT32_MAX), 32, true>::value == 1, "INT32_MAX type");
	static_assert(limit_macro_base<decltype(INT64_MIN), 64, true>::value == 1, "INT64_MIN type");
	static_assert(limit_macro_base<decltype(INT64_MAX), 64, true>::value == 1, "INT64_MAX type");
	static_assert(limit_macro_base<decltype(UINT8_MAX), 8, false>::value == 1, "UINT8_MAX type");
	static_assert(limit_macro_base<decltype(UINT16_MAX), 16, false>::value == 1, "UINT16_MAX type");
	static_assert(limit_macro_base<decltype(UINT32_MAX), 32, false>::value == 1, "UINT32_MAX type");
	static_assert(limit_macro_base<decltype(UINT64_MAX), 64, false>::value == 1, "UINT64_MAX type");
	static_assert(limit_macro_base<decltype(INT_LEAST8_MIN), 8, true>::value == 1, "INT_LEAST8_MIN type");
	static_assert(limit_macro_base<decltype(INT_LEAST8_MAX), 8, true>::value == 1, "INT_LEAST8_MAX type");
	static_assert(limit_macro_base<decltype(INT_LEAST16_MIN), 16, true>::value == 1, "INT_LEAST16_MIN type");
	static_assert(limit_macro_base<decltype(INT_LEAST16_MAX), 16, true>::value == 1, "INT_LEAST16_MAX type");
	static_assert(limit_macro_base<decltype(INT_LEAST32_MIN), 32, true>::value == 1, "INT_LEAST32_MIN type");
	static_assert(limit_macro_base<decltype(INT_LEAST32_MAX), 32, true>::value == 1, "INT_LEAST32_MAX type");
	static_assert(limit_macro_base<decltype(INT_LEAST64_MIN), 64, true>::value == 1, "INT_LEAST64_MIN type");
	static_assert(limit_macro_base<decltype(INT_LEAST64_MAX), 64, true>::value == 1, "INT_LEAST64_MAX type");
	static_assert(limit_macro_base<decltype(UINT_LEAST8_MAX), 8, false>::value == 1, "UINT_LEAST8_MAX type");
	static_assert(limit_macro_base<decltype(UINT_LEAST16_MAX), 16, false>::value == 1, "UINT_LEAST16_MAX type");
	static_assert(limit_macro_base<decltype(UINT_LEAST32_MAX), 32, false>::value == 1, "UINT_LEAST32_MAX type");
	static_assert(limit_macro_base<decltype(UINT_LEAST64_MAX), 64, false>::value == 1, "UINT_LEAST64_MAX type");
	static_assert(limit_macro_base<decltype(INT_FAST8_MIN), 8, true>::value == 1, "INT_FAST8_MIN type");
	static_assert(limit_macro_base<decltype(INT_FAST8_MAX), 8, true>::value == 1, "INT_FAST8_MAX type");
	static_assert(limit_macro_base<decltype(INT_FAST16_MIN), 16, true>::value == 1, "INT_FAST16_MIN type");
	static_assert(limit_macro_base<decltype(INT_FAST16_MAX), 16, true>::value == 1, "INT_FAST16_MAX type");
	static_assert(limit_macro_base<decltype(INT_FAST32_MIN), 32, true>::value == 1, "INT_FAST32_MIN type");
	static_assert(limit_macro_base<decltype(INT_FAST32_MAX), 32, true>::value == 1, "INT_FAST32_MAX type");
	static_assert(limit_macro_base<decltype(INT_FAST64_MIN), 64, true>::value == 1, "INT_FAST64_MIN type");
	static_assert(limit_macro_base<decltype(INT_FAST64_MAX), 64, true>::value == 1, "INT_FAST64_MAX type");
	static_assert(limit_macro_base<decltype(UINT_FAST8_MAX), 8, false>::value == 1, "UINT_FAST8_MAX type");
	static_assert(limit_macro_base<decltype(UINT_FAST16_MAX), 16, false>::value == 1, "UINT_FAST16_MAX type");
	static_assert(limit_macro_base<decltype(UINT_FAST32_MAX), 32, false>::value == 1, "UINT_FAST32_MAX type");
	static_assert(limit_macro_base<decltype(UINT_FAST64_MAX), 64, false>::value == 1, "UINT_FAST64_MAX type");
	static_assert(limit_macro_base<decltype(INTPTR_MIN), 32, true>::value == 1, "INTPTR_MIN type");
	static_assert(limit_macro_base<decltype(INTPTR_MAX), 32, true>::value == 1, "INTPTR_MAX type");
	static_assert(limit_macro_base<decltype(UINTPTR_MAX), 32, false>::value == 1, "UINTPTR_MAX type");
	static_assert(limit_macro_base<decltype(INTMAX_MIN), 64, true>::value == 1, "INTMAX_MIN type");
	static_assert(limit_macro_base<decltype(INTMAX_MAX), 64, true>::value == 1, "INTMAX_MAX type");
	static_assert(limit_macro_base<decltype(UINTMAX_MAX), 64, false>::value == 1, "UINTMAX_MAX type");
	static_assert(limit_macro_base<decltype(PTRDIFF_MIN), 32, true>::value == 1, "PTRDIFF_MIN type");
	static_assert(limit_macro_base<decltype(PTRDIFF_MAX), 32, true>::value == 1, "PTRDIFF_MAX type");
	static_assert(limit_macro_base<decltype(SIZE_MAX), 32, false>::value == 1, "SIZE_MAX type");

	const cxx14::int8_t i8 = INT8_MIN;
	const cxx14::uint16_t u16 = UINT16_MAX;
	const cxx14::int64_t i64 = INT64_MAX;
	const cxx14::uint64_t u64 = UINT64_MAX;
	const cxx14::size_t sz = SIZE_MAX;
	const cxx14::ptrdiff_t pd = PTRDIFF_MAX;
	EXPECT_EQ(-128, static_cast<int>(i8));
	EXPECT_EQ(65535, static_cast<int>(u16));
	EXPECT_EQ(static_cast<cxx14::int64_t>(9223372036854775807LL), i64);
	EXPECT_EQ(static_cast<cxx14::uint64_t>(18446744073709551615ULL), u64);
	EXPECT_EQ(static_cast<cxx14::size_t>(-1), sz);
	EXPECT_GT(pd, static_cast<cxx14::ptrdiff_t>(0));
	EXPECT_LT(PTRDIFF_MIN, static_cast<cxx14::ptrdiff_t>(0));
}

TEST(CstdintCxx14TypeAttrs, ConstantMacrosHaveExpectedValuesAndHostDefinedTypes)
{
	static_assert(INT8_C(127) == INT8_MAX, "INT8_C max");
	static_assert(INT16_C(32767) == INT16_MAX, "INT16_C max");
	static_assert(INT32_C(2147483647) == INT32_MAX, "INT32_C max");
	static_assert(INT64_C(9223372036854775807) == INT64_MAX, "INT64_C max");
	static_assert(INTMAX_C(9223372036854775807) == INTMAX_MAX, "INTMAX_C max");
	static_assert(UINT8_C(255) == UINT8_MAX, "UINT8_C max");
	static_assert(UINT16_C(65535) == UINT16_MAX, "UINT16_C max");
	static_assert(UINT32_C(4294967295) == UINT32_MAX, "UINT32_C max");
	static_assert(UINT64_C(18446744073709551615) == UINT64_MAX, "UINT64_C max");
	static_assert(UINTMAX_C(18446744073709551615) == UINTMAX_MAX, "UINTMAX_C max");
	static_assert(INT8_C(-127) - 1 == INT8_MIN, "INT8_C min");
	static_assert(INT64_C(-9223372036854775807) - 1 == INT64_MIN, "INT64_C min");
	static_assert(INTMAX_C(-9223372036854775807) - 1 == INTMAX_MIN, "INTMAX_C min");
	static_assert(INT8_C(0) == 0, "INT8_C zero");
	static_assert(UINT64_C(0) == 0, "UINT64_C zero");

	static_assert(constant_macro_base<decltype(INT8_C(1)), 8>::value == 1, "INT8_C type");
	static_assert(constant_macro_base<decltype(INT16_C(1)), 16>::value == 1, "INT16_C type");
	static_assert(constant_macro_base<decltype(INT32_C(1)), 32>::value == 1, "INT32_C type");
	static_assert(constant_macro_base<decltype(INT64_C(1)), 64>::value == 1, "INT64_C type");
	static_assert(constant_macro_base<decltype(INTMAX_C(1)), 64>::value == 1, "INTMAX_C type");
	static_assert(constant_macro_base<decltype(UINT8_C(1)), 8>::value == 1, "UINT8_C type");
	static_assert(constant_macro_base<decltype(UINT16_C(1)), 16>::value == 1, "UINT16_C type");
	static_assert(constant_macro_base<decltype(UINT32_C(1)), 32>::value == 1, "UINT32_C type");
	static_assert(constant_macro_base<decltype(UINT64_C(1)), 64>::value == 1, "UINT64_C type");
	static_assert(constant_macro_base<decltype(UINTMAX_C(1)), 64>::value == 1, "UINTMAX_C type");
	static_assert(std::is_signed<decltype(INT8_C(1))>::value, "INT8_C signed");
	static_assert(std::is_signed<decltype(INT16_C(1))>::value, "INT16_C signed");
	static_assert(std::is_signed<decltype(INT32_C(1))>::value, "INT32_C signed");
	static_assert(std::is_signed<decltype(INT64_C(1))>::value, "INT64_C signed");
	static_assert(std::is_signed<decltype(INTMAX_C(1))>::value, "INTMAX_C signed");
	static_assert(std::is_unsigned<decltype(UINT32_C(1))>::value, "UINT32_C unsigned");
	static_assert(std::is_unsigned<decltype(UINT64_C(1))>::value, "UINT64_C unsigned");
	static_assert(std::is_unsigned<decltype(UINTMAX_C(1))>::value, "UINTMAX_C unsigned");
	static_assert(UINT8_C(255) > 0, "UINT8_C positive");
	static_assert(UINT16_C(65535) > 0, "UINT16_C positive");
	static_assert(std::is_same<decltype(INTMAX_C(1)), cxx14::intmax_t>::value
	              || sizeof(decltype(INTMAX_C(1))) == sizeof(cxx14::intmax_t),
	              "INTMAX_C matches intmax_t width");
	static_assert(std::is_same<decltype(UINTMAX_C(1)), cxx14::uintmax_t>::value
	              || sizeof(decltype(UINTMAX_C(1))) == sizeof(cxx14::uintmax_t),
	              "UINTMAX_C matches uintmax_t width");

	const cxx14::int64_t neg = INT64_C(-9223372036854775807) - 1;
	EXPECT_EQ(std::numeric_limits<cxx14::int64_t>::min(), neg);
	EXPECT_EQ(cxx14::uint32_t(4294967295u), UINT32_C(4294967295));
	EXPECT_EQ(cxx14::uint64_t(18446744073709551615ULL), UINT64_C(18446744073709551615));
	EXPECT_EQ(cxx14::intmax_t(9223372036854775807LL), INTMAX_C(9223372036854775807));
	EXPECT_EQ(cxx14::uintmax_t(18446744073709551615ULL), UINTMAX_C(18446744073709551615));
}

TEST(CstdintCxx14TypeAttrs, SizeAndDifferenceMacrosMatchCstddefAliases)
{
	static_assert(std::is_same<decltype(SIZE_MAX), cxx14::size_t>::value,
	              "SIZE_MAX has type cxx14::size_t");
	static_assert(std::is_same<decltype(PTRDIFF_MAX), cxx14::ptrdiff_t>::value,
	              "PTRDIFF_MAX has type cxx14::ptrdiff_t");
	static_assert(std::is_same<decltype(PTRDIFF_MIN), cxx14::ptrdiff_t>::value,
	              "PTRDIFF_MIN has type cxx14::ptrdiff_t");
	static_assert(std::is_unsigned<decltype(SIZE_MAX)>::value, "SIZE_MAX unsigned");
	static_assert(std::is_signed<decltype(PTRDIFF_MAX)>::value, "PTRDIFF_MAX signed");
	static_assert(std::is_signed<decltype(PTRDIFF_MIN)>::value, "PTRDIFF_MIN signed");
	static_assert(sizeof(SIZE_MAX) == sizeof(cxx14::size_t), "SIZE_MAX width");
	static_assert(sizeof(PTRDIFF_MAX) == sizeof(cxx14::ptrdiff_t), "PTRDIFF_MAX width");
	static_assert(sizeof(PTRDIFF_MIN) == sizeof(cxx14::ptrdiff_t), "PTRDIFF_MIN width");
	static_assert(SIZE_MAX == static_cast<cxx14::size_t>(-1), "SIZE_MAX all ones");
	static_assert(PTRDIFF_MIN == -PTRDIFF_MAX - 1, "PTRDIFF two's complement span");
	static_assert(PTRDIFF_MAX > 0, "PTRDIFF_MAX positive");
	static_assert(PTRDIFF_MIN < 0, "PTRDIFF_MIN negative");
	static_assert(sizeof(cxx14::size_t) == sizeof(cxx14::ptrdiff_t),
	              "size_t and ptrdiff_t share width on supported targets");
	static_assert(sizeof(cxx14::size_t) * kBitsPerByte >= 32, "size_t >= 32 bits");
	static_assert(sizeof(cxx14::ptrdiff_t) * kBitsPerByte >= 32, "ptrdiff_t >= 32 bits");

	EXPECT_EQ(std::numeric_limits<cxx14::size_t>::max(), SIZE_MAX);
	EXPECT_EQ(std::numeric_limits<cxx14::ptrdiff_t>::max(), PTRDIFF_MAX);
	EXPECT_EQ(std::numeric_limits<cxx14::ptrdiff_t>::min(), PTRDIFF_MIN);
	EXPECT_LT(PTRDIFF_MIN, static_cast<cxx14::ptrdiff_t>(0));
	EXPECT_GT(PTRDIFF_MAX, static_cast<cxx14::ptrdiff_t>(0));
	EXPECT_EQ(static_cast<cxx14::size_t>(-1), SIZE_MAX);
}

TEST(CstdintCxx14TypeAttrs, NumericLimitsSpecializationsAreExactAndConsistentWithAliases)
{
	static_assert(std::numeric_limits<cxx14::int8_t>::digits == 7, "int8_t exact digits");
	static_assert(std::numeric_limits<cxx14::int16_t>::digits == 15, "int16_t exact digits");
	static_assert(std::numeric_limits<cxx14::int32_t>::digits == 31, "int32_t exact digits");
	static_assert(std::numeric_limits<cxx14::int64_t>::digits == 63, "int64_t exact digits");
	static_assert(std::numeric_limits<cxx14::uint8_t>::digits == 8, "uint8_t exact digits");
	static_assert(std::numeric_limits<cxx14::uint16_t>::digits == 16, "uint16_t exact digits");
	static_assert(std::numeric_limits<cxx14::uint32_t>::digits == 32, "uint32_t exact digits");
	static_assert(std::numeric_limits<cxx14::uint64_t>::digits == 64, "uint64_t exact digits");
	static_assert(limits_specialization<cxx14::int8_t, 7, true>::value == 1, "int8_t limits");
	static_assert(limits_specialization<cxx14::int16_t, 15, true>::value == 1, "int16_t limits");
	static_assert(limits_specialization<cxx14::int32_t, 31, true>::value == 1, "int32_t limits");
	static_assert(limits_specialization<cxx14::int64_t, 63, true>::value == 1, "int64_t limits");
	static_assert(limits_specialization<cxx14::uint8_t, 8, false>::value == 1, "uint8_t limits");
	static_assert(limits_specialization<cxx14::uint16_t, 16, false>::value == 1, "uint16_t limits");
	static_assert(limits_specialization<cxx14::uint32_t, 32, false>::value == 1, "uint32_t limits");
	static_assert(limits_specialization<cxx14::uint64_t, 64, false>::value == 1, "uint64_t limits");
	static_assert(limits_specialization<cxx14::int_least8_t, 7, true>::value == 1, "int_least8_t limits");
	static_assert(limits_specialization<cxx14::int_least16_t, 15, true>::value == 1, "int_least16_t limits");
	static_assert(limits_specialization<cxx14::int_least32_t, 31, true>::value == 1, "int_least32_t limits");
	static_assert(limits_specialization<cxx14::int_least64_t, 63, true>::value == 1, "int_least64_t limits");
	static_assert(limits_specialization<cxx14::uint_least8_t, 8, false>::value == 1, "uint_least8_t limits");
	static_assert(limits_specialization<cxx14::uint_least16_t, 16, false>::value == 1, "uint_least16_t limits");
	static_assert(limits_specialization<cxx14::uint_least32_t, 32, false>::value == 1, "uint_least32_t limits");
	static_assert(limits_specialization<cxx14::uint_least64_t, 64, false>::value == 1, "uint_least64_t limits");
	static_assert(limits_specialization<cxx14::int_fast8_t, 7, true>::value == 1, "int_fast8_t limits");
	static_assert(limits_specialization<cxx14::int_fast16_t, 15, true>::value == 1, "int_fast16_t limits");
	static_assert(limits_specialization<cxx14::int_fast32_t, 31, true>::value == 1, "int_fast32_t limits");
	static_assert(limits_specialization<cxx14::int_fast64_t, 63, true>::value == 1, "int_fast64_t limits");
	static_assert(limits_specialization<cxx14::uint_fast8_t, 8, false>::value == 1, "uint_fast8_t limits");
	static_assert(limits_specialization<cxx14::uint_fast16_t, 16, false>::value == 1, "uint_fast16_t limits");
	static_assert(limits_specialization<cxx14::uint_fast32_t, 32, false>::value == 1, "uint_fast32_t limits");
	static_assert(limits_specialization<cxx14::uint_fast64_t, 64, false>::value == 1, "uint_fast64_t limits");
	static_assert(limits_specialization<cxx14::intptr_t, 31, true>::value == 1, "intptr_t limits");
	static_assert(limits_specialization<cxx14::uintptr_t, 32, false>::value == 1, "uintptr_t limits");
	static_assert(limits_specialization<cxx14::intmax_t, 63, true>::value == 1, "intmax_t limits");
	static_assert(limits_specialization<cxx14::uintmax_t, 64, false>::value == 1, "uintmax_t limits");
	static_assert(limits_specialization<cxx14::size_t, 32, false>::value == 1, "size_t limits");
	static_assert(limits_specialization<cxx14::ptrdiff_t, 31, true>::value == 1, "ptrdiff_t limits");

	EXPECT_EQ(std::numeric_limits<::int64_t>::max(), std::numeric_limits<cxx14::int64_t>::max());
	EXPECT_EQ(std::numeric_limits<::uint64_t>::max(), std::numeric_limits<cxx14::uint64_t>::max());
	EXPECT_EQ(std::numeric_limits<::intptr_t>::min(), std::numeric_limits<cxx14::intptr_t>::min());
	EXPECT_EQ(std::numeric_limits<::uintmax_t>::max(), std::numeric_limits<cxx14::uintmax_t>::max());
	EXPECT_TRUE(std::numeric_limits<cxx14::uint8_t>::is_modulo);
	EXPECT_FALSE(std::numeric_limits<cxx14::int8_t>::is_modulo);
	EXPECT_EQ(std::size_t(64), static_cast<std::size_t>(std::numeric_limits<cxx14::uint64_t>::digits));
	EXPECT_EQ(std::size_t(63), static_cast<std::size_t>(std::numeric_limits<cxx14::int64_t>::digits));
}
