// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GNU Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
// cstddef · 1.1.10 类型/成员/模板属性审计（C++14 标准模式）
//
// 目标：对 `<cxx14/cstddef.hpp>` 的公开面逐项锁定 C++14 [cstddef.syn] 与
// 标准强制可观察的类型属性（1.1.10 属性族：类型 / 成员 / 模板属性）：
//   1. `cxx14::size_t` / `cxx14::ptrdiff_t` 与宿主 `std::size_t` /
//      `std::ptrdiff_t` 同一类型（using 转发）；具备标量整数类型的全部标准
//      属性：整型、有/无符号性、非类/枚举/指针/引用、无 cv 限定、平凡/POD/
//      标准布局/字面类型、非 final/空/多态/抽象；`sizeof`/`alignof` 与宿主
//      一致，`sizeof(expr)` 的结果类型即 `cxx14::size_t`，指针差类型即
//      `cxx14::ptrdiff_t`；
//   2. `cxx14::max_align_t` 为聚合 POD（GCC 6.4 `stddef.h` 的
//      `__max_align_ll`/`__max_align_ld` 形态与宿主 `std::max_align_t`
//      同属性）：平凡、标准布局、字面类型、非空、非多态、非抽象、非 final；
//      隐式特殊成员（默认/拷贝/移动构造与赋值、析构）全部平凡 `noexcept`；
//      类型属性矩阵与宿主 `std::max_align_t` 逐项对拍；因无用户构造函数，
//      不能以括号多参构造（`is_constructible` 为假），只能聚合初始化；
//   3. 对齐：`alignof(cxx14::max_align_t)` 不小于任何受支持标量/指针/函数
//      指针/成员指针/`nullptr_t` 的对齐，也不小于 `std::max_align_t`；
//      `alignas(cxx14::max_align_t)` 以类型作为对齐说明符可用；
//   4. 聚合/成员可观察属性：空/满参聚合初始化（满参 4 个公开标量成员，与
//      1.1.7 单元测试同口径）、值初始化零填充、平凡拷贝/赋值、可派生、
//      含 `max_align_t` 的标准布局结构体的 `offsetof` 偏移满足对齐要求；
//   5. `offsetof` 转发宿主 C 标准宏：结果为 `std::size_t` 整数常量表达式，
//      在编译期与运行期可用。
//
// 对拍口径（`tests/cxx14/README.md` §0）：宿主 `std::` 只用于 C++14 标准
// 强制/可观察语义的补充对照（trait 布尔值、同型关系、`sizeof`/`alignof`
// 关系）；`max_align_t` 的 `sizeof`/成员数/成员类型/具体对齐值为实现定义
// （B 类，见契约 §7 B-11），不作等值断言，只作 `>=` 与同属性矩阵断言。
//
// 只 include 公开头 `<cxx14/cstddef.hpp>` + 标准 oracle 头 + gtest；不引用
// `CXX14_DETAIL_*` / `cxx14::detail::`，无平台/编译器/标准模式探测宏，
// 无能力分档、无跳过/条件断言。
// CONTRACT: cxx14:19

#include <cxx14/cstddef.hpp>

#include <cstddef>
#include <cstdint>
#include <type_traits>

#include <gtest/gtest.h>

namespace {

typedef cxx14::max_align_t CxMaxAlign;
typedef std::max_align_t StdMaxAlign;

/* 含 max_align_t 成员的标准布局载体：用于 offsetof 与对象对齐观察。 */
struct OffsetHolder
{
	char lead;
	cxx14::max_align_t body;
	char tail;
};

/* 纯派生形态（空派生类不增加数据成员，仍为标准布局）。 */
struct DerivedFromMaxAlign : cxx14::max_align_t
{
};

/* 成员指针/成员函数指针对齐观察的宿主类。 */
struct MemberProbe
{
	int value;
};

} // namespace

// ---------------------------------------------------------------------------
// 1. 尺寸/差值类型：与宿主导出同型 + 标量整数类型的全部标准属性
// ---------------------------------------------------------------------------
// CONTRACT: cxx14:19
TEST(CstddefCxx14TypeAttrs, SizeTypesAreHostAliasesWithScalarAttributes)
{
	// 同型：using 转发宿主 typedef（契约 §1 #19）。
	static_assert(std::is_same<cxx14::size_t, std::size_t>::value,
	              "cxx14::size_t must be the same type as std::size_t");
	static_assert(std::is_same<cxx14::ptrdiff_t, std::ptrdiff_t>::value,
	              "cxx14::ptrdiff_t must be the same type as std::ptrdiff_t");

	// 整型族：size_t 无符号、ptrdiff_t 有符号（[support.types]）。
	static_assert(std::is_integral<cxx14::size_t>::value, "size_t must be integral");
	static_assert(std::is_unsigned<cxx14::size_t>::value, "size_t must be unsigned");
	static_assert(!std::is_signed<cxx14::size_t>::value, "size_t must not be signed");
	static_assert(std::is_integral<cxx14::ptrdiff_t>::value, "ptrdiff_t must be integral");
	static_assert(std::is_signed<cxx14::ptrdiff_t>::value, "ptrdiff_t must be signed");
	static_assert(!std::is_unsigned<cxx14::ptrdiff_t>::value, "ptrdiff_t must not be unsigned");

	// 非类/枚举/指针/引用/数组/函数，且无 cv 限定（typedef 转发不带限定）。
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

	// 标量 / 平凡 / 标准布局 / POD / 字面类型 / 非 final。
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

	// sizeof/alignof 一致，且 sizeof 表达式的结果类型即 cxx14::size_t。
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

	// 运行期：别名直接参与整型算术与 sizeof/指针差表达式。
	cxx14::size_t count = 9;
	cxx14::ptrdiff_t delta = -4;
	EXPECT_EQ(static_cast<cxx14::size_t>(5), count + delta);
	int values[3] = {0, 1, 2};
	cxx14::ptrdiff_t span = &values[2] - &values[0];
	EXPECT_EQ(static_cast<cxx14::ptrdiff_t>(2), span);
}

