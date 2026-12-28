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
	static_assert(std::is_same<cxx14::size_t, std::size_t>::value,
	              "cxx14::size_t must be the same type as std::size_t");
	static_assert(std::is_same<cxx14::ptrdiff_t, std::ptrdiff_t>::value,
	              "cxx14::ptrdiff_t must be the same type as std::ptrdiff_t");

	static_assert(std::is_integral<cxx14::size_t>::value, "size_t must be integral");
	static_assert(std::is_unsigned<cxx14::size_t>::value, "size_t must be unsigned");
	static_assert(!std::is_signed<cxx14::size_t>::value, "size_t must not be signed");
	static_assert(std::is_integral<cxx14::ptrdiff_t>::value, "ptrdiff_t must be integral");
	static_assert(std::is_signed<cxx14::ptrdiff_t>::value, "ptrdiff_t must be signed");
	static_assert(!std::is_unsigned<cxx14::ptrdiff_t>::value, "ptrdiff_t must not be unsigned");

	static_assert(!std::is_class<cxx14::size_t>::value, "size_t must not be a class");
	static_assert(!std::is_enum<cxx14::size_t>::value, "size_t must not be an enum");
	static_assert(!std::is_pointer<cxx14::size_t>::value, "size_t must not be a pointer");
	static_assert(!std::is_reference<cxx14::size_t>::value, "size_t must not be a reference");
	static_assert(!std::is_array<cxx14::size_t>::value, "size_t must not be an array");
	static_assert(!std::is_function<cxx14::size_t>::value, "size_t must not be a function");
	static_assert(std::is_same<cxx14::size_t, typename std::remove_cv<cxx14::size_t>::type>::value,
	              "size_t must carry no cv qualification");
	static_assert(std::is_same<cxx14::ptrdiff_t, typename std::remove_cv<cxx14::ptrdiff_t>::type>::value,
	              "ptrdiff_t must carry no cv qualification");

	static_assert(std::is_scalar<cxx14::size_t>::value && std::is_scalar<cxx14::ptrdiff_t>::value,
	              "size types must be scalar");
	static_assert(std::is_trivial<cxx14::size_t>::value && std::is_trivial<cxx14::ptrdiff_t>::value,
	              "size types must be trivial");
	static_assert(std::is_standard_layout<cxx14::size_t>::value
	                  && std::is_standard_layout<cxx14::ptrdiff_t>::value,
	              "size types must be standard-layout");
	static_assert(std::is_pod<cxx14::size_t>::value && std::is_pod<cxx14::ptrdiff_t>::value,
	              "size types must be POD");
	static_assert(std::is_literal_type<cxx14::size_t>::value
	                  && std::is_literal_type<cxx14::ptrdiff_t>::value,
	              "size types must be literal types");
	static_assert(!std::is_final<cxx14::size_t>::value && !std::is_final<cxx14::ptrdiff_t>::value,
	              "scalar size types are never final");
	static_assert(!std::is_empty<cxx14::size_t>::value && !std::is_polymorphic<cxx14::size_t>::value
	                  && !std::is_abstract<cxx14::size_t>::value,
	              "scalar size types are not class kinds");

	static_assert(sizeof(cxx14::size_t) == sizeof(std::size_t), "size_t width must match std");
	static_assert(sizeof(cxx14::ptrdiff_t) == sizeof(std::ptrdiff_t), "ptrdiff_t width must match std");
	static_assert(alignof(cxx14::size_t) == alignof(std::size_t), "size_t alignment must match std");
	static_assert(alignof(cxx14::ptrdiff_t) == alignof(std::ptrdiff_t),
	              "ptrdiff_t alignment must match std");
	static_assert(std::is_same<decltype(sizeof(int)), cxx14::size_t>::value,
	              "sizeof result type must be cxx14::size_t");
	static_assert(
	    std::is_same<decltype(static_cast<int *>(0) - static_cast<int *>(0)), cxx14::ptrdiff_t>::value,
	    "pointer difference type must be cxx14::ptrdiff_t");

	EXPECT_EQ(sizeof(std::size_t), sizeof(cxx14::size_t));
	EXPECT_EQ(sizeof(std::ptrdiff_t), sizeof(cxx14::ptrdiff_t));

	cxx14::size_t count = 9;
	cxx14::ptrdiff_t delta = -4;
	EXPECT_EQ(static_cast<cxx14::size_t>(5), count + delta);
	int values[3] = {0, 1, 2};
	cxx14::ptrdiff_t span = &values[2] - &values[0];
	EXPECT_EQ(static_cast<cxx14::ptrdiff_t>(2), span);
}

