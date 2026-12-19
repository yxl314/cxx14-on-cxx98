// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
// cstddef 单元测试 · 类型 / 特殊成员 / 访问控制（1.1.3 特殊成员-delete-default-
// 访问控制轮次）。
//
// 覆盖维度（对齐 docs/验证/1.1.3/cstddef.md）：
//   1. `cxx14::size_t` / `cxx14::ptrdiff_t`：宿主类型别名（非引用、非指针值类型），
//      平凡/整型/标准布局；拷贝/赋值/析构可用；
//   2. `cxx14::max_align_t` 的**特殊成员**：C++14 [cstddef.syn] 要求 POD
//      （trivial + standard-layout）→ 隐式（未声明）默认/拷贝/移动构造与赋值、
//      平凡析构全部可用且平凡；非空、非多态、非抽象；
//   3. **聚合性 + 公开成员访问**：`max_align_t m = MaxAlign()` 值初始化与 4 元聚合初始化
//      `= {0, 0, 0, 0}` 可用 —— 聚合初始化要求「无用户构造 + 无 private/protected
//      非静态数据成员」（C++98 8.5.1 / C++11 [dcl.init.aggr]），以不命名内部
//      成员的方式同时锁定「聚合」与「成员公开」；且可作基类（非 final）；
//   4. **无 =delete / private 未定义封印**：拷贝构造/拷贝赋值/析构表达式可用
//      （运行期验证）；`max_align_t` 可作参数/返回值按值传递；
//   5. `offsetof` / `NULL` 宏由宿主 <cstddef> 转发可用；含 `max_align_t` 成员的
//      结构可 offsetof；
//   6. C 类不提供项（`nullptr_t`、`byte`）不在本头提供：由既有负向用例
//      `tests/negative/smart_ptr/neg_nullptr_t_not_exported.cpp` 与契约 #20 固化。
//
// 契约行：cxx14:19（`<cxx14/cstddef.hpp>`：size_t/ptrdiff_t/max_align_t/offsetof）；
// 证据矩阵见 docs/验证/1.1.3/cstddef.md。
// 只使用公开聚合头 <cxx14/cstddef.hpp> 与 <cxx14/type_traits/type_traits.hpp>；
// 纯 C++98，无平台/编译器/语言标准分支。

#include <gtest/gtest.h>

#include <cstddef>

#include <cxx14/cstddef.hpp>
#include <cxx14/type_traits/type_traits.hpp>

namespace
{

template <typename A, typename B>
struct same_type
{
	enum result { value = 0 };
};

template <typename A>
struct same_type<A, A>
{
	enum result { value = 1 };
};

typedef cxx14::max_align_t MaxAlign;

// 对齐探针：成员偏移 = 该类型在结构中的对齐。
struct AlignProbe
{
	char head;
	MaxAlign value;
};

struct WithMaxAlign
{
	char head;
	MaxAlign aligned;
	char tail;
};

// 按值传参 / 按值返回：验证 max_align_t 的隐式拷贝构造可用。
MaxAlign echo_max_align(MaxAlign value)
{
	return value;
}

} // namespace

