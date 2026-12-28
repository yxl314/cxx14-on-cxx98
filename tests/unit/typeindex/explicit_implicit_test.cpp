// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/container/container.hpp>
#include <cxx14/cstddef.hpp>
#include <cxx14/typeindex/typeindex.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>
#include <typeinfo>

namespace
{

typedef cxx14::type_index ti_type;
typedef cxx14::hash<cxx14::type_index> ti_hash;

void take_by_value(ti_type)
{
}

const ti_type &take_by_cref(const ti_type &value)
{
	return value;
}

ti_type return_from_type_info()
{
	return typeid(int);
}

}

TEST(TypeIndexExplicitImplicit, ImplicitTypeInfoConversionContexts)
{
	ti_type from_copyinit = typeid(int);
	EXPECT_TRUE(from_copyinit == typeid(int));
	EXPECT_EQ(from_copyinit.name(), typeid(int).name());

	ti_type from_direct(typeid(int));
	EXPECT_TRUE(from_direct == from_copyinit);

	take_by_value(typeid(int));
	EXPECT_TRUE(take_by_cref(typeid(int)) == typeid(int));
	ti_type from_return = return_from_type_info();
	EXPECT_TRUE(from_return == typeid(int));

	ti_type int_ti(typeid(int));
	ti_type chosen_true = true ? int_ti : typeid(double);
	ti_type chosen_false = false ? int_ti : typeid(double);
	EXPECT_TRUE(chosen_true == typeid(int));
	EXPECT_TRUE(chosen_false == typeid(double));

	ti_type target(typeid(int));
	target = typeid(double);
	EXPECT_TRUE(target == typeid(double));
	target = typeid(int);
	EXPECT_TRUE(target == typeid(int));
}

TEST(TypeIndexExplicitImplicit, ComparisonsAcceptTypeInfoRightOperand)
{
	const ti_type int_ti(typeid(int));
	const ti_type double_ti(typeid(double));

	EXPECT_TRUE(int_ti == typeid(int));
	EXPECT_FALSE(int_ti != typeid(int));
	EXPECT_FALSE(int_ti < typeid(int));
	EXPECT_TRUE(int_ti <= typeid(int));
	EXPECT_FALSE(int_ti > typeid(int));
	EXPECT_TRUE(int_ti >= typeid(int));

	EXPECT_TRUE(int_ti != typeid(double));
	EXPECT_FALSE(int_ti == typeid(double));
	EXPECT_TRUE(int_ti < typeid(double) || (double_ti < typeid(int)));
	EXPECT_FALSE(int_ti == typeid(int) && int_ti != typeid(int));

	EXPECT_EQ(int_ti == double_ti, int_ti == typeid(double));
	EXPECT_EQ(int_ti != double_ti, int_ti != typeid(double));
	EXPECT_EQ(int_ti < double_ti, int_ti < typeid(double));
	EXPECT_EQ(int_ti <= double_ti, int_ti <= typeid(double));
	EXPECT_EQ(int_ti > double_ti, int_ti > typeid(double));
	EXPECT_EQ(int_ti >= double_ti, int_ti >= typeid(double));
}

TEST(TypeIndexExplicitImplicit, NonConvertibleSourcesAndReverseConversions)
{
	EXPECT_TRUE((cxx14::is_constructible<ti_type, const std::type_info &>::value));
	EXPECT_TRUE((cxx14::is_convertible<const std::type_info &, ti_type>::value));
	EXPECT_TRUE((cxx14::is_convertible<std::type_info &, ti_type>::value));

	EXPECT_FALSE((cxx14::is_constructible<ti_type, int>::value));
	EXPECT_FALSE((cxx14::is_constructible<ti_type, const char *>::value));
	EXPECT_FALSE((cxx14::is_constructible<ti_type, const std::type_info *>::value));
	EXPECT_FALSE((cxx14::is_convertible<int, ti_type>::value));
	EXPECT_FALSE((cxx14::is_convertible<const char *, ti_type>::value));
	EXPECT_FALSE((cxx14::is_convertible<const std::type_info *, ti_type>::value));

	EXPECT_FALSE((cxx14::is_convertible<ti_type, const std::type_info &>::value));
	EXPECT_FALSE((cxx14::is_convertible<ti_type, int>::value));
	EXPECT_FALSE((cxx14::is_convertible<ti_type, bool>::value));

	EXPECT_TRUE((cxx14::is_assignable<ti_type &, const std::type_info &>::value));
	EXPECT_FALSE((cxx14::is_assignable<ti_type &, int>::value));
	EXPECT_FALSE((cxx14::is_assignable<ti_type &, const char *>::value));
}