TEST(CstddefCxx14TypeAttrs, MaxAlignIsPodLiteralStandardLayoutAndNonPolymorphic)
{
	static_assert(std::is_pod<CxMaxAlign>::value, "max_align_t must be POD");
	static_assert(std::is_trivial<CxMaxAlign>::value, "max_align_t must be trivial");
	static_assert(std::is_trivially_copyable<CxMaxAlign>::value,
	              "max_align_t must be trivially copyable");
	static_assert(std::is_standard_layout<CxMaxAlign>::value,
	              "max_align_t must be standard-layout");
	static_assert(std::is_literal_type<CxMaxAlign>::value, "max_align_t must be a literal type");
	static_assert(!std::is_empty<CxMaxAlign>::value, "max_align_t must not be empty");
	static_assert(!std::is_polymorphic<CxMaxAlign>::value, "max_align_t must not be polymorphic");
	static_assert(!std::is_abstract<CxMaxAlign>::value, "max_align_t must not be abstract");
	static_assert(!std::is_final<CxMaxAlign>::value, "max_align_t must not be final");
	static_assert(std::is_class<CxMaxAlign>::value,
	              "cxx14::max_align_t is the 4-member aggregate class (GCC 6.4 stddef.h shape)");
	static_assert(std::is_union<CxMaxAlign>::value == false, "max_align_t must not be a union");

	static_assert(std::is_standard_layout<DerivedFromMaxAlign>::value,
	              "empty derivation from aggregate POD is standard-layout");
	static_assert(alignof(DerivedFromMaxAlign) == alignof(CxMaxAlign),
	              "derivation must not weaken alignment");
	static_assert(sizeof(DerivedFromMaxAlign) >= sizeof(CxMaxAlign),
	              "derived object must at least contain the base");
	static DerivedFromMaxAlign derived = {};
	EXPECT_EQ(0u, reinterpret_cast<std::uintptr_t>(&derived) % alignof(CxMaxAlign));
}

