// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include "variadic_cxx14_link_shared.hpp"

#include <gtest/gtest.h>

#include <cstddef>

namespace
{

using variadic_odr::apply0_address_tu2;
using variadic_odr::apply1_lvalue_address_tu2;
using variadic_odr::apply2_address_tu2;
using variadic_odr::apply8_address_tu2;
using variadic_odr::apply_tag_address_tu2;
using variadic_odr::contains_char_address_tu2;
using variadic_odr::contains_cv_int_address_tu2;
using variadic_odr::contains_int_address_tu2;
using variadic_odr::eight;
using variadic_odr::in_place0_address_tu2;
using variadic_odr::in_place1_lvalue_address_tu2;
using variadic_odr::in_place2_address_tu2;
using variadic_odr::index_absent_npos_address_tu2;
using variadic_odr::index_char_address_tu2;
using variadic_odr::index_cv_char_address_tu2;
using variadic_odr::macro8;
using variadic_odr::payload;
using variadic_odr::payload_tag_list;
using variadic_odr::tag_consumer;
using variadic_odr::target;
using variadic_odr::tl1;
using variadic_odr::tl2;
using variadic_odr::tl_ctor2;
using variadic_odr::tuple_size_const_tl2_address_tu2;
using variadic_odr::tuple_size_cv_tl2_address_tu2;
using variadic_odr::tuple_size_tl2_address_tu2;
using variadic_odr::tuple_size_volatile_tl2_address_tu2;

static_assert(cxx14::tuple_size<cxx14::null_type>::value == 0,
              "tuple_size<null_type>::value must stay 0");

}

TEST(VariadicCxx14LinkOdr, TypelistQueriesAndTransformsAreOdrUsableAcrossTus)
{
  EXPECT_EQ(tuple_size_tl2_address_tu2(), (&cxx14::tuple_size<tl2>::value));
  EXPECT_EQ(tuple_size_const_tl2_address_tu2(), (&cxx14::tuple_size<const tl2>::value));
  EXPECT_EQ(tuple_size_volatile_tl2_address_tu2(), (&cxx14::tuple_size<volatile tl2>::value));
  EXPECT_EQ(tuple_size_cv_tl2_address_tu2(), (&cxx14::tuple_size<const volatile tl2>::value));
  EXPECT_EQ(contains_int_address_tu2(), (&cxx14::contains<tl2, int>::value));
  EXPECT_EQ(contains_char_address_tu2(), (&cxx14::contains<tl2, char>::value));
  EXPECT_EQ(contains_cv_int_address_tu2(), (&cxx14::contains<const tl2, int>::value));
  EXPECT_EQ(index_char_address_tu2(), (&cxx14::index_of<tl2, char>::value));
  EXPECT_EQ(index_cv_char_address_tu2(), (&cxx14::index_of<const tl2, char>::value));
  EXPECT_EQ(index_absent_npos_address_tu2(), (&cxx14::index_of<tl2, long>::npos));

  EXPECT_EQ(2u, (cxx14::tuple_size<tl2>::value));
  EXPECT_EQ(1u, (cxx14::tuple_size<tl1>::value));
  EXPECT_EQ(0u, +cxx14::tuple_size<cxx14::null_type>::value);
  EXPECT_EQ(cxx14::tuple_size<tl2>::value, (cxx14::tuple_size<const tl2>::value));
  EXPECT_EQ(cxx14::tuple_size<tl2>::value, (cxx14::tuple_size<volatile tl2>::value));
  EXPECT_EQ(cxx14::tuple_size<tl2>::value, (cxx14::tuple_size<const volatile tl2>::value));

  EXPECT_TRUE((cxx14::contains<tl2, int>::value));
  EXPECT_TRUE((cxx14::contains<tl2, char>::value));
  EXPECT_FALSE((cxx14::contains<tl2, long>::value));
  EXPECT_TRUE((cxx14::contains<const tl2, int>::value));
  EXPECT_FALSE((cxx14::contains<const tl2, long>::value));

  EXPECT_EQ(1u, (cxx14::index_of<tl2, char>::value));
  EXPECT_EQ(2u, (cxx14::index_of<tl2, long>::value));
  EXPECT_EQ(2u, (cxx14::index_of<tl2, long>::npos));
  EXPECT_EQ(1u, (cxx14::index_of<const tl2, char>::value));

  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<0, tl2>::type,
                              int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<1, tl2>::type,
                              char>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<0, const tl2>::type,
                              const int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<1, volatile tl2>::type,
                              volatile char>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<1,
                                                 const volatile tl2>::type,
                              const volatile char>::value));

  EXPECT_TRUE((cxx14::is_same<cxx14::push_front<tl2, long>::type,
                              cxx14::typelist<long, tl2> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::push_back<tl1, char>::type,
                              tl2>::value));
  EXPECT_EQ(3u, (cxx14::tuple_size<cxx14::concat<tl1, tl2>::type>::value));
  EXPECT_EQ(0u, (+cxx14::tuple_size<cxx14::concat<cxx14::null_type,
                                            cxx14::null_type>::type>::value));
}

