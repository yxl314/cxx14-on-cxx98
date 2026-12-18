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
	static const bool value = false;
};

template <typename A>
struct same_type<A, A>
{
	static const bool value = true;
};

// 按值传参（纯右值实参必须可用）。
template <typename T>
T echo_value(T value)
{
	return value;
}

} // namespace

#define CXX14_CSTDINT_IS_LVALUE(expr) (sizeof(probe_lvalue(expr)) == 1)
#define CXX14_CSTDINT_BINDS_LREF(expr) (sizeof(probe_lref(expr)) == 1)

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
	// 探针自检：左值变量必须判为左值（否则断言可能恒真/恒假）。
	cxx14::int64_t lvalue_variable = 1;
	const cxx14::int64_t const_lvalue_variable = 2;
	EXPECT_TRUE(CXX14_CSTDINT_IS_LVALUE(lvalue_variable));
	EXPECT_TRUE(CXX14_CSTDINT_IS_LVALUE(const_lvalue_variable));
	EXPECT_TRUE(CXX14_CSTDINT_BINDS_LREF(lvalue_variable));

	// 常量构造宏（INT*_C / UINT*_C / *MAX_C）。
	EXPECT_FALSE(CXX14_CSTDINT_IS_LVALUE(INT8_C(1)));
	EXPECT_FALSE(CXX14_CSTDINT_IS_LVALUE(INT16_C(1)));
	EXPECT_FALSE(CXX14_CSTDINT_IS_LVALUE(INT32_C(1)));
	EXPECT_FALSE(CXX14_CSTDINT_IS_LVALUE(INT64_C(1)));
	EXPECT_FALSE(CXX14_CSTDINT_IS_LVALUE(UINT8_C(1)));
	EXPECT_FALSE(CXX14_CSTDINT_IS_LVALUE(UINT16_C(1)));
	EXPECT_FALSE(CXX14_CSTDINT_IS_LVALUE(UINT32_C(1)));
	EXPECT_FALSE(CXX14_CSTDINT_IS_LVALUE(UINT64_C(1)));
	EXPECT_FALSE(CXX14_CSTDINT_IS_LVALUE(INTMAX_C(1)));
	EXPECT_FALSE(CXX14_CSTDINT_IS_LVALUE(UINTMAX_C(1)));

	// MIN/MAX 宏同样是纯右值。
	EXPECT_FALSE(CXX14_CSTDINT_IS_LVALUE(INT8_MAX));
	EXPECT_FALSE(CXX14_CSTDINT_IS_LVALUE(INT64_MAX));
	EXPECT_FALSE(CXX14_CSTDINT_IS_LVALUE(UINT64_MAX));
	EXPECT_FALSE(CXX14_CSTDINT_IS_LVALUE(INTPTR_MAX));
	EXPECT_FALSE(CXX14_CSTDINT_IS_LVALUE(UINTPTR_MAX));
	EXPECT_FALSE(CXX14_CSTDINT_IS_LVALUE(INTMAX_MAX));
	EXPECT_FALSE(CXX14_CSTDINT_IS_LVALUE(UINTMAX_MAX));
	EXPECT_FALSE(CXX14_CSTDINT_IS_LVALUE(PTRDIFF_MAX));
	EXPECT_FALSE(CXX14_CSTDINT_IS_LVALUE(SIZE_MAX));

	// 纯右值不可绑定非 const 左值引用（与 C++14 一致）。
	EXPECT_FALSE(CXX14_CSTDINT_BINDS_LREF(INT64_C(1)));
	EXPECT_FALSE(CXX14_CSTDINT_BINDS_LREF(INTMAX_MAX));
	EXPECT_FALSE(CXX14_CSTDINT_BINDS_LREF(SIZE_MAX));

	// 但可绑定 const&（生命周期延长）与按值传参。
	const cxx14::int64_t &r1 = INT64_C(1);
	const cxx14::intmax_t &r2 = INTMAX_MAX;
	const cxx14::uintmax_t &r3 = UINTMAX_MAX;
	const std::size_t &r4 = SIZE_MAX;
	EXPECT_EQ(1, r1);
	EXPECT_TRUE(r2 == INTMAX_MAX);
	EXPECT_TRUE(r3 == UINTMAX_MAX);
	EXPECT_TRUE(r4 == SIZE_MAX);
	EXPECT_EQ((cxx14::int32_t)1, echo_value(INT32_C(1)));
	EXPECT_EQ((cxx14::intmax_t)1, echo_value(INTMAX_C(1)));
	EXPECT_EQ((cxx14::uintmax_t)1, echo_value(UINTMAX_C(1)));
}