TEST(CstddefCxx14TypeAttrs, MaxAlignTypeAttributeMatrixMatchesStd)
{
	static_assert(std::is_trivial<CxMaxAlign>::value == std::is_trivial<StdMaxAlign>::value,
	              "is_trivial parity with std::max_align_t");
	static_assert(std::is_trivially_copyable<CxMaxAlign>::value
	                  == std::is_trivially_copyable<StdMaxAlign>::value,
	              "is_trivially_copyable parity with std::max_align_t");
	static_assert(std::is_standard_layout<CxMaxAlign>::value
	                  == std::is_standard_layout<StdMaxAlign>::value,
	              "is_standard_layout parity with std::max_align_t");
	static_assert(std::is_pod<CxMaxAlign>::value == std::is_pod<StdMaxAlign>::value,
	              "is_pod parity with std::max_align_t");
	static_assert(std::is_literal_type<CxMaxAlign>::value == std::is_literal_type<StdMaxAlign>::value,
	              "is_literal_type parity with std::max_align_t");
	static_assert(std::is_empty<CxMaxAlign>::value == std::is_empty<StdMaxAlign>::value,
	              "is_empty parity with std::max_align_t");
	static_assert(std::is_polymorphic<CxMaxAlign>::value == std::is_polymorphic<StdMaxAlign>::value,
	              "is_polymorphic parity with std::max_align_t");
	static_assert(std::is_abstract<CxMaxAlign>::value == std::is_abstract<StdMaxAlign>::value,
	              "is_abstract parity with std::max_align_t");
	static_assert(std::is_final<CxMaxAlign>::value == std::is_final<StdMaxAlign>::value,
	              "is_final parity with std::max_align_t");

	static_assert(std::is_default_constructible<CxMaxAlign>::value
	                  == std::is_default_constructible<StdMaxAlign>::value,
	              "is_default_constructible parity with std::max_align_t");
	static_assert(std::is_copy_constructible<CxMaxAlign>::value
	                  == std::is_copy_constructible<StdMaxAlign>::value,
	              "is_copy_constructible parity with std::max_align_t");
	static_assert(std::is_move_constructible<CxMaxAlign>::value
	                  == std::is_move_constructible<StdMaxAlign>::value,
	              "is_move_constructible parity with std::max_align_t");
	static_assert(std::is_copy_assignable<CxMaxAlign>::value
	                  == std::is_copy_assignable<StdMaxAlign>::value,
	              "is_copy_assignable parity with std::max_align_t");
	static_assert(std::is_move_assignable<CxMaxAlign>::value
	                  == std::is_move_assignable<StdMaxAlign>::value,
	              "is_move_assignable parity with std::max_align_t");
	static_assert(std::is_destructible<CxMaxAlign>::value
	                  == std::is_destructible<StdMaxAlign>::value,
	              "is_destructible parity with std::max_align_t");

	static_assert(std::is_trivially_default_constructible<CxMaxAlign>::value
	                  == std::is_trivially_default_constructible<StdMaxAlign>::value,
	              "is_trivially_default_constructible parity with std::max_align_t");
	static_assert(std::is_trivially_copy_constructible<CxMaxAlign>::value
	                  == std::is_trivially_copy_constructible<StdMaxAlign>::value,
	              "is_trivially_copy_constructible parity with std::max_align_t");
	static_assert(std::is_trivially_move_constructible<CxMaxAlign>::value
	                  == std::is_trivially_move_constructible<StdMaxAlign>::value,
	              "is_trivially_move_constructible parity with std::max_align_t");
	static_assert(std::is_trivially_copy_assignable<CxMaxAlign>::value
	                  == std::is_trivially_copy_assignable<StdMaxAlign>::value,
	              "is_trivially_copy_assignable parity with std::max_align_t");
	static_assert(std::is_trivially_move_assignable<CxMaxAlign>::value
	                  == std::is_trivially_move_assignable<StdMaxAlign>::value,
	              "is_trivially_move_assignable parity with std::max_align_t");
	static_assert(std::is_trivially_destructible<CxMaxAlign>::value
	                  == std::is_trivially_destructible<StdMaxAlign>::value,
	              "is_trivially_destructible parity with std::max_align_t");

	static_assert(std::is_nothrow_default_constructible<CxMaxAlign>::value
	                  == std::is_nothrow_default_constructible<StdMaxAlign>::value,
	              "is_nothrow_default_constructible parity with std::max_align_t");
	static_assert(std::is_nothrow_copy_constructible<CxMaxAlign>::value
	                  == std::is_nothrow_copy_constructible<StdMaxAlign>::value,
	              "is_nothrow_copy_constructible parity with std::max_align_t");
	static_assert(std::is_nothrow_move_constructible<CxMaxAlign>::value
	                  == std::is_nothrow_move_constructible<StdMaxAlign>::value,
	              "is_nothrow_move_constructible parity with std::max_align_t");
	static_assert(std::is_nothrow_copy_assignable<CxMaxAlign>::value
	                  == std::is_nothrow_copy_assignable<StdMaxAlign>::value,
	              "is_nothrow_copy_assignable parity with std::max_align_t");
	static_assert(std::is_nothrow_move_assignable<CxMaxAlign>::value
	                  == std::is_nothrow_move_assignable<StdMaxAlign>::value,
	              "is_nothrow_move_assignable parity with std::max_align_t");
	static_assert(std::is_nothrow_destructible<CxMaxAlign>::value
	                  == std::is_nothrow_destructible<StdMaxAlign>::value,
	              "is_nothrow_destructible parity with std::max_align_t");

	CxMaxAlign value = {};
	EXPECT_TRUE(std::is_pod<CxMaxAlign>::value);
	EXPECT_TRUE(std::is_literal_type<CxMaxAlign>::value);
	EXPECT_FALSE(std::is_final<CxMaxAlign>::value);
	EXPECT_FALSE(std::is_polymorphic<CxMaxAlign>::value);
	(void)value;
}