TEST(VariadicCxx14LinkOdr, ConstructEntryPointsAreOdrUsableAcrossTus)
{
  typedef target* (*apply0_sig)();
  typedef target* (*in_place0_sig)(void*);
  typedef target* (*apply2_sig)(const int&, const char* const&);
  typedef target* (*in_place2_sig)(void*, const int&, const char* const&);
  typedef target* (*apply1_lvalue_sig)(int&);
  typedef target* (*in_place1_lvalue_sig)(void*, int&);
  typedef eight* (*apply8_sig)(const int&, const int&, const int&, const int&,
                               const int&, const int&, const int&, const int&);

  apply0_sig p_apply0 =
    &cxx14::variadic::construct<target, cxx14::null_type>::apply;
  in_place0_sig p_in_place0 =
    &cxx14::variadic::construct<target, cxx14::null_type>::in_place;
  apply2_sig p_apply2 =
    &cxx14::variadic::construct<target, tl_ctor2>::apply;
  in_place2_sig p_in_place2 =
    &cxx14::variadic::construct<target, tl_ctor2>::in_place;
  apply1_lvalue_sig p_apply1_lvalue =
    &cxx14::variadic::construct<target, tl1>::apply;
  in_place1_lvalue_sig p_in_place1_lvalue =
    &cxx14::variadic::construct<target, tl1>::in_place;
  apply8_sig p_apply8 =
    &cxx14::variadic::construct<eight, macro8>::apply;

  EXPECT_EQ(apply0_address_tu2(), p_apply0);
  EXPECT_EQ(in_place0_address_tu2(), p_in_place0);
  EXPECT_EQ(apply2_address_tu2(), p_apply2);
  EXPECT_EQ(in_place2_address_tu2(), p_in_place2);
  EXPECT_EQ(apply1_lvalue_address_tu2(), p_apply1_lvalue);
  EXPECT_EQ(in_place1_lvalue_address_tu2(), p_in_place1_lvalue);
  EXPECT_EQ(apply8_address_tu2(), p_apply8);

  target* zero = apply0_address_tu2()();
  ASSERT_TRUE((zero != 0));
  EXPECT_EQ(0, zero->a);
  EXPECT_EQ(0, zero->b);
  delete zero;

  target* two = apply2_address_tu2()(7, "x");
  ASSERT_TRUE((two != 0));
  EXPECT_EQ(7, two->a);
  ASSERT_TRUE((two->b != 0));
  EXPECT_EQ('x', two->b[0]);
  delete two;

  int lvalue = 5;
  target* lv = apply1_lvalue_address_tu2()(lvalue);
  ASSERT_TRUE((lv != 0));
  EXPECT_EQ(5, lv->a);
  delete lv;

  eight* eight_obj = apply8_address_tu2()(1, 2, 3, 4, 5, 6, 7, 8);
  ASSERT_TRUE((eight_obj != 0));
  EXPECT_EQ(36, eight_obj->sum);
  delete eight_obj;

  alignas(target) unsigned char storage[sizeof(target)];
  target* placed = in_place2_address_tu2()(storage, 9, "y");
  ASSERT_TRUE((placed != 0));
  EXPECT_EQ(reinterpret_cast<void*>(storage), (reinterpret_cast<void*>(placed)));
  EXPECT_EQ(9, placed->a);
  ASSERT_TRUE((placed->b != 0));
  EXPECT_EQ('y', placed->b[0]);
  placed->~target();

  alignas(target) unsigned char storage1[sizeof(target)];
  int slot = 4;
  target* placed1 = in_place1_lvalue_address_tu2()(storage1, slot);
  ASSERT_TRUE((placed1 != 0));
  EXPECT_EQ(4, placed1->a);
  placed1->~target();
}