TEST(TypeIndexExplicitImplicit, NoBoolConversionButScalarObserversConvert)
{
	EXPECT_FALSE((cxx14::is_convertible<ti_type, bool>::value));
	EXPECT_FALSE((cxx14::is_constructible<bool, ti_type>::value));
	EXPECT_FALSE((cxx14::is_convertible<ti_hash, bool>::value));

	const ti_type ti(typeid(int));
	const char *name = ti.name();
	EXPECT_TRUE(name != 0);
	bool name_bool = name;
	EXPECT_TRUE(name_bool);

	const cxx14::size_t hash_value = ti.hash_code();
	bool hash_bool = hash_value;
	(void)hash_bool;
	EXPECT_TRUE((cxx14::is_convertible<cxx14::size_t, int>::value));
	int hash_int = static_cast<int>(ti.hash_code());
	(void)hash_int;

	const ti_hash hasher = ti_hash();
	bool call_bool = hasher(ti);
	(void)call_bool;
	EXPECT_TRUE(call_bool || !call_bool);
}

TEST(TypeIndexExplicitImplicit, HashFunctorAndContainerImplicitEntry)
{
	const ti_hash hasher = ti_hash();
	const cxx14::size_t from_index = hasher(ti_type(typeid(int)));
	const cxx14::size_t from_type_info = hasher(typeid(int));
	EXPECT_EQ(from_index, from_type_info);

	EXPECT_FALSE((cxx14::is_convertible<ti_type, ti_hash>::value));
	EXPECT_TRUE((cxx14::is_same<ti_hash::result_type, std::size_t>::value));
	EXPECT_TRUE((cxx14::is_same<ti_hash::argument_type, ti_type>::value));

	cxx14::map<ti_type, int> ordered;
	ordered[typeid(int)] = 1;
	ordered[typeid(double)] = 2;
	EXPECT_EQ(2u, ordered.size());
	EXPECT_EQ(1, ordered[typeid(int)]);
	EXPECT_EQ(2, ordered[typeid(double)]);
	EXPECT_EQ(1, ordered.find(typeid(int))->second);

	cxx14::set<ti_type> keys;
	keys.insert(typeid(int));
	EXPECT_EQ(1u, keys.size());
	EXPECT_TRUE(keys.find(typeid(int)) != keys.end());

	cxx14::unordered_map<ti_type, int> unordered;
	unordered[typeid(int)] = 3;
	EXPECT_EQ(3, unordered[typeid(int)]);
	EXPECT_EQ(1u, unordered.count(typeid(int)));
	EXPECT_EQ(3, unordered.find(typeid(int))->second);
	EXPECT_EQ(typeid(int).name(), unordered.find(typeid(int))->first.name());
}

TEST(TypeIndexExplicitImplicit, CopyAndMoveCarrierSemantics)
{
	EXPECT_TRUE((cxx14::is_copy_constructible<ti_type>::value));
	EXPECT_TRUE((cxx14::is_copy_assignable<ti_type>::value));
	EXPECT_TRUE((cxx14::is_trivially_copyable<ti_type>::value));
	EXPECT_TRUE((cxx14::is_move_constructible<ti_type>::value));
	EXPECT_TRUE((cxx14::is_move_assignable<ti_type>::value));
	EXPECT_FALSE((cxx14::is_default_constructible<ti_type>::value));

	EXPECT_TRUE((cxx14::is_empty<ti_hash>::value));
	EXPECT_TRUE((cxx14::is_trivially_copyable<ti_hash>::value));
	EXPECT_TRUE((cxx14::is_copy_constructible<ti_hash>::value));
	EXPECT_TRUE((cxx14::is_move_constructible<ti_hash>::value));
	EXPECT_TRUE((cxx14::is_move_assignable<ti_hash>::value));

	const ti_type original(typeid(int));
	ti_type copy_constructed(original);
	EXPECT_TRUE(copy_constructed == original);
	EXPECT_EQ(copy_constructed.hash_code(), original.hash_code());

	ti_type copy_assigned(typeid(double));
	copy_assigned = original;
	EXPECT_TRUE(copy_assigned == typeid(int));
	EXPECT_EQ(copy_assigned.hash_code(), original.hash_code());

	ti_type from_temp = ti_type(typeid(double));
	EXPECT_TRUE(from_temp == typeid(double));

	const ti_hash h1 = ti_hash();
	ti_hash h2(h1);
	ti_hash h3;
	h3 = h1;
	EXPECT_EQ(h1(original), h2(original));
	EXPECT_EQ(h1(original), h3(original));
}