TEST(CstddefCxx14TypeAttrs, MaxAlignCoversScalarAndPointerAlignments)
{
	static_assert(alignof(CxMaxAlign) >= alignof(bool), "align must cover bool");
	static_assert(alignof(CxMaxAlign) >= alignof(char), "align must cover char");
	static_assert(alignof(CxMaxAlign) >= alignof(signed char), "align must cover signed char");
	static_assert(alignof(CxMaxAlign) >= alignof(unsigned char), "align must cover unsigned char");
	static_assert(alignof(CxMaxAlign) >= alignof(wchar_t), "align must cover wchar_t");
	static_assert(alignof(CxMaxAlign) >= alignof(char16_t), "align must cover char16_t");
	static_assert(alignof(CxMaxAlign) >= alignof(char32_t), "align must cover char32_t");
	static_assert(alignof(CxMaxAlign) >= alignof(short), "align must cover short");
	static_assert(alignof(CxMaxAlign) >= alignof(unsigned short), "align must cover unsigned short");
	static_assert(alignof(CxMaxAlign) >= alignof(int), "align must cover int");
	static_assert(alignof(CxMaxAlign) >= alignof(unsigned int), "align must cover unsigned int");
	static_assert(alignof(CxMaxAlign) >= alignof(long), "align must cover long");
	static_assert(alignof(CxMaxAlign) >= alignof(unsigned long), "align must cover unsigned long");
	static_assert(alignof(CxMaxAlign) >= alignof(long long), "align must cover long long");
	static_assert(alignof(CxMaxAlign) >= alignof(unsigned long long),
	              "align must cover unsigned long long");
	static_assert(alignof(CxMaxAlign) >= alignof(float), "align must cover float");
	static_assert(alignof(CxMaxAlign) >= alignof(double), "align must cover double");
	static_assert(alignof(CxMaxAlign) >= alignof(long double), "align must cover long double");
	static_assert(alignof(CxMaxAlign) >= alignof(void *), "align must cover data pointers");
	static_assert(alignof(CxMaxAlign) >= alignof(int *), "align must cover typed pointers");
	static_assert(alignof(CxMaxAlign) >= alignof(void (*)()), "align must cover function pointers");
	static_assert(alignof(CxMaxAlign) >= alignof(int (*)(int, long)), "align must cover function ptrs");
	static_assert(alignof(CxMaxAlign) >= alignof(int MemberProbe::*), "align must cover member ptrs");
	static_assert(alignof(CxMaxAlign) >= alignof(void (MemberProbe::*)()),
	              "align must cover member function ptrs");
	static_assert(alignof(CxMaxAlign) >= alignof(std::nullptr_t), "align must cover nullptr_t");

	static_assert(alignof(CxMaxAlign) >= alignof(StdMaxAlign),
	              "max_align_t must not be weaker than std::max_align_t");

	static_assert(alignof(CxMaxAlign) > 0, "alignment must be positive");
	static_assert((alignof(CxMaxAlign) & (alignof(CxMaxAlign) - 1)) == 0,
	              "alignment must be a power of two");

	struct alignas(cxx14::max_align_t) AlignedByType
	{
		char payload[alignof(cxx14::max_align_t)];
	};
	static_assert(alignof(AlignedByType) == alignof(CxMaxAlign),
	              "alignas(type-id) must set the type's alignment");
	static_assert(sizeof(AlignedByType) >= alignof(CxMaxAlign),
	              "object size must be a multiple of its alignment");
	AlignedByType aligned_obj = {};
	EXPECT_EQ(0u, reinterpret_cast<std::uintptr_t>(&aligned_obj) % alignof(CxMaxAlign));
	EXPECT_EQ(0u, sizeof(AlignedByType) % alignof(AlignedByType));

	AlignedByType many[3] = {};
	for (std::size_t i = 0; i < 3; ++i)
	{
		EXPECT_EQ(0u, reinterpret_cast<std::uintptr_t>(&many[i]) % alignof(CxMaxAlign));
	}
}

