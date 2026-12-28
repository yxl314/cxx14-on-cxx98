// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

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

}

namespace
{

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

TEST(FunctionalCxx14DeclLink, HashEnabledMembersAndValues)
{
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

	typedef functional_cxx14_decl_link_test::decl_link_enum E;
	EXPECT_TRUE((is_hash_callable<cxx14::hash<E>, E>::value));
	EXPECT_EQ(static_cast<std::size_t>(7), cxx14::hash<E>()(functional_cxx14_decl_link_test::dl_alpha));
	EXPECT_TRUE((is_hash_callable<cxx14::hash<const E>, E>::value));
	EXPECT_EQ(static_cast<std::size_t>(42),
	          cxx14::hash<const E>()(functional_cxx14_decl_link_test::dl_beta));

	int object = 0;
	EXPECT_EQ(reinterpret_cast<std::size_t>(&object), cxx14::hash<int *>()(&object));
}

TEST(FunctionalCxx14DeclLink, DisabledHashDeclarationSurfaceLockedToGcc64)
{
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

	typedef cxx14::hash<ConvertibleToSize> DisabledConvertible;
	EXPECT_FALSE((is_hash_callable<DisabledConvertible, ConvertibleToSize>::value));
	EXPECT_FALSE((is_hash_callable<DisabledConvertible, std::size_t>::value));

	EXPECT_TRUE((has_result_type<cxx14::hash<int> >::value));
	EXPECT_FALSE((has_result_type<DisabledPlain>::value));
}

TEST(FunctionalCxx14DeclLink, ResultOfVisibleFromAggregateHeaderAcrossTu)
{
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
	EXPECT_EQ(42, functional_cxx14_decl_link_test::tu4_result_of_standalone());
}

TEST(FunctionalCxx14DeclLink, RefCrefLvalueAndWrapperOverloadsUsable)
{
	using functional_cxx14_decl_link_test::decl_link_add;
	int x = 5;
	const int cx = 7;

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

	EXPECT_EQ(5, cxx14::ref(decl_link_add)(2, 3));
	EXPECT_EQ(42, functional_cxx14_decl_link_test::tu2_function_call());
	EXPECT_EQ(15, functional_cxx14_decl_link_test::tu2_ref_cref_probe());
	EXPECT_EQ(42, functional_cxx14_decl_link_test::tu2_bind_placeholder_dispatch());
	EXPECT_EQ(42, functional_cxx14_decl_link_test::tu2_invoke_probe());
	EXPECT_EQ(43, functional_cxx14_decl_link_test::tu5_ref_cref_standalone());
}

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

	EXPECT_TRUE((std::is_same<decltype(_1), const cxx14::_Placeholder<1> >::value));
	EXPECT_TRUE((std::is_same<decltype(_29), const cxx14::_Placeholder<29> >::value));
	EXPECT_FALSE((std::is_same<decltype(_1), decltype(_2)>::value));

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

}
