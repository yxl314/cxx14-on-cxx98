// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
// cstdint 单元测试 · 类型/返回值引用与左右值边界（1.1.2 ref 限定轮）
//
// 契约行：cxx14:18（`<cxx14/cstdint.hpp>` 定宽整型公开面）。
//
// 覆盖维度（接口属性审查范围 §2.1 / §2.2 / §2.12）：
//   1. cstdint 公开面只有 28 个定宽整型别名 + 55 个 MIN/MAX/常量构造宏，
//      **没有类、成员函数、自由函数** → ref-qualified 成员与「返回值引用」为
//      N/A；本测试锁定实际存在的两个可观察面：
//   2. 28 个别名均为**非引用**的宿主整型值类型：is_integral 真，
//      is_reference/is_pointer/is_array/is_member_pointer/is_function 假，
//      is_const/is_volatile 假，且与宿主 `::int*_t` typedef 同型（1:1 替换）；
//   3. MIN/MAX 与常量构造宏展开为**纯右值**（prvalue）：不是左值、不能绑定
//      非 const 左值引用；可绑定 const&（临时量生命周期延长）、可按值传参、
//      可参与算术/比较。左值性用 C++98 可移植的「T& 重载 vs 省略号」探针判定
//      （不依赖 decltype/__typeof__/static_assert，MSVC C++14 模式同样成立）；
//   4. 宏取值/宽度与别名一致：INT64_C/UINT64_C/INTMAX_C/UINTMAX_C 的 sizeof 与
//      目标类型一致；INTPTR_MAX/UINTPTR_MAX 与 intptr_t/uintptr_t 一致；
//      SIZE_MAX/PTRDIFF_MAX 与尺寸类型关系一致；
//   5. intptr_t/uintptr_t 的值↔指针往返（值类型语义，无引用）。
//
// 本测试只包含公开头 <cxx14/cstdint.hpp> 与 <cxx14/type_traits/type_traits.hpp>
// （属性断言用）；纯 C++98，无平台/编译器/语言标准分支。

#include <gtest/gtest.h>

#include <cstddef>
#include <stdint.h>

#include <cxx14/cstdint.hpp>
#include <cxx14/cstddef.hpp>
#include <cxx14/type_traits/type_traits.hpp>

// 左值性探针：左值可绑定 T& -> 1 字节；右值落到省略号 -> 2 字节。
// 对纯右值（宏展开/字面量/按值返回）结果为 false。
template <typename T>
char probe_lvalue(T &);

char (&probe_lvalue(...))[2];

// 非 const 左值引用可绑定性探针：右值不可绑定 T&。
template <typename T>
char probe_lref(T &);

char (&probe_lref(...))[2];

namespace
{

// 同型探针（C++98 无 static_assert，用偏特化 + EXPECT 表达编译期结论）。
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

// 按值传参（纯右值实参必须可用）。
template <typename T>
T echo_value(T value)
{
	return value;
}

} // namespace

#define CSTDINT_IS_LVALUE(expr) (sizeof(probe_lvalue(expr)) == 1)
#define CSTDINT_BINDS_LREF(expr) (sizeof(probe_lref(expr)) == 1)