TEST(CstddefCxx14TypeAttrs, MaxAlignAggregateInitializationAndValueSemantics)
{
	constexpr CxMaxAlign kEmpty = {};
	constexpr CxMaxAlign kFull = {1.0L, 2LL, nullptr, nullptr};
	constexpr CxMaxAlign kCopy = kFull;
	static_assert(sizeof(kEmpty) == sizeof(CxMaxAlign), "constexpr seed must keep object size");
	static_assert(sizeof(kCopy) == sizeof(CxMaxAlign), "constexpr copy must keep object size");
	(void)kEmpty;
	(void)kCopy;

	CxMaxAlign zero = {};
	CxMaxAlign full = {1.0L, 2LL, static_cast<void *>(0), static_cast<void (*)()>(0)};
	CxMaxAlign copy(full);
	CxMaxAlign assigned = {};
	assigned = copy;
	(void)zero;
	(void)copy;
	(void)assigned;

	static CxMaxAlign array[2] = {};
	array[1] = full;
	CxMaxAlign *heap_like = &array[1];
	*heap_like = copy;
	for (std::size_t i = 0; i < 2; ++i)
	{
		EXPECT_EQ(0u, reinterpret_cast<std::uintptr_t>(&array[i]) % alignof(CxMaxAlign));
	}
	EXPECT_EQ(static_cast<std::size_t>(2 * sizeof(CxMaxAlign)), sizeof(array));
	EXPECT_EQ(sizeof(CxMaxAlign),
	          static_cast<std::size_t>(reinterpret_cast<const unsigned char *>(&array[1])
	                                   - reinterpret_cast<const unsigned char *>(&array[0])));

	static_assert(!std::is_constructible<CxMaxAlign, long double, long long, void *, void (*)()>::value,
	              "aggregate POD must not be parenthesized-constructible from 4 args");
	static_assert(std::is_constructible<CxMaxAlign, long double, long long, void *, void (*)()>::value
	                  == std::is_constructible<StdMaxAlign, long double, long long, void *,
	                                           void (*)()>::value,
	              "parenthesized multi-arg constructibility parity with std::max_align_t");
	static_assert(!std::is_convertible<long double, CxMaxAlign>::value,
	              "aggregate POD must not be implicitly convertible from a scalar");
	static_assert(std::is_same<decltype(CxMaxAlign()), CxMaxAlign>::value,
	              "value initialization expression type must be max_align_t");
}

TEST(CstddefCxx14TypeAttrs, OffsetofHolderAndAlignmentRequirements)
{
	static_assert(std::is_standard_layout<OffsetHolder>::value,
	              "holder of max_align_t member must be standard-layout");
	static_assert(std::is_standard_layout<DerivedFromMaxAlign>::value,
	              "derived holder must be standard-layout");

	constexpr std::size_t body_offset = offsetof(OffsetHolder, body);
	constexpr std::size_t tail_offset = offsetof(OffsetHolder, tail);
	static_assert(body_offset >= alignof(CxMaxAlign),
	              "member offset must respect the member's alignment");
	static_assert(body_offset % alignof(CxMaxAlign) == 0,
	              "member offset must be a multiple of the member's alignment");
	static_assert(tail_offset > body_offset, "tail member must follow the aligned member");
	static_assert(sizeof(OffsetHolder) >= body_offset + sizeof(CxMaxAlign),
	              "holder size must cover the aligned member");

	static_assert(std::is_same<decltype(offsetof(OffsetHolder, body)), std::size_t>::value,
	              "offsetof result type must be std::size_t");
	static_assert(std::is_same<decltype(sizeof(OffsetHolder)), std::size_t>::value,
	              "sizeof result type must be std::size_t");
	static_assert(std::is_same<decltype(alignof(OffsetHolder)), std::size_t>::value,
	              "alignof result type must be std::size_t");

	static OffsetHolder holder = {};
	EXPECT_EQ(0u, offsetof(OffsetHolder, lead));
	EXPECT_EQ(body_offset, offsetof(OffsetHolder, body));
	EXPECT_EQ(tail_offset, offsetof(OffsetHolder, tail));
	EXPECT_EQ(0u, reinterpret_cast<std::uintptr_t>(&holder) % alignof(CxMaxAlign));
	EXPECT_EQ(0u, reinterpret_cast<std::uintptr_t>(&holder.body) % alignof(CxMaxAlign));
	EXPECT_EQ(0u, reinterpret_cast<std::uintptr_t>(&holder) % alignof(OffsetHolder));
	EXPECT_EQ(0u, sizeof(OffsetHolder) % alignof(OffsetHolder));

	static OffsetHolder holders[4] = {};
	for (std::size_t i = 0; i < 4; ++i)
	{
		EXPECT_EQ(0u, reinterpret_cast<std::uintptr_t>(&holders[i]) % alignof(CxMaxAlign));
		EXPECT_EQ(0u, reinterpret_cast<std::uintptr_t>(&holders[i].body) % alignof(CxMaxAlign));
	}

	OffsetHolder defaulted;
	defaulted = holder;
	EXPECT_EQ(body_offset, offsetof(OffsetHolder, body));
}