TEST(VariadicCxx14LinkOdr, TagForwardingComposesAcrossTusAndUsesForwardDeclaration)
{
  typedef tag_consumer* (*apply_tag_sig)(const cxx14::tag<payload>&);
  apply_tag_sig p_apply_tag =
    &cxx14::variadic::construct<tag_consumer, payload_tag_list>::apply;
  EXPECT_EQ(apply_tag_address_tu2(), p_apply_tag);

  payload p;
  p.value = 11;
  tag_consumer* consumer = apply_tag_address_tu2()(cxx14::move(p));
  ASSERT_TRUE((consumer != 0));
  EXPECT_EQ(&p, consumer->pointer);
  EXPECT_EQ(11, p.value);
  EXPECT_TRUE((p.moved));
  delete consumer;
}

TEST(VariadicCxx14LinkOdr, DefaultedTailAndMacroExpansionsAgreeAcrossTus)
{
  EXPECT_TRUE((cxx14::is_same<cxx14::typelist<int>,
                              cxx14::typelist<int, cxx14::null_type> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::typelist<char>,
                              cxx14::typelist<char, cxx14::null_type> >::value));

  typedef CXX14_TYPELIST_1(int) m1;
  typedef CXX14_TYPELIST_3(int, char, long) m3;
  EXPECT_EQ(1u, (cxx14::tuple_size<m1>::value));
  EXPECT_EQ(3u, (cxx14::tuple_size<m3>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<0, m1>::type,
                              int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<2, m3>::type,
                              long>::value));

  typedef CXX14_TYPELIST(int, char, long) unified3;
  EXPECT_TRUE((cxx14::is_same<unified3, m3>::value));
  EXPECT_EQ(3u, (cxx14::tuple_size<unified3>::value));

  EXPECT_EQ(1, CXX14_PP_NARG(a));
  EXPECT_EQ(3, CXX14_PP_NARG(a, b, c));
  EXPECT_EQ(8, CXX14_PP_NARG(a, b, c, d, e, f, g, h));
  EXPECT_EQ(16, CXX14_PP_NARG(a1, a2, a3, a4, a5, a6, a7, a8,
                              a9, a10, a11, a12, a13, a14, a15, a16));
}

TEST(VariadicCxx14LinkOdr, NullTypeTupleSizeIsValueOnlyBoundary)
{
  EXPECT_EQ(0u, +cxx14::tuple_size<cxx14::null_type>::value);
  EXPECT_FALSE((cxx14::contains<cxx14::null_type, int>::value));
  EXPECT_EQ(0u, (cxx14::index_of<cxx14::null_type, int>::value));
  EXPECT_EQ(0u, (cxx14::index_of<cxx14::null_type, int>::npos));
  EXPECT_EQ(1u, (cxx14::tuple_size<
                  cxx14::push_front<cxx14::null_type, int>::type>::value));
  EXPECT_EQ(0u, (+cxx14::tuple_size<
                  cxx14::concat<cxx14::null_type, cxx14::null_type>::type>::value));
}