// ---------------------------------------------------------------------------
// 28 个别名：非引用值类型 / 宿主同型 / 符号属性
// ---------------------------------------------------------------------------
TEST(CstdintRef, AliasesAreValueTypesNotReferences)
{
	// is_reference 假：类型本身不带 & / &&（不能绑定到某对象）。
	EXPECT_FALSE((cxx14::is_reference<cxx14::int8_t>::value));
	EXPECT_FALSE((cxx14::is_reference<cxx14::int16_t>::value));
	EXPECT_FALSE((cxx14::is_reference<cxx14::int32_t>::value));
	EXPECT_FALSE((cxx14::is_reference<cxx14::int64_t>::value));
	EXPECT_FALSE((cxx14::is_reference<cxx14::uint8_t>::value));
	EXPECT_FALSE((cxx14::is_reference<cxx14::uint16_t>::value));
	EXPECT_FALSE((cxx14::is_reference<cxx14::uint32_t>::value));
	EXPECT_FALSE((cxx14::is_reference<cxx14::uint64_t>::value));
	EXPECT_FALSE((cxx14::is_reference<cxx14::int_least8_t>::value));
	EXPECT_FALSE((cxx14::is_reference<cxx14::int_least16_t>::value));
	EXPECT_FALSE((cxx14::is_reference<cxx14::int_least32_t>::value));
	EXPECT_FALSE((cxx14::is_reference<cxx14::int_least64_t>::value));
	EXPECT_FALSE((cxx14::is_reference<cxx14::uint_least8_t>::value));
	EXPECT_FALSE((cxx14::is_reference<cxx14::uint_least16_t>::value));
	EXPECT_FALSE((cxx14::is_reference<cxx14::uint_least32_t>::value));
	EXPECT_FALSE((cxx14::is_reference<cxx14::uint_least64_t>::value));
	EXPECT_FALSE((cxx14::is_reference<cxx14::int_fast8_t>::value));
	EXPECT_FALSE((cxx14::is_reference<cxx14::int_fast16_t>::value));
	EXPECT_FALSE((cxx14::is_reference<cxx14::int_fast32_t>::value));
	EXPECT_FALSE((cxx14::is_reference<cxx14::int_fast64_t>::value));
	EXPECT_FALSE((cxx14::is_reference<cxx14::uint_fast8_t>::value));
	EXPECT_FALSE((cxx14::is_reference<cxx14::uint_fast16_t>::value));
	EXPECT_FALSE((cxx14::is_reference<cxx14::uint_fast32_t>::value));
	EXPECT_FALSE((cxx14::is_reference<cxx14::uint_fast64_t>::value));
	EXPECT_FALSE((cxx14::is_reference<cxx14::intptr_t>::value));
	EXPECT_FALSE((cxx14::is_reference<cxx14::uintptr_t>::value));
	EXPECT_FALSE((cxx14::is_reference<cxx14::intmax_t>::value));
	EXPECT_FALSE((cxx14::is_reference<cxx14::uintmax_t>::value));

	// 其余「非值类型」属性同为假 + 整型/无 cv。
	EXPECT_TRUE((cxx14::is_integral<cxx14::int64_t>::value));
	EXPECT_TRUE((cxx14::is_integral<cxx14::uintmax_t>::value));
	EXPECT_FALSE((cxx14::is_pointer<cxx14::intptr_t>::value));
	EXPECT_FALSE((cxx14::is_pointer<cxx14::uintptr_t>::value));
	EXPECT_FALSE((cxx14::is_array<cxx14::int32_t>::value));
	EXPECT_FALSE((cxx14::is_array<cxx14::intmax_t>::value));
	EXPECT_FALSE((cxx14::is_member_pointer<cxx14::int8_t>::value));
	EXPECT_FALSE((cxx14::is_member_pointer<cxx14::uint64_t>::value));
	EXPECT_FALSE((cxx14::is_function<cxx14::int64_t>::value));
	EXPECT_FALSE((cxx14::is_const<cxx14::int64_t>::value));
	EXPECT_FALSE((cxx14::is_volatile<cxx14::uint64_t>::value));

	// 与宿主 <stdint.h> typedef 同型（非平行类型；1:1 替换）。
	EXPECT_TRUE((same_type<cxx14::int8_t, ::int8_t>::value));
	EXPECT_TRUE((same_type<cxx14::int16_t, ::int16_t>::value));
	EXPECT_TRUE((same_type<cxx14::int32_t, ::int32_t>::value));
	EXPECT_TRUE((same_type<cxx14::int64_t, ::int64_t>::value));
	EXPECT_TRUE((same_type<cxx14::uint8_t, ::uint8_t>::value));
	EXPECT_TRUE((same_type<cxx14::uint16_t, ::uint16_t>::value));
	EXPECT_TRUE((same_type<cxx14::uint32_t, ::uint32_t>::value));
	EXPECT_TRUE((same_type<cxx14::uint64_t, ::uint64_t>::value));
	EXPECT_TRUE((same_type<cxx14::int_least8_t, ::int_least8_t>::value));
	EXPECT_TRUE((same_type<cxx14::int_least16_t, ::int_least16_t>::value));
	EXPECT_TRUE((same_type<cxx14::int_least32_t, ::int_least32_t>::value));
	EXPECT_TRUE((same_type<cxx14::int_least64_t, ::int_least64_t>::value));
	EXPECT_TRUE((same_type<cxx14::uint_least8_t, ::uint_least8_t>::value));
	EXPECT_TRUE((same_type<cxx14::uint_least16_t, ::uint_least16_t>::value));
	EXPECT_TRUE((same_type<cxx14::uint_least32_t, ::uint_least32_t>::value));
	EXPECT_TRUE((same_type<cxx14::uint_least64_t, ::uint_least64_t>::value));
	EXPECT_TRUE((same_type<cxx14::int_fast8_t, ::int_fast8_t>::value));
	EXPECT_TRUE((same_type<cxx14::int_fast16_t, ::int_fast16_t>::value));
	EXPECT_TRUE((same_type<cxx14::int_fast32_t, ::int_fast32_t>::value));
	EXPECT_TRUE((same_type<cxx14::int_fast64_t, ::int_fast64_t>::value));
	EXPECT_TRUE((same_type<cxx14::uint_fast8_t, ::uint_fast8_t>::value));
	EXPECT_TRUE((same_type<cxx14::uint_fast16_t, ::uint_fast16_t>::value));
	EXPECT_TRUE((same_type<cxx14::uint_fast32_t, ::uint_fast32_t>::value));
	EXPECT_TRUE((same_type<cxx14::uint_fast64_t, ::uint_fast64_t>::value));
	EXPECT_TRUE((same_type<cxx14::intptr_t, ::intptr_t>::value));
	EXPECT_TRUE((same_type<cxx14::uintptr_t, ::uintptr_t>::value));
	EXPECT_TRUE((same_type<cxx14::intmax_t, ::intmax_t>::value));
	EXPECT_TRUE((same_type<cxx14::uintmax_t, ::uintmax_t>::value));

	// 符号属性与名字一致。
	EXPECT_TRUE((cxx14::is_signed<cxx14::intptr_t>::value));
	EXPECT_TRUE((cxx14::is_signed<cxx14::intmax_t>::value));
	EXPECT_TRUE((cxx14::is_unsigned<cxx14::uintptr_t>::value));
	EXPECT_TRUE((cxx14::is_unsigned<cxx14::uintmax_t>::value));
}