// ---------------------------------------------------------------------------
// 宏取值/宽度与别名一致（值类型语义，无返回引用）
// ---------------------------------------------------------------------------
TEST(CstdintRef, MacroExpansionsMatchAliasWidthsAndValues)
{
	// 常量构造宏的值/宽度与目标别名一致（C++14 [cstdint.syn] 的宽度承诺）。
	EXPECT_EQ(sizeof(cxx14::int64_t), sizeof(INT64_C(1)));
	EXPECT_EQ(sizeof(cxx14::uint64_t), sizeof(UINT64_C(1)));
	EXPECT_EQ(sizeof(cxx14::intmax_t), sizeof(INTMAX_C(1)));
	EXPECT_EQ(sizeof(cxx14::uintmax_t), sizeof(UINTMAX_C(1)));
	EXPECT_EQ(sizeof(cxx14::intptr_t), sizeof(INTPTR_MAX));
	EXPECT_EQ(sizeof(cxx14::uintptr_t), sizeof(UINTPTR_MAX));

	EXPECT_TRUE((cxx14::int64_t)INT64_C(1) == 1);
	EXPECT_TRUE((cxx14::uint64_t)UINT64_C(1) == 1u);
	EXPECT_TRUE((cxx14::intmax_t)INTMAX_C(1) == 1);
	EXPECT_TRUE((cxx14::uintmax_t)UINTMAX_C(1) == 1u);

	// MIN/MAX 与类型极值一致（值类型；宏本身不是左值，见上一用例）。
	EXPECT_TRUE(INT64_MAX == (cxx14::int64_t)(((cxx14::uint64_t)-1) >> 1));
	EXPECT_TRUE(UINT64_MAX == (cxx14::uint64_t)-1);
	EXPECT_TRUE(INT8_MAX == 127);
	EXPECT_TRUE(INT8_MIN == -128);
	EXPECT_TRUE(UINT8_MAX == 255u);
	EXPECT_TRUE(INTPTR_MAX == (cxx14::intptr_t)(((cxx14::uintptr_t)-1) >> 1));
	EXPECT_TRUE(UINTPTR_MAX == (cxx14::uintptr_t)-1);
	EXPECT_TRUE(INTMAX_MAX == (cxx14::intmax_t)(((cxx14::uintmax_t)-1) >> 1));
	EXPECT_TRUE(UINTMAX_MAX == (cxx14::uintmax_t)-1);

	// 尺寸族宏与 cstddef 尺寸类型关系一致。
	EXPECT_TRUE(SIZE_MAX == (std::size_t)-1);
	EXPECT_TRUE(PTRDIFF_MAX > 0);
	EXPECT_TRUE((std::size_t)PTRDIFF_MAX == (((std::size_t)-1) >> 1));

	// 宏结果可安全转换到别名类型（值语义，无引用/无隐式取址）。
	const cxx14::uint64_t u = UINT64_C(18446744073709551615);
	EXPECT_TRUE(u == (cxx14::uint64_t)-1);
	const cxx14::intmax_t m = INTMAX_C(42);
	EXPECT_TRUE(m == 42);
}

// ---------------------------------------------------------------------------
// 指针宽度别名的值↔指针边界（无引用）
// ---------------------------------------------------------------------------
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
