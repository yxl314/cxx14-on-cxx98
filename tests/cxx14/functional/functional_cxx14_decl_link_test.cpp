// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// tests/cxx14/functional/functional_cxx14_decl_link_test.cpp
//
// functional · 1.1.9「声明与链接」回归（C++14 档，只含公开聚合头）：
//   P0-1 hash 启用类型（枚举/整型）的 result_type/argument_type 与结果值；
//   P0-2 cv 限定整型（const int/volatile int/const long long）不得启用；
//   P0-3 hash 禁用主模板的声明面锁定 GCC 6.4（不可默认构造/拷贝/析构、
//        非平凡可拷贝、不泄漏 typedef、无可调用 operator()）；
//   P0-4 cxx14::result_of 经公开聚合头可见，且跨 TU 使用同一实体（_tu4.cpp
//        另 TU 使用）；独立头 <cxx14/functional/result_of.hpp> 单独包含时的
//        可见性由测试包含粒度规则之外的独立编译探针验证（见报告 §7）；
//   P0-5 ref/cref 左值、const 左值与 reference_wrapper 重载可用（_tu5.cpp
//        另 TU 使用）；独立头可见性同由独立编译探针验证；
//   T0（task-215）落盘复核：placeholders::_1.._29 外部链接定义与 inline 值
//        对象/typeinfo 跨 TU 地址/值稳定（修复计入 task-215，本测试锁定不回退）。
//
// 跨 TU 声明（另见同目录 _tu2.cpp/_tu3.cpp/_tu4.cpp/_tu5.cpp，均只含公开
// 聚合头 <cxx14/functional/functional.hpp>；自动链接规则见 tests/CMakeLists.txt）。

#include <gtest/gtest.h>

#include <cxx14/functional/functional.hpp>

#include <cstddef>
#include <type_traits>
#include <typeinfo>

namespace functional_cxx14_decl_link_test
{

enum decl_link_enum
{
	dl_alpha = 7,
	dl_beta = 42
};

struct decl_link_probe
{
	int twice(int x) const { return x * 2; }
};

inline int decl_link_add(int a, int b) { return a + b; }

struct decl_link_functor
{
	typedef int result_type;
	int operator()(int x) const { return x; }
};

std::size_t tu3_placeholder_addresses(const void *(&out)[29]);
const void *tu3_typeinfo_bad_function_call();
const void *tu3_typeinfo_hash_int();
const void *tu3_typeinfo_function();
const void *tu3_typeinfo_reference_wrapper();
std::size_t tu3_hash_int(int v);
int tu3_bind_memfn_probe(int v);
int tu3_mem_fn_probe(int v);
int tu2_result_of_value();
std::size_t tu2_hash_long_long(long long v);
std::size_t tu2_hash_enum(decl_link_enum v);
std::size_t tu2_hash_const_enum(const decl_link_enum &v);
int tu2_function_call();
int tu2_ref_cref_probe();
int tu2_bind_placeholder_dispatch();
int tu2_invoke_probe();
const void *tu2_typeinfo_bind();
const void *tu2_typeinfo_mem_fn();
int tu4_result_of_standalone();
int tu5_ref_cref_standalone();

} // namespace functional_cxx14_decl_link_test

