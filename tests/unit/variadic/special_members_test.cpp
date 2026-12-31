// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/variadic/variadic.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>
#include <new>

#include "unit/variadic/support_variadic_targets.hpp"

namespace
{

typedef cxx14::typelist<int> list_i;
typedef cxx14::typelist<int, cxx14::typelist<char> > list_ic;
typedef cxx14::typelist<int, cxx14::typelist<int&> > list_ir;
typedef cxx14::variadic::construct<vtest::Recorder, cxx14::null_type> construct0;
typedef cxx14::variadic::construct<vtest::Recorder, list_i> construct1;
typedef cxx14::variadic::construct<vtest::Recorder, list_ic> construct2;
typedef cxx14::variadic::construct<vtest::Recorder, list_ir> construct_ir;
typedef cxx14::variadic::construct<vtest::RefTarget, cxx14::typelist<int&> >
    construct_ref;
typedef cxx14::tuple_size<list_ic> size_ic;
typedef cxx14::tuple_element<0, list_ic> elem0_ic;
typedef cxx14::contains<list_ic, char> contains_char;
typedef cxx14::index_of<list_ic, char> index_char;
typedef cxx14::variadic::detail::construct_param<int> cparam_i;
typedef cxx14::variadic::detail::construct_param_lvalue<int> cparam_l_i;

}

TEST(VariadicSpecialMembers, CarrierTrivialAndAggregate)
{
  EXPECT_TRUE((cxx14::is_trivially_copyable<cxx14::null_type>::value));
  EXPECT_TRUE((cxx14::is_trivially_copyable<list_i>::value));
  EXPECT_TRUE((cxx14::is_trivially_copyable<list_ic>::value));
  EXPECT_TRUE((cxx14::is_trivially_copyable<construct0>::value));
  EXPECT_TRUE((cxx14::is_trivially_copyable<construct1>::value));
  EXPECT_TRUE((cxx14::is_trivially_copyable<construct2>::value));
  EXPECT_TRUE((cxx14::is_trivially_copyable<size_ic>::value));
  EXPECT_TRUE((cxx14::is_trivially_copyable<elem0_ic>::value));
  EXPECT_TRUE((cxx14::is_trivially_copyable<contains_char>::value));
  EXPECT_TRUE((cxx14::is_trivially_copyable<index_char>::value));
  EXPECT_TRUE((cxx14::is_trivially_copyable<cparam_i>::value));
  EXPECT_TRUE((cxx14::is_trivially_copyable<cparam_l_i>::value));

  EXPECT_TRUE((cxx14::is_trivially_default_constructible<cxx14::null_type>::value));
  EXPECT_TRUE((cxx14::is_trivially_default_constructible<list_ic>::value));
  EXPECT_TRUE((cxx14::is_trivially_default_constructible<construct2>::value));
  EXPECT_TRUE((cxx14::is_trivially_destructible<construct2>::value));

  EXPECT_TRUE((cxx14::is_empty<cxx14::null_type>::value));
  EXPECT_TRUE((cxx14::is_empty<list_ic>::value));
  EXPECT_TRUE((cxx14::is_empty<construct2>::value));
  EXPECT_TRUE((cxx14::is_empty<size_ic>::value));
  EXPECT_TRUE((cxx14::is_empty<cparam_l_i>::value));
  EXPECT_EQ(1u, sizeof(cxx14::null_type));
  EXPECT_EQ(1u, sizeof(list_ic));
  EXPECT_EQ(1u, sizeof(construct2));

  EXPECT_TRUE((cxx14::is_standard_layout<cxx14::null_type>::value));
  EXPECT_TRUE((cxx14::is_standard_layout<list_ic>::value));
  EXPECT_TRUE((cxx14::is_standard_layout<construct2>::value));
  EXPECT_FALSE((cxx14::is_polymorphic<construct2>::value));
  EXPECT_FALSE((cxx14::is_abstract<construct2>::value));

  cxx14::null_type n = {};
  list_i t = {};
  construct2 c = {};
  list_ic t2;
  list_ic t3(t2);
  t2 = t3;
  construct2 c2(c);
  c2 = c;
  size_ic s = {};
  (void)n;
  (void)t;
  (void)t2;
  (void)s;
}

TEST(VariadicSpecialMembers, TypelistCarrierCopyAssign)
{
  list_ic original;
  list_ic copy(original);
  list_ic assigned;
  assigned = original;
  list_ic &self = assigned;
  assigned = self;

  EXPECT_EQ(2u, cxx14::tuple_size<list_ic>::value);
  EXPECT_TRUE((cxx14::is_same<list_ic::head, int>::value));
  EXPECT_TRUE((cxx14::is_same<list_ic::tail, cxx14::typelist<char> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::typelist<int>, list_i>::value));
  (void)copy;
}

