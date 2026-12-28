// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/typeindex/typeindex.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>
#include <typeinfo>

#include "unit/type_traits/support_type_traits_fixtures.hpp"

namespace
{

typedef cxx14::type_index ti_type;
typedef cxx14::hash<cxx14::type_index> ti_hash;

struct derived_index : cxx14::type_index
{
  explicit derived_index(const std::type_info &__type)
    : cxx14::type_index(__type)
  {
  }
};

struct derived_hash : cxx14::hash<cxx14::type_index>
{
};

struct ti_alpha
{
};

struct ti_beta
{
};

}

TEST(TypeIndexSpecialMembers, ImplicitSpecialMembersAndNoDefaultCtor)
{
  ttfix::static_check<!cxx14::is_default_constructible<ti_type>::value>();
  EXPECT_FALSE((cxx14::is_default_constructible<ti_type>::value));

  ttfix::static_check<cxx14::is_copy_constructible<ti_type>::value>();
  ttfix::static_check<cxx14::is_move_constructible<ti_type>::value>();
  ttfix::static_check<cxx14::is_copy_assignable<ti_type>::value>();
  ttfix::static_check<cxx14::is_move_assignable<ti_type>::value>();
  ttfix::static_check<cxx14::is_destructible<ti_type>::value>();
  ttfix::static_check<cxx14::is_nothrow_copy_constructible<ti_type>::value>();
  ttfix::static_check<cxx14::is_nothrow_move_constructible<ti_type>::value>();
  ttfix::static_check<cxx14::is_nothrow_copy_assignable<ti_type>::value>();
  ttfix::static_check<cxx14::is_nothrow_destructible<ti_type>::value>();

  ttfix::static_check<cxx14::is_trivially_copyable<ti_type>::value>();
  ttfix::static_check<cxx14::is_trivially_destructible<ti_type>::value>();
  ttfix::static_check<!cxx14::is_trivial<ti_type>::value>();
  ttfix::static_check<!cxx14::is_empty<ti_type>::value>();
  ttfix::static_check<cxx14::is_class<ti_type>::value>();
  ttfix::static_check<!cxx14::is_union<ti_type>::value>();
  ttfix::static_check<!cxx14::is_abstract<ti_type>::value>();
  ttfix::static_check<!cxx14::is_polymorphic<ti_type>::value>();
  ttfix::static_check<!cxx14::has_virtual_destructor<ti_type>::value>();

  EXPECT_TRUE((cxx14::is_copy_constructible<ti_type>::value));
  EXPECT_TRUE((cxx14::is_copy_assignable<ti_type>::value));
  EXPECT_TRUE((cxx14::is_destructible<ti_type>::value));
  EXPECT_TRUE((cxx14::is_trivially_copyable<ti_type>::value));
  EXPECT_FALSE((cxx14::is_trivial<ti_type>::value));

  ti_type a(typeid(ti_alpha));
  ti_type b(a);
  ti_type c(typeid(ti_beta));
  EXPECT_TRUE(a == b);
  EXPECT_EQ(a.hash_code(), b.hash_code());
  c = a;
  EXPECT_TRUE(c == a);
  EXPECT_EQ(c.hash_code(), a.hash_code());
}

TEST(TypeIndexSpecialMembers, ConstructionAndConversionBoundaries)
{
  const std::type_info &alpha = typeid(ti_alpha);

  ttfix::static_check<cxx14::is_constructible<ti_type, const std::type_info &>::value>();
  ttfix::static_check<cxx14::is_constructible<ti_type, std::type_info &>::value>();
  ttfix::static_check<cxx14::is_constructible<ti_type, std::type_info>::value>();
  ttfix::static_check<cxx14::is_convertible<const std::type_info &, ti_type>::value>();
  ttfix::static_check<cxx14::is_convertible<std::type_info &, ti_type>::value>();

  ttfix::static_check<!
      cxx14::is_constructible<ti_type, const volatile std::type_info &>::value>();

  ttfix::static_check<!cxx14::is_constructible<ti_type, int>::value>();
  ttfix::static_check<!cxx14::is_constructible<ti_type, const char *>::value>();
  ttfix::static_check<!
      cxx14::is_constructible<ti_type, const std::type_info *>::value>();
  ttfix::static_check<!cxx14::is_convertible<int, ti_type>::value>();
  ttfix::static_check<!cxx14::is_convertible<const char *, ti_type>::value>();

  ttfix::static_check<!cxx14::is_convertible<ti_type, const std::type_info &>::value>();
  ttfix::static_check<!cxx14::is_convertible<ti_type, bool>::value>();
  ttfix::static_check<!cxx14::is_convertible<ti_type, int>::value>();

  ttfix::static_check<cxx14::is_assignable<ti_type &, const std::type_info &>::value>();
  ttfix::static_check<cxx14::is_assignable<ti_type &, std::type_info &>::value>();
  ttfix::static_check<cxx14::is_assignable<ti_type &, const ti_type &>::value>();
  ttfix::static_check<!cxx14::is_assignable<ti_type &, int>::value>();
  ttfix::static_check<!cxx14::is_assignable<ti_type &, const char *>::value>();

  ti_type implicit = alpha;
  EXPECT_TRUE(implicit == ti_type(alpha));
  ti_type assigned(typeid(ti_beta));
  assigned = alpha;
  EXPECT_TRUE(assigned == ti_type(alpha));
  EXPECT_EQ(assigned.hash_code(), ti_type(alpha).hash_code());
}