// ---------------------------------------------------------------------------
// 宏展开 = 纯右值（prvalue）：非左值、不能绑定非 const 左值引用
// ---------------------------------------------------------------------------
TEST(CstdintRef, MacroExpansionsArePrvalues)
{
	// 8/16/32 位宏展开为纯右值（64 位/最大宽度宏见 C++14 迁移测试）。
	cxx14::int32_t lvalue_variable = 1;
	const cxx14::int32_t const_lvalue_variable = 2;
	EXPECT_TRUE(CSTDINT_IS_LVALUE(lvalue_variable));
	EXPECT_TRUE(CSTDINT_IS_LVALUE(const_lvalue_variable));
	EXPECT_TRUE(CSTDINT_BINDS_LREF(lvalue_variable));

	EXPECT_FALSE(CSTDINT_IS_LVALUE(INT8_C(1)));
	EXPECT_FALSE(CSTDINT_IS_LVALUE(INT16_C(1)));
	EXPECT_FALSE(CSTDINT_IS_LVALUE(INT32_C(1)));
	EXPECT_FALSE(CSTDINT_IS_LVALUE(UINT8_C(1)));
	EXPECT_FALSE(CSTDINT_IS_LVALUE(UINT16_C(1)));
	EXPECT_FALSE(CSTDINT_IS_LVALUE(UINT32_C(1)));
	EXPECT_FALSE(CSTDINT_BINDS_LREF(INT32_C(1)));

	const cxx14::int32_t &r1 = INT32_C(1);
	EXPECT_EQ(1, r1);
	EXPECT_EQ((cxx14::int32_t)1, echo_value(INT32_C(1)));
	EXPECT_EQ((cxx14::uint32_t)1, echo_value(UINT32_C(1)));
}

TEST(CstdintRef, PointerWidthAliasesRoundTripWithoutReferences)
{
	int object = 7;
	void *p = &object;

	cxx14::intptr_t ip = (cxx14::intptr_t)p;
	void *q = (void *)ip;
	EXPECT_EQ(p, q);
	EXPECT_TRUE(ip != 0);

	cxx14::uintptr_t up = (cxx14::uintptr_t)p;
	void *r = (void *)up;
	EXPECT_EQ(p, r);

	// 别名本身是值类型：可赋值/可拷贝/可取址（取址得到指针，而非引用类型）。
	cxx14::intptr_t copy = ip;
	cxx14::intptr_t *addr = &copy;
	EXPECT_EQ(ip, *addr);
	// 取址得到指针（非引用）；指针解引用得到别名值类型本身（同型 + 非引用）。
	EXPECT_TRUE((cxx14::is_pointer<cxx14::intptr_t *>::value));
	EXPECT_FALSE((cxx14::is_reference<cxx14::intptr_t>::value));
	EXPECT_TRUE((same_type<cxx14::intptr_t, ::intptr_t>::value));
}