namespace
{

// ---- 无 C++14 void_t 的成员 typedef 探测 ----------------------------------
template <typename _Tp>
struct has_result_type
{
	template <typename _U>
	static char probe(typename _U::result_type *);
	template <typename _U>
	static long probe(...);
	static const bool value = sizeof(probe<_Tp>(0)) == 1;
};

template <typename _Tp>
struct has_argument_type
{
	template <typename _U>
	static char probe(typename _U::argument_type *);
	template <typename _U>
	static long probe(...);
	static const bool value = sizeof(probe<_Tp>(0)) == 1;
};

template <typename _Hash, typename _Arg>
struct is_hash_callable
{
	template <typename _H>
	static auto probe(int)
	    -> decltype(std::declval<_H>()(std::declval<_Arg>()), std::true_type());
	template <typename _H>
	static std::false_type probe(...);
	static const bool value =
	    decltype(probe<_Hash>(0))::value;
};

// 三个 `static const bool value` 在无优化构建下会被 EXPECT_* 绑定为 const
// 引用（odr-use）；类内初始化不构成定义，故补类外定义，避免 -O0 链接失败。
template <typename _Tp>
const bool has_result_type<_Tp>::value;

template <typename _Tp>
const bool has_argument_type<_Tp>::value;

template <typename _Hash, typename _Arg>
const bool is_hash_callable<_Hash, _Arg>::value;

struct PlainClass
{
	int value;
	PlainClass() : value(0) {}
};

struct ConvertibleToSize
{
	operator std::size_t() const { return 5u; }
};

// CONTRACT: functional:59
TEST(FunctionalCxx14DeclLink, HashEnabledMembersAndValues)
{
	// 显式特化族（非 cv 整型/浮点/指针）：成员 typedef 与结果值。
	::testing::StaticAssertTypeEq<cxx14::hash<int>::result_type, std::size_t>();
	::testing::StaticAssertTypeEq<cxx14::hash<int>::argument_type, int>();
	::testing::StaticAssertTypeEq<cxx14::hash<long long>::result_type, std::size_t>();
	::testing::StaticAssertTypeEq<cxx14::hash<long long>::argument_type, long long>();
	::testing::StaticAssertTypeEq<cxx14::hash<int *>::argument_type, int *>();
	::testing::StaticAssertTypeEq<cxx14::hash<const char *>::argument_type, const char *>();
	::testing::StaticAssertTypeEq<cxx14::hash<functional_cxx14_decl_link_test::decl_link_enum>::result_type,
	                             std::size_t>();
	::testing::StaticAssertTypeEq<cxx14::hash<functional_cxx14_decl_link_test::decl_link_enum>::argument_type,
	                             functional_cxx14_decl_link_test::decl_link_enum>();

	EXPECT_TRUE((has_result_type<cxx14::hash<int> >::value));
	EXPECT_TRUE((has_argument_type<cxx14::hash<int> >::value));
	EXPECT_TRUE((is_hash_callable<cxx14::hash<int>, int>::value));
	EXPECT_TRUE((is_hash_callable<cxx14::hash<long long>, long long>::value));
	EXPECT_TRUE((is_hash_callable<cxx14::hash<const char *>, const char *>::value));

	EXPECT_EQ(static_cast<std::size_t>(0), cxx14::hash<int>()(0));
	EXPECT_EQ(static_cast<std::size_t>(42), cxx14::hash<int>()(42));
	EXPECT_EQ(static_cast<std::size_t>(-1), cxx14::hash<int>()(-1));
	EXPECT_EQ(static_cast<std::size_t>(7), cxx14::hash<long long>()(7LL));
	EXPECT_EQ(static_cast<std::size_t>(-1), cxx14::hash<long long>()(-1LL));
	EXPECT_EQ(static_cast<std::size_t>(1), cxx14::hash<bool>()(true));
	EXPECT_EQ(static_cast<std::size_t>(0), cxx14::hash<bool>()(false));
	EXPECT_EQ(static_cast<std::size_t>('A'), cxx14::hash<char>()('A'));

	// 枚举启用（GCC 6.4：__hash_enum 经整型哈希），const 枚举同样启用。
	typedef functional_cxx14_decl_link_test::decl_link_enum E;
	EXPECT_TRUE((is_hash_callable<cxx14::hash<E>, E>::value));
	EXPECT_EQ(static_cast<std::size_t>(7), cxx14::hash<E>()(functional_cxx14_decl_link_test::dl_alpha));
	EXPECT_TRUE((is_hash_callable<cxx14::hash<const E>, E>::value));
	EXPECT_EQ(static_cast<std::size_t>(42),
	          cxx14::hash<const E>()(functional_cxx14_decl_link_test::dl_beta));

	// 指针特化。
	int object = 0;
	EXPECT_EQ(reinterpret_cast<std::size_t>(&object), cxx14::hash<int *>()(&object));
}

// CONTRACT: functional:60
TEST(FunctionalCxx14DeclLink, DisabledHashDeclarationSurfaceLockedToGcc64)
{
	// 禁用主模板（普通类）：GCC 6.4 __hash_enum<T,false> 私有移动构造/析构，
	// 因此不可默认构造、不可拷贝、不可析构、非平凡可拷贝、不泄漏 typedef、
	// 无可调用 operator()；可转换到 size_t 的类也不得被启用。
	typedef cxx14::hash<PlainClass> DisabledPlain;
	EXPECT_FALSE(std::is_default_constructible<DisabledPlain>::value);
	EXPECT_FALSE(std::is_copy_constructible<DisabledPlain>::value);
	EXPECT_FALSE(std::is_move_constructible<DisabledPlain>::value);
	EXPECT_FALSE(std::is_destructible<DisabledPlain>::value);
	EXPECT_FALSE(std::is_trivially_copyable<DisabledPlain>::value);
	EXPECT_TRUE(std::is_empty<DisabledPlain>::value);
	EXPECT_FALSE((has_result_type<DisabledPlain>::value));
	EXPECT_FALSE((has_argument_type<DisabledPlain>::value));
	EXPECT_FALSE((is_hash_callable<DisabledPlain, PlainClass>::value));
	EXPECT_FALSE((is_hash_callable<DisabledPlain, int>::value));

	// P0-2：cv 限定整型不得启用（GCC 6.4 的 hash<int> 等显式特化均为非 cv）。
	typedef cxx14::hash<const int> DisabledConstInt;
	typedef cxx14::hash<volatile int> DisabledVolatileInt;
	typedef cxx14::hash<const long long> DisabledConstLongLong;
	EXPECT_FALSE(std::is_default_constructible<DisabledConstInt>::value);
	EXPECT_FALSE(std::is_copy_constructible<DisabledConstInt>::value);
	EXPECT_FALSE(std::is_destructible<DisabledConstInt>::value);
	EXPECT_FALSE(std::is_destructible<DisabledVolatileInt>::value);
	EXPECT_FALSE(std::is_destructible<DisabledConstLongLong>::value);
	EXPECT_FALSE((has_result_type<DisabledConstInt>::value));
	EXPECT_FALSE((has_argument_type<DisabledConstInt>::value));
	EXPECT_FALSE((is_hash_callable<DisabledConstInt, int>::value));
	EXPECT_FALSE((is_hash_callable<DisabledVolatileInt, int>::value));
	EXPECT_FALSE((is_hash_callable<DisabledConstLongLong, long long>::value));

	// 可转换到 size_t 的类在 1.0.7 A 复审后已不属启用面，此处锁定不回退。
	typedef cxx14::hash<ConvertibleToSize> DisabledConvertible;
	EXPECT_FALSE((is_hash_callable<DisabledConvertible, ConvertibleToSize>::value));
	EXPECT_FALSE((is_hash_callable<DisabledConvertible, std::size_t>::value));

	// 启用面与禁用面的 typedef 可见性互不污染。
	EXPECT_TRUE((has_result_type<cxx14::hash<int> >::value));
	EXPECT_FALSE((has_result_type<DisabledPlain>::value));
}

// CONTRACT: functional:53
TEST(FunctionalCxx14DeclLink, ResultOfVisibleFromAggregateHeaderAcrossTu)
{
	// P0-4：聚合头 + TU2 均只包含公开聚合头，cxx14::result_of 可见且跨 TU
	// 推导同一类型（弱结果类型口径：见契约 #53）。
	typedef int (*int_unary_pointer)(int);
	::testing::StaticAssertTypeEq<
	    cxx14::result_of<int_unary_pointer(int)>::type, int>();
	::testing::StaticAssertTypeEq<
	    cxx14::result_of<functional_cxx14_decl_link_test::decl_link_functor(int)>::type,
	    int>();
	::testing::StaticAssertTypeEq<
	    cxx14::result_of<functional_cxx14_decl_link_test::decl_link_functor(int, char)>::type,
	    int>();

	typedef cxx14::result_of<
	    functional_cxx14_decl_link_test::decl_link_functor(int)>::type result_t;
	EXPECT_TRUE((std::is_same<result_t, int>::value));
	EXPECT_EQ(2, functional_cxx14_decl_link_test::tu2_result_of_value());
	// _tu4.cpp 在另一 TU 使用 cxx14::result_of（跨 TU 同一实体）。
	EXPECT_EQ(42, functional_cxx14_decl_link_test::tu4_result_of_standalone());
}

// CONTRACT: functional:16
TEST(FunctionalCxx14DeclLink, RefCrefLvalueAndWrapperOverloadsUsable)
{
	using functional_cxx14_decl_link_test::decl_link_add;
	int x = 5;
	const int cx = 7;

	// 左值与 const 左值。
	const int *px = &x;
	const int *pcx = &cx;
	EXPECT_EQ(px, &cxx14::ref(x).get());
	EXPECT_EQ(px, &cxx14::cref(x).get());
	EXPECT_EQ(pcx, &cxx14::ref(cx).get());
	EXPECT_EQ(pcx, &cxx14::cref(cx).get());
	::testing::StaticAssertTypeEq<decltype(cxx14::ref(x)), cxx14::reference_wrapper<int> >();
	::testing::StaticAssertTypeEq<decltype(cxx14::cref(x)),
	                             cxx14::reference_wrapper<const int> >();
	::testing::StaticAssertTypeEq<decltype(cxx14::ref(cx)),
	                             cxx14::reference_wrapper<const int> >();

	// T0 前的包装器重载（ref(ref(x))/cref(ref(x))/ref(cref(x))）均可解析。
	::testing::StaticAssertTypeEq<decltype(cxx14::ref(cxx14::ref(x))),
	                             cxx14::reference_wrapper<int> >();
	::testing::StaticAssertTypeEq<decltype(cxx14::cref(cxx14::ref(x))),
	                             cxx14::reference_wrapper<const int> >();
	::testing::StaticAssertTypeEq<decltype(cxx14::ref(cxx14::cref(x))),
	                             cxx14::reference_wrapper<const int> >();
	EXPECT_EQ(px, &cxx14::ref(cxx14::ref(x)).get());
	EXPECT_EQ(px, &cxx14::cref(cxx14::ref(x)).get());
	EXPECT_EQ(px, &cxx14::ref(cxx14::cref(x)).get());

	int &bound = cxx14::ref(x);
	bound = 9;
	EXPECT_EQ(9, x);

	// 可调用左值与跨 TU 的 function/bind/invoke 基本路径。
	EXPECT_EQ(5, cxx14::ref(decl_link_add)(2, 3));
	EXPECT_EQ(42, functional_cxx14_decl_link_test::tu2_function_call());
	EXPECT_EQ(15, functional_cxx14_decl_link_test::tu2_ref_cref_probe());
	EXPECT_EQ(42, functional_cxx14_decl_link_test::tu2_bind_placeholder_dispatch());
	EXPECT_EQ(42, functional_cxx14_decl_link_test::tu2_invoke_probe());
	// _tu5.cpp 在另一 TU 使用 ref/cref 与包装器重载（跨 TU 同一实体）。
	EXPECT_EQ(43, functional_cxx14_decl_link_test::tu5_ref_cref_standalone());
}

// CONTRACT: functional:24
TEST(FunctionalCxx14DeclLink, PlaceholdersAndInlineValuesStableAcrossTus)
{
	using namespace cxx14::placeholders;
	const void *local[29] = {
	    &_1,  &_2,  &_3,  &_4,  &_5,  &_6,  &_7,  &_8,  &_9,  &_10,
	    &_11, &_12, &_13, &_14, &_15, &_16, &_17, &_18, &_19, &_20,
	    &_21, &_22, &_23, &_24, &_25, &_26, &_27, &_28, &_29};
	const void *remote[29] = {0};
	std::size_t count =
	    functional_cxx14_decl_link_test::tu3_placeholder_addresses(remote);
	EXPECT_EQ(29u, count);
	for (std::size_t i = 0; i < 29u && i < count; ++i)
		EXPECT_EQ(local[i], remote[i]) << "placeholder #" << (i + 1);

	// 占位符类型在 C++14 下唯一：_1.._29 类型为 _Placeholder<N>，可区分。
	EXPECT_TRUE((std::is_same<decltype(_1), const cxx14::_Placeholder<1> >::value));
	EXPECT_TRUE((std::is_same<decltype(_29), const cxx14::_Placeholder<29> >::value));
	EXPECT_FALSE((std::is_same<decltype(_1), decltype(_2)>::value));

	// 值函数/哈希结果跨 TU 一致。
	EXPECT_EQ(static_cast<std::size_t>(1LL << 40),
	          functional_cxx14_decl_link_test::tu2_hash_long_long(1LL << 40));
	EXPECT_EQ(static_cast<std::size_t>(42),
	          functional_cxx14_decl_link_test::tu2_hash_enum(
	              functional_cxx14_decl_link_test::dl_beta));
	EXPECT_EQ(static_cast<std::size_t>(7),
	          functional_cxx14_decl_link_test::tu2_hash_const_enum(
	              functional_cxx14_decl_link_test::dl_alpha));
	EXPECT_EQ(static_cast<std::size_t>(11),
	          functional_cxx14_decl_link_test::tu3_hash_int(11));
	EXPECT_EQ(24, functional_cxx14_decl_link_test::tu3_bind_memfn_probe(12));
	EXPECT_EQ(24, functional_cxx14_decl_link_test::tu3_mem_fn_probe(12));

	// typeinfo 身份跨 TU 稳定（bad_function_call/hash/function/refwrap/bind/mem_fn）。
	EXPECT_EQ(&typeid(cxx14::bad_function_call),
	          functional_cxx14_decl_link_test::tu3_typeinfo_bad_function_call());
	EXPECT_EQ(&typeid(cxx14::hash<int>),
	          functional_cxx14_decl_link_test::tu3_typeinfo_hash_int());
	EXPECT_EQ(&typeid(cxx14::function<void()>),
	          functional_cxx14_decl_link_test::tu3_typeinfo_function());
	EXPECT_EQ(&typeid(cxx14::reference_wrapper<int>),
	          functional_cxx14_decl_link_test::tu3_typeinfo_reference_wrapper());
	EXPECT_EQ(&typeid(cxx14::bind(functional_cxx14_decl_link_test::decl_link_add,
	                             cxx14::placeholders::_1,
	                             cxx14::placeholders::_2)),
	          functional_cxx14_decl_link_test::tu2_typeinfo_bind());
	EXPECT_EQ(&typeid(cxx14::mem_fn(
	              &functional_cxx14_decl_link_test::decl_link_probe::twice)),
	          functional_cxx14_decl_link_test::tu2_typeinfo_mem_fn());
}

} // namespace