// ---------------------------------------------------------------------------
// 2. max_align_t：POD / 平凡 / 标准布局 / 字面 / 非 final / 非多态 / 非空
// ---------------------------------------------------------------------------
// CONTRACT: cxx14:19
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

	// 非 final 可直接派生（空派生类保持标准布局与对齐）。
	static_assert(std::is_standard_layout<DerivedFromMaxAlign>::value,
	              "empty derivation from aggregate POD is standard-layout");
	static_assert(alignof(DerivedFromMaxAlign) == alignof(CxMaxAlign),
	              "derivation must not weaken alignment");
	static_assert(sizeof(DerivedFromMaxAlign) >= sizeof(CxMaxAlign),
	              "derived object must at least contain the base");
	// 静态存储保证 over-aligned 对象地址满足 alignof（MSVC x86 栈帧仅 4B 对齐）。
	static DerivedFromMaxAlign derived = {};
	EXPECT_EQ(0u, reinterpret_cast<std::uintptr_t>(&derived) % alignof(CxMaxAlign));
}

// ---------------------------------------------------------------------------
// 3. 属性矩阵与宿主 std::max_align_t 逐项对拍（实现定义量只做同属性比较）
// ---------------------------------------------------------------------------
// CONTRACT: cxx14:19
TEST(CstddefCxx14TypeAttrs, MaxAlignTypeAttributeMatrixMatchesStd)
{
	// 两类类型属性：平凡性/布局/字面性 + 构造/赋值/析构可用性与 noexcept。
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

	// 运行时再断言一次关键属性（保证断言不被编译期优化掉、且在两种宿主上同值）。
	CxMaxAlign value = {};
	EXPECT_TRUE(std::is_pod<CxMaxAlign>::value);
	EXPECT_TRUE(std::is_literal_type<CxMaxAlign>::value);
	EXPECT_FALSE(std::is_final<CxMaxAlign>::value);
	EXPECT_FALSE(std::is_polymorphic<CxMaxAlign>::value);
	(void)value;
}

// ---------------------------------------------------------------------------
// 4. 对齐保证：覆盖全部标量/指针/函数指针/成员指针/nullptr_t 及 std::max_align_t
// ---------------------------------------------------------------------------
// CONTRACT: cxx14:19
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

	// 与 C++11 std::max_align_t 相比对齐不更小（契约 §1 #19；GCC 6.4 口径）。
	static_assert(alignof(CxMaxAlign) >= alignof(StdMaxAlign),
	              "max_align_t must not be weaker than std::max_align_t");

	// 对齐总是非零 2 的幂（[basic.align]）。
	static_assert(alignof(CxMaxAlign) > 0, "alignment must be positive");
	static_assert((alignof(CxMaxAlign) & (alignof(CxMaxAlign) - 1)) == 0,
	              "alignment must be a power of two");

	// 对齐说明符：以类型作为 alignas 实参（C++11 [dcl.align] alignas(type-id)）可用。
	/* 载荷取满 alignof(max_align_t) 字节，避免 MSVC /W4 对“因 alignas 被填充”
	 * 的结构体报 C4324（/WX 下转 C2220）；仍验证 alignas(type-id) 与对齐。 */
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

	// 以 max_align_t 作为对齐说明符的数组元素逐个保持对齐。
	AlignedByType many[3] = {};
	for (std::size_t i = 0; i < 3; ++i)
	{
		EXPECT_EQ(0u, reinterpret_cast<std::uintptr_t>(&many[i]) % alignof(CxMaxAlign));
	}
}