// ---------------------------------------------------------------------------
// size_t / ptrdiff_t：值类型别名（无特殊成员/无引用语义）
// ---------------------------------------------------------------------------
TEST(CstddefSpecialMembers, SizeTypesAreTrivialValueTypes)
{
	// 宿主同型（using 转发，非平行类型；与 ::cxx14::size_t 的同一性对拍见
	// tests/cxx14/cstddef/cstddef_cxx14_a5_nothrow_test.cpp）。
	EXPECT_TRUE((same_type<cxx14::size_t, ::size_t>::value));
	EXPECT_TRUE((same_type<cxx14::ptrdiff_t, ::ptrdiff_t>::value));

	// 非引用/非指针/非 cv 的整型值类型。
	EXPECT_TRUE((cxx14::is_integral<cxx14::size_t>::value));
	EXPECT_TRUE((cxx14::is_integral<cxx14::ptrdiff_t>::value));
	EXPECT_FALSE((cxx14::is_reference<cxx14::size_t>::value));
	EXPECT_FALSE((cxx14::is_reference<cxx14::ptrdiff_t>::value));
	EXPECT_FALSE((cxx14::is_pointer<cxx14::size_t>::value));
	EXPECT_FALSE((cxx14::is_const<cxx14::size_t>::value));
	EXPECT_FALSE((cxx14::is_volatile<cxx14::ptrdiff_t>::value));

	// 平凡特殊成员（整型：默认/拷贝/移动构造与赋值、析构全平凡）。
	EXPECT_TRUE((cxx14::is_trivial<cxx14::size_t>::value));
	EXPECT_TRUE((cxx14::is_trivially_copyable<cxx14::ptrdiff_t>::value));
	EXPECT_TRUE((cxx14::is_trivially_copy_constructible<cxx14::size_t>::value));
	EXPECT_TRUE((cxx14::is_trivially_copy_assignable<cxx14::ptrdiff_t>::value));
	EXPECT_TRUE((cxx14::is_trivially_move_constructible<cxx14::ptrdiff_t>::value));
	EXPECT_TRUE((cxx14::is_trivially_move_assignable<cxx14::size_t>::value));
	EXPECT_TRUE((cxx14::is_trivially_destructible<cxx14::size_t>::value));
	EXPECT_TRUE((cxx14::is_standard_layout<cxx14::ptrdiff_t>::value));

	// 运行期：默认/拷贝/赋值/析构。
	cxx14::size_t n = 7;
	cxx14::size_t n2(n);
	cxx14::size_t n3 = 0;
	n3 = n2;
	EXPECT_EQ(7u, n3);
	cxx14::ptrdiff_t d = -3;
	cxx14::ptrdiff_t d2(d);
	EXPECT_EQ(-3, d2);
}

// ---------------------------------------------------------------------------
// max_align_t：隐式特殊成员 / 平凡性（C++14 [cstddef.syn] 的 POD 要求）
// ---------------------------------------------------------------------------
TEST(CstddefSpecialMembers, MaxAlignSpecialMembersAreImplicitAndTrivial)
{
	// POD（trivial + standard-layout + trivially copyable）。
	EXPECT_TRUE((cxx14::is_trivial<MaxAlign>::value));
	EXPECT_TRUE((cxx14::is_standard_layout<MaxAlign>::value));
	EXPECT_TRUE((cxx14::is_trivially_copyable<MaxAlign>::value));

	// 隐式（未声明）的默认/拷贝/移动构造与赋值、析构，全部平凡且可用。
	EXPECT_TRUE((cxx14::is_trivially_default_constructible<MaxAlign>::value));
	EXPECT_TRUE((cxx14::is_trivially_copy_constructible<MaxAlign>::value));
	EXPECT_TRUE((cxx14::is_trivially_move_constructible<MaxAlign>::value));
	EXPECT_TRUE((cxx14::is_trivially_copy_assignable<MaxAlign>::value));
	EXPECT_TRUE((cxx14::is_trivially_move_assignable<MaxAlign>::value));
	EXPECT_TRUE((cxx14::is_trivially_destructible<MaxAlign>::value));
	EXPECT_TRUE((cxx14::is_default_constructible<MaxAlign>::value));
	EXPECT_TRUE((cxx14::is_copy_constructible<MaxAlign>::value));
	EXPECT_TRUE((cxx14::is_copy_assignable<MaxAlign>::value));
	EXPECT_TRUE((cxx14::is_move_constructible<MaxAlign>::value));
	EXPECT_TRUE((cxx14::is_move_assignable<MaxAlign>::value));
	EXPECT_TRUE((cxx14::is_destructible<MaxAlign>::value));

	// 非空、非多态、非抽象（无用户构造函数/虚函数）。
	EXPECT_FALSE((cxx14::is_empty<MaxAlign>::value));
	EXPECT_FALSE((cxx14::is_polymorphic<MaxAlign>::value));
	EXPECT_FALSE((cxx14::is_abstract<MaxAlign>::value));

	// const max_align_t：可拷贝构造、不可赋值；移动=拷贝；平凡析构。
	EXPECT_TRUE((cxx14::is_trivially_copy_constructible<const MaxAlign>::value));
	EXPECT_FALSE((cxx14::is_copy_assignable<const MaxAlign>::value));
	EXPECT_FALSE((cxx14::is_trivially_copy_assignable<const MaxAlign>::value));
	EXPECT_TRUE((cxx14::is_trivially_destructible<const MaxAlign>::value));
	EXPECT_TRUE((cxx14::is_default_constructible<const MaxAlign>::value));
}