TEST(VariadicSpecialMembers, ConstructCarrierStateless)
{
  construct2 c;
  construct2 copy(c);
  construct2 assigned;
  assigned = copy;

  EXPECT_EQ(2, static_cast<int>(construct2::arity));
  EXPECT_EQ(2, static_cast<int>(copy.arity));
  EXPECT_TRUE((cxx14::is_same<construct2::value_type, vtest::Recorder>::value));
  EXPECT_TRUE((cxx14::is_same<construct2::typelist_type, list_ic>::value));
  EXPECT_TRUE((cxx14::is_same<construct2::param1, const int&>::value));
  EXPECT_TRUE((cxx14::is_same<construct2::param2, const char&>::value));
  EXPECT_TRUE((cxx14::is_same<construct2::lparam1, int&>::value));
  EXPECT_TRUE((cxx14::is_same<construct2::lparam2, char&>::value));

  vtest::Recorder *r = copy.apply(3, 'x');
  ASSERT_TRUE(r != 0);
  EXPECT_EQ(2, r->arity);
  EXPECT_EQ(3 + (int)'x' * 10, r->sum);
  delete r;

  vtest::Recorder storage;
  vtest::Recorder *placed = assigned.in_place(&storage, 4, 'y');
  EXPECT_TRUE(placed == &storage);
  EXPECT_EQ(2, placed->arity);
  EXPECT_EQ(4 + (int)'y' * 10, placed->sum);

  construct0 c0;
  construct0 c0_copy(c0);
  (void)c0_copy;
  construct1 c1;
  construct1 c1_copy(c1);
  (void)c1_copy;
  vtest::Recorder *r0 = c0.apply();
  ASSERT_TRUE(r0 != 0);
  EXPECT_EQ(0, r0->arity);
  delete r0;
  vtest::Recorder *r1 = c1.apply(9);
  ASSERT_TRUE(r1 != 0);
  EXPECT_EQ(1, r1->arity);
  EXPECT_EQ(9, r1->sum);
  delete r1;
  (void)sizeof(construct_ir);
}

TEST(VariadicSpecialMembers, ConstructLvalueFamilyPublicInterface)
{
  int value = 1;
  vtest::RefTarget *ref = construct_ref::apply(value);
  ASSERT_TRUE(ref != 0);
  EXPECT_TRUE(ref->pointer == &value);
  EXPECT_EQ(2, value);
  delete ref;

  int in_place_value = 5;
  union Storage
  {
    void *align;
    char bytes[sizeof(vtest::RefTarget)];
  } storage;
  vtest::RefTarget *placed =
      construct_ref::in_place(&storage, in_place_value);
  ASSERT_TRUE(placed != 0);
  EXPECT_TRUE(placed == reinterpret_cast<vtest::RefTarget *>(&storage));
  EXPECT_EQ(6, in_place_value);
  placed->~RefTarget();
}

TEST(VariadicSpecialMembers, CvQueryCarriers)
{
  typedef cxx14::tuple_size<const list_ic> size_c;
  typedef cxx14::tuple_size<volatile list_ic> size_v;
  typedef cxx14::tuple_size<const volatile list_ic> size_cv;
  typedef cxx14::contains<const list_ic, char> contains_c;
  typedef cxx14::index_of<const list_ic, char> index_c;

  EXPECT_TRUE((cxx14::is_trivially_copyable<size_c>::value));
  EXPECT_TRUE((cxx14::is_trivially_copyable<size_v>::value));
  EXPECT_TRUE((cxx14::is_trivially_copyable<size_cv>::value));
  EXPECT_TRUE((cxx14::is_trivially_copyable<contains_c>::value));
  EXPECT_TRUE((cxx14::is_trivially_copyable<index_c>::value));
  EXPECT_TRUE((cxx14::is_empty<size_c>::value));
  EXPECT_TRUE((cxx14::is_empty<index_c>::value));

  EXPECT_EQ(2u, size_c::value);
  EXPECT_EQ(2u, size_v::value);
  EXPECT_EQ(2u, size_cv::value);
  EXPECT_TRUE(contains_c::value);
  EXPECT_EQ(1u, index_c::value);

  size_c s;
  size_c s2(s);
  s2 = s;
  (void)s2;
}

TEST(VariadicSpecialMembers, IndexNposOdrUse)
{
  const std::size_t &npos_ref = index_char::npos;
  EXPECT_EQ(2u, npos_ref);
  const std::size_t *npos_addr = &index_char::npos;
  EXPECT_TRUE(npos_addr == &npos_ref);

  const std::size_t &size_ref = size_ic::value;
  EXPECT_EQ(2u, size_ref);

  enum { empty_size = cxx14::tuple_size<cxx14::null_type>::value };
  char bound[empty_size + 1];
  EXPECT_EQ(1u, sizeof(bound));
  EXPECT_TRUE(cxx14::tuple_size<cxx14::null_type>::value == 0u);
}