TEST(TypeIndexSpecialMembers, HashFunctorSpecialMembers)
{
  ttfix::static_check<cxx14::is_default_constructible<ti_hash>::value>();
  ttfix::static_check<cxx14::is_copy_constructible<ti_hash>::value>();
  ttfix::static_check<cxx14::is_move_constructible<ti_hash>::value>();
  ttfix::static_check<cxx14::is_copy_assignable<ti_hash>::value>();
  ttfix::static_check<cxx14::is_move_assignable<ti_hash>::value>();
  ttfix::static_check<cxx14::is_destructible<ti_hash>::value>();
  ttfix::static_check<cxx14::is_nothrow_default_constructible<ti_hash>::value>();
  ttfix::static_check<cxx14::is_nothrow_copy_constructible<ti_hash>::value>();
  ttfix::static_check<cxx14::is_nothrow_copy_assignable<ti_hash>::value>();
  ttfix::static_check<cxx14::is_nothrow_destructible<ti_hash>::value>();
  ttfix::static_check<cxx14::is_empty<ti_hash>::value>();
  ttfix::static_check<cxx14::is_trivially_copyable<ti_hash>::value>();
  ttfix::static_check<cxx14::is_standard_layout<ti_hash>::value>();
  ttfix::static_check<cxx14::is_class<ti_hash>::value>();
  ttfix::static_check<!cxx14::is_polymorphic<ti_hash>::value>();
  ttfix::static_check<!cxx14::is_abstract<ti_hash>::value>();
  ttfix::static_check<!cxx14::has_virtual_destructor<ti_hash>::value>();

  ttfix::static_check<
      cxx14::is_same<ti_hash::result_type, std::size_t>::value>();
  ttfix::static_check<
      cxx14::is_same<ti_hash::argument_type, ti_type>::value>();

  const ti_hash hasher = ti_hash();
  const ti_type value(typeid(ti_alpha));
  EXPECT_EQ(value.hash_code(), hasher(value));
  ti_hash copied(hasher);
  EXPECT_EQ(value.hash_code(), copied(value));
  ti_hash assigned;
  assigned = hasher;
  EXPECT_EQ(value.hash_code(), assigned(value));
}

TEST(TypeIndexSpecialMembers, AccessControlAndDerivability)
{
  ttfix::static_check<cxx14::is_base_of<ti_type, derived_index>::value>();
  ttfix::static_check<cxx14::is_base_of<ti_hash, derived_hash>::value>();
  ttfix::static_check<!cxx14::is_default_constructible<derived_index>::value>();

  ttfix::static_check<
      cxx14::is_constructible<ti_type, const derived_index &>::value>();
  ttfix::static_check<
      cxx14::is_constructible<ti_type, derived_index>::value>();
  ttfix::static_check<cxx14::is_convertible<derived_index &, ti_type &>::value>();
  ttfix::static_check<cxx14::is_convertible<derived_index &, ti_type>::value>();
  ttfix::static_check<!cxx14::is_convertible<ti_type &, derived_index &>::value>();
  ttfix::static_check<!cxx14::is_convertible<ti_type, derived_index>::value>();
  ttfix::static_check<cxx14::is_assignable<ti_type &, const derived_index &>::value>();

  const std::type_info &alpha = typeid(ti_alpha);
  derived_index derived(alpha);
  ti_type sliced = derived;
  EXPECT_TRUE(sliced == ti_type(alpha));
  EXPECT_EQ(sliced.hash_code(), ti_type(alpha).hash_code());
  ti_type assigned(typeid(ti_beta));
  assigned = derived;
  EXPECT_TRUE(assigned == ti_type(alpha));

  EXPECT_TRUE(derived == ti_type(alpha));
  EXPECT_STREQ(alpha.name(), derived.name());
  EXPECT_EQ(derived.hash_code(), ti_type(alpha).hash_code());

  ttfix::static_check<cxx14::is_base_of<ti_type, ti_type>::value>();
}