TEST(CstddefCxx14TypeAttrs, MaxAlignCvQualifiedFormsKeepPodsAndAlignment)
{
	typedef const CxMaxAlign ConstAlign;
	typedef volatile CxMaxAlign VolatileAlign;

	static_assert(std::is_pod<ConstAlign>::value, "const max_align_t must stay POD");
	static_assert(std::is_pod<VolatileAlign>::value, "volatile max_align_t must stay POD");
	static_assert(std::is_trivial<ConstAlign>::value && std::is_trivial<VolatileAlign>::value,
	              "cv-qualified max_align_t must stay trivial");
	static_assert(std::is_standard_layout<ConstAlign>::value
	                  && std::is_standard_layout<VolatileAlign>::value,
	              "cv-qualified max_align_t must stay standard-layout");
	static_assert(std::is_literal_type<ConstAlign>::value
	                  && std::is_literal_type<VolatileAlign>::value,
	              "cv-qualified max_align_t must stay literal");
	static_assert(alignof(ConstAlign) == alignof(CxMaxAlign)
	                  && alignof(VolatileAlign) == alignof(CxMaxAlign),
	              "cv qualification must not change alignment");
	static_assert(sizeof(ConstAlign) == sizeof(CxMaxAlign)
	                  && sizeof(VolatileAlign) == sizeof(CxMaxAlign),
	              "cv qualification must not change size");

	static_assert(std::is_default_constructible<ConstAlign>::value,
	              "const max_align_t must be default constructible");
	static_assert(std::is_copy_constructible<ConstAlign>::value,
	              "const max_align_t must be copy constructible");
	static_assert(std::is_trivially_copy_constructible<ConstAlign>::value,
	              "const max_align_t copy construction must be trivial");
	static_assert(!std::is_copy_assignable<ConstAlign>::value,
	              "const max_align_t must not be copy assignable");
	static_assert(!std::is_trivially_copy_assignable<ConstAlign>::value,
	              "const max_align_t must not be trivially copy assignable");
	static_assert(std::is_trivially_destructible<ConstAlign>::value,
	              "const max_align_t destruction must be trivial");

	static const CxMaxAlign const_obj = {};
	static CxMaxAlign target(const_obj);
	static volatile CxMaxAlign volatile_obj = {};
	EXPECT_EQ(0u, reinterpret_cast<std::uintptr_t>(&const_obj) % alignof(CxMaxAlign));
	EXPECT_EQ(0u, reinterpret_cast<std::uintptr_t>(&target) % alignof(CxMaxAlign));
	EXPECT_EQ(0u, reinterpret_cast<std::uintptr_t>(
	                  const_cast<const CxMaxAlign *>(&volatile_obj)) % alignof(CxMaxAlign));
	(void)target;
}