// ---------------------------------------------------------------------------
// max_align_t：聚合性 + 公开成员访问 + 非 final
// ---------------------------------------------------------------------------
TEST(CstddefSpecialMembers, MaxAlignIsAggregateWithPublicMembers)
{
	// 聚合初始化：要求「无用户声明构造函数」且「无非 public 非静态数据成员」。
	// 值初始化（`= MaxAlign()`，等价空花括号的零初始化；旧 GCC 对空花括号触发
	// -Wmissing-field-initializers）+ 与固定成员数（4 个公开标量成员）等长的
	// 聚合初始化列表：不命名任何内部成员即可同时锁定「聚合性」与「成员公开」。
	MaxAlign empty_initialized = MaxAlign();
	MaxAlign full_initialized = {0, 0, 0, 0};
	(void)empty_initialized;
	(void)full_initialized;

	// 值初始化 / 默认初始化 / 拷贝构造 / 拷贝赋值 / 析构。
	MaxAlign value_initialized = MaxAlign();
	MaxAlign default_initialized;
	MaxAlign copied(value_initialized);
	MaxAlign assigned = MaxAlign();
	assigned = copied;
	(void)default_initialized;
	(void)assigned;

	// 数组与指针形态（聚合/对象语义）。
	MaxAlign array_of[2] = {};
	MaxAlign *pointer = &array_of[0];
	EXPECT_EQ(&array_of[0], pointer);

	// 可作基类（非 final；C++14 max_align_t 无 final 语义）。
	struct DerivedFromMaxAlign : MaxAlign
	{
	};
	DerivedFromMaxAlign derived;
	(void)derived;

	// 按值传参 / 按值返回（隐式拷贝构造）。
	MaxAlign returned = echo_max_align(value_initialized);
	(void)returned;
}

// ---------------------------------------------------------------------------
// 无 =delete / private 未定义封印：拷贝/赋值/析构表达式与运行期可用
// ---------------------------------------------------------------------------
TEST(CstddefSpecialMembers, NoDeletedOrPrivateSpecialMembers)
{
	MaxAlign a = MaxAlign();
	MaxAlign b(a);      // 拷贝构造（非 deleted/private）
	MaxAlign c = MaxAlign();    // 默认构造（值初始化）
	c = a;              // 拷贝赋值（非 deleted/private）
	(void)b;
	(void)c;

	// 析构可用（作用域结束自动调用；trivial 析构）。
	{
		MaxAlign scoped = MaxAlign();
		(void)scoped;
	}

	// 常量对象与非常量对象间拷贝（cv 规则：const 源可拷贝到非 const 目标）。
	const MaxAlign constant_source = MaxAlign();
	MaxAlign target(constant_source);
	(void)target;

	// 基类子对象拷贝（派生类隐式拷贝构造调用基类拷贝构造）。
	struct DerivedCopy : MaxAlign
	{
		DerivedCopy() : MaxAlign() { }
	};
	DerivedCopy derived_source;
	DerivedCopy derived_target(derived_source);
	(void)derived_target;

	EXPECT_GE(sizeof(MaxAlign), sizeof(long double));
	EXPECT_GE(sizeof(MaxAlign), sizeof(void *));
}

// ---------------------------------------------------------------------------
// offsetof / NULL 转发与含 max_align_t 成员的结构
// ---------------------------------------------------------------------------
TEST(CstddefSpecialMembers, OffsetofAndNullForwarded)
{
	WithMaxAlign object;
	const cxx14::size_t aligned_offset = offsetof(WithMaxAlign, aligned);
	const cxx14::size_t tail_offset = offsetof(WithMaxAlign, tail);
	EXPECT_GE(aligned_offset, 1u);
	EXPECT_GT(tail_offset, aligned_offset);
	EXPECT_EQ(0u, aligned_offset % offsetof(AlignProbe, value));
	(void)object;

	// NULL 宏由宿主 <cstddef> 转发（全局可用）。
	void *null_pointer = NULL;
	EXPECT_TRUE(null_pointer == 0);
}