// ---------------------------------------------------------------------------
// 5. 聚合/成员属性：值初始化零填充、满参聚合初始化、平凡拷贝/赋值/析构
// ---------------------------------------------------------------------------
// CONTRACT: cxx14:19
TEST(CstddefCxx14TypeAttrs, MaxAlignAggregateInitializationAndValueSemantics)
{
	// 常量表达式中的空/满参聚合初始化、平凡拷贝与值初始化对象（字面类型 + 聚合）。
	constexpr CxMaxAlign kEmpty = {};
	constexpr CxMaxAlign kFull = {1.0L, 2LL, nullptr, nullptr};
	constexpr CxMaxAlign kCopy = kFull;
	static_assert(sizeof(kEmpty) == sizeof(CxMaxAlign), "constexpr seed must keep object size");
	static_assert(sizeof(kCopy) == sizeof(CxMaxAlign), "constexpr copy must keep object size");
	(void)kEmpty;
	(void)kCopy;

	// 运行时：空/满参聚合初始化、拷贝构造、拷贝赋值、数组元素赋值。
	CxMaxAlign zero = {};
	CxMaxAlign full = {1.0L, 2LL, static_cast<void *>(0), static_cast<void (*)()>(0)};
	CxMaxAlign copy(full);
	CxMaxAlign assigned = {};
	assigned = copy;
	(void)zero;
	(void)copy;
	(void)assigned;

	// 注：`max_align_t` 含实现定义 padding（B 类），不可对整对象做 memcmp 值比较
	// （padding 字节不参与值语义）；这里只观察「平凡拷贝/赋值/数组元素赋值可用」
	// 与地址对齐、`sizeof` 保持，值语义由上面的 traits 与 constexpr 初始化锁定。
	// MSVC x86 栈帧只保证 4 字节对齐，over-aligned（max_align_t）局部数组
	// 地址不一定满足 alignof；用静态存储验证对象/数组元素的静态对齐。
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

	// 无用户构造函数：C++14 下聚合不可经括号多参构造（cxx14 与 std 均为假）。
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

// ---------------------------------------------------------------------------
// 6. 标准布局载体上的 offsetof：偏移满足对齐、size 覆盖成员、表达式类型
// ---------------------------------------------------------------------------
// CONTRACT: cxx14:19
TEST(CstddefCxx14TypeAttrs, OffsetofHolderAndAlignmentRequirements)
{
	static_assert(std::is_standard_layout<OffsetHolder>::value,
	              "holder of max_align_t member must be standard-layout");
	static_assert(std::is_standard_layout<DerivedFromMaxAlign>::value,
	              "derived holder must be standard-layout");

	// offsetof 是宿主 C 标准宏转发的整数常量表达式（[support.types.layout]）。
	constexpr std::size_t body_offset = offsetof(OffsetHolder, body);
	constexpr std::size_t tail_offset = offsetof(OffsetHolder, tail);
	static_assert(body_offset >= alignof(CxMaxAlign),
	              "member offset must respect the member's alignment");
	static_assert(body_offset % alignof(CxMaxAlign) == 0,
	              "member offset must be a multiple of the member's alignment");
	static_assert(tail_offset > body_offset, "tail member must follow the aligned member");
	static_assert(sizeof(OffsetHolder) >= body_offset + sizeof(CxMaxAlign),
	              "holder size must cover the aligned member");

	// offsetof 结果表达式的类型为 std::size_t（[support.types.layout]）。
	static_assert(std::is_same<decltype(offsetof(OffsetHolder, body)), std::size_t>::value,
	              "offsetof result type must be std::size_t");
	static_assert(std::is_same<decltype(sizeof(OffsetHolder)), std::size_t>::value,
	              "sizeof result type must be std::size_t");
	static_assert(std::is_same<decltype(alignof(OffsetHolder)), std::size_t>::value,
	              "alignof result type must be std::size_t");

	// 运行期：对象与成员地址对齐、偏移与常量一致。
	static OffsetHolder holder = {};
	EXPECT_EQ(0u, offsetof(OffsetHolder, lead));
	EXPECT_EQ(body_offset, offsetof(OffsetHolder, body));
	EXPECT_EQ(tail_offset, offsetof(OffsetHolder, tail));
	EXPECT_EQ(0u, reinterpret_cast<std::uintptr_t>(&holder) % alignof(CxMaxAlign));
	EXPECT_EQ(0u, reinterpret_cast<std::uintptr_t>(&holder.body) % alignof(CxMaxAlign));
	EXPECT_EQ(0u, reinterpret_cast<std::uintptr_t>(&holder) % alignof(OffsetHolder));
	EXPECT_EQ(0u, sizeof(OffsetHolder) % alignof(OffsetHolder));

	// 数组中的每个 max_align_t 成员都保持完整对齐（std::max_align_t 亦同）。
	static OffsetHolder holders[4] = {};
	for (std::size_t i = 0; i < 4; ++i)
	{
		EXPECT_EQ(0u, reinterpret_cast<std::uintptr_t>(&holders[i]) % alignof(CxMaxAlign));
		EXPECT_EQ(0u, reinterpret_cast<std::uintptr_t>(&holders[i].body) % alignof(CxMaxAlign));
	}

	// 默认构造/析构可用（隐式特殊成员），无 =delete 封印。
	OffsetHolder defaulted;
	defaulted = holder;
	EXPECT_EQ(body_offset, offsetof(OffsetHolder, body));
}

// ---------------------------------------------------------------------------
// 7. cv 限定形态的类型属性：const/volatile 不改 POD/对齐，赋值可用性随之变化
// ---------------------------------------------------------------------------
// CONTRACT: cxx14:19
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

	// const 对象：可值初始化/拷贝构造，不可赋值；volatile 同（平凡特殊成员规则）。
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
