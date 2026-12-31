// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/variadic/variadic.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include "unit/variadic/support_variadic_types.hpp"

namespace
{

typedef cxx14::typelist<int> list_i;
typedef cxx14::typelist<int, cxx14::typelist<char> > list_ic;
typedef cxx14::typelist<int, cxx14::typelist<char, cxx14::typelist<double> > >
  list_icd;

}

TEST(VariadicTypelist, BasicStructure)
{
  EXPECT_TRUE((cxx14::is_same<list_i, cxx14::typelist<int, cxx14::null_type> >::value));
  EXPECT_TRUE((cxx14::is_same<list_i::head, int>::value));
  EXPECT_TRUE((cxx14::is_same<list_i::tail, cxx14::null_type>::value));

  EXPECT_TRUE((cxx14::is_same<list_ic::head, int>::value));
  EXPECT_TRUE((cxx14::is_same<list_ic::tail, cxx14::typelist<char> >::value));
  EXPECT_TRUE((cxx14::is_same<list_icd::tail::tail, cxx14::typelist<double> >::value));

  EXPECT_TRUE((cxx14::is_same<cxx14::null_type, cxx14::null_type>::value));
  EXPECT_FALSE((cxx14::is_same<cxx14::null_type, list_i>::value));
}

TEST(VariadicTypelist, TupleSize)
{
  EXPECT_EQ(0u, vtest::meta_value(cxx14::tuple_size<cxx14::null_type>::value));
  EXPECT_EQ(1u, vtest::meta_value(cxx14::tuple_size<list_i>::value));
  EXPECT_EQ(2u, vtest::meta_value(cxx14::tuple_size<list_ic>::value));
  EXPECT_EQ(3u, vtest::meta_value(cxx14::tuple_size<list_icd>::value));
  EXPECT_EQ(8u, vtest::meta_value(cxx14::tuple_size<vtest::list8>::value));
  EXPECT_EQ(16u, vtest::meta_value(cxx14::tuple_size<vtest::list16>::value));

  EXPECT_EQ(0u, vtest::meta_value(cxx14::tuple_size<const cxx14::null_type>::value));
  EXPECT_EQ(3u, vtest::meta_value(cxx14::tuple_size<const list_icd>::value));
  EXPECT_EQ(3u, vtest::meta_value(cxx14::tuple_size<volatile list_icd>::value));
  EXPECT_EQ(3u, vtest::meta_value(cxx14::tuple_size<const volatile list_icd>::value));
}

TEST(VariadicTypelist, TupleElement)
{
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<0, list_icd>::type, int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<1, list_icd>::type, char>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<2, list_icd>::type, double>::value));

  typedef cxx14::typelist<int, cxx14::typelist<const double,
                                               cxx14::typelist<volatile char> > >
    cv_list;
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<0, const cv_list>::type,
                              const int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<1, const cv_list>::type,
                              const double>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<2, const cv_list>::type,
                              const volatile char>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<0, volatile cv_list>::type,
                              volatile int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<1, volatile cv_list>::type,
                              const volatile double>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<2, volatile cv_list>::type,
                              volatile char>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<0, const volatile cv_list>::type,
                              const volatile int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<2, const volatile cv_list>::type,
                              const volatile char>::value));
}

TEST(VariadicTypelist, Contains)
{
  EXPECT_FALSE(vtest::meta_bool(cxx14::contains<cxx14::null_type, int>::value));
  EXPECT_TRUE(vtest::meta_bool(cxx14::contains<list_ic, int>::value));
  EXPECT_TRUE(vtest::meta_bool(cxx14::contains<list_ic, char>::value));
  EXPECT_FALSE(vtest::meta_bool(cxx14::contains<list_ic, double>::value));

  EXPECT_FALSE(vtest::meta_bool(cxx14::contains<cxx14::typelist<int>, const int>::value));
  EXPECT_FALSE(vtest::meta_bool(cxx14::contains<cxx14::typelist<const int>, int>::value));

  typedef cxx14::typelist<int, cxx14::typelist<char, cxx14::typelist<int> > > dup;
  EXPECT_TRUE(vtest::meta_bool(cxx14::contains<dup, int>::value));

  EXPECT_TRUE(vtest::meta_bool(cxx14::contains<const list_ic, char>::value));
  EXPECT_FALSE(vtest::meta_bool(cxx14::contains<volatile list_ic, double>::value));
  EXPECT_TRUE(vtest::meta_bool(cxx14::contains<const volatile list_ic, int>::value));
  EXPECT_FALSE(vtest::meta_bool(cxx14::contains<const volatile list_ic, double>::value));
}

TEST(VariadicTypelist, IndexOf)
{
  typedef cxx14::typelist<char, cxx14::typelist<int, cxx14::typelist<char> > >
    repeated;

  EXPECT_EQ(0u, vtest::meta_value((cxx14::index_of<cxx14::null_type, int>::value)));
  EXPECT_EQ(0u, vtest::meta_value((cxx14::index_of<repeated, char>::value)));
  EXPECT_EQ(1u, vtest::meta_value((cxx14::index_of<repeated, int>::value)));
  EXPECT_EQ(3u, vtest::meta_value(cxx14::index_of<repeated, double>::value));

  EXPECT_EQ(0u, vtest::meta_value((cxx14::index_of<cxx14::null_type, int>::npos)));
  EXPECT_EQ(3u, vtest::meta_value((cxx14::index_of<repeated, char>::npos)));
  EXPECT_EQ(3u, vtest::meta_value((cxx14::index_of<repeated, int>::npos)));
  EXPECT_EQ(3u, vtest::meta_value((cxx14::index_of<repeated, double>::npos)));

  EXPECT_EQ(0u, vtest::meta_value((cxx14::index_of<const repeated, char>::value)));
  EXPECT_EQ(1u, vtest::meta_value((cxx14::index_of<volatile repeated, int>::value)));
  EXPECT_EQ(3u, vtest::meta_value((cxx14::index_of<const volatile repeated, double>::value)));
  EXPECT_EQ(3u, vtest::meta_value((cxx14::index_of<const volatile repeated, char>::npos)));
}

TEST(VariadicTypelist, Transforms)
{
  typedef cxx14::push_front<cxx14::null_type, int>::type front_empty;
  typedef cxx14::push_back<cxx14::null_type, int>::type back_empty;
  EXPECT_TRUE((cxx14::is_same<front_empty, cxx14::typelist<int> >::value));
  EXPECT_TRUE((cxx14::is_same<back_empty, cxx14::typelist<int> >::value));

  typedef cxx14::push_front<list_icd, long>::type front3;
  EXPECT_EQ(4u, vtest::meta_value(cxx14::tuple_size<front3>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<0, front3>::type, long>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<1, front3>::type, int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<2, front3>::type, char>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<3, front3>::type, double>::value));

  typedef cxx14::push_back<list_icd, long>::type back3;
  EXPECT_EQ(4u, vtest::meta_value(cxx14::tuple_size<back3>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<0, back3>::type, int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<1, back3>::type, char>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<2, back3>::type, double>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<3, back3>::type, long>::value));

  typedef cxx14::concat<cxx14::null_type, cxx14::null_type>::type concat00;
  EXPECT_TRUE((cxx14::is_same<concat00, cxx14::null_type>::value));
  typedef cxx14::concat<cxx14::null_type, list_icd>::type concat03;
  EXPECT_TRUE((cxx14::is_same<concat03, list_icd>::value));
  typedef cxx14::concat<list_icd, cxx14::null_type>::type concat30;
  EXPECT_TRUE((cxx14::is_same<concat30, list_icd>::value));

  typedef cxx14::concat<list_ic, list_icd>::type concat23;
  EXPECT_EQ(5u, vtest::meta_value(cxx14::tuple_size<concat23>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<0, concat23>::type, int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<1, concat23>::type, char>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<2, concat23>::type, int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<3, concat23>::type, char>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<4, concat23>::type, double>::value));

  typedef cxx14::concat<vtest::list8, vtest::list8>::type concat88;
  EXPECT_EQ(16u, vtest::meta_value(cxx14::tuple_size<concat88>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<0, concat88>::type,
                              vtest::numbered<0> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<7, concat88>::type,
                              vtest::numbered<7> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<8, concat88>::type,
                              vtest::numbered<0> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<15, concat88>::type,
                              vtest::numbered<7> >::value));

  typedef cxx14::push_front<concat88, long>::type front16;
  EXPECT_EQ(17u, vtest::meta_value(cxx14::tuple_size<front16>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<0, front16>::type, long>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<1, front16>::type,
                              vtest::numbered<0> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<16, front16>::type,
                              vtest::numbered<7> >::value));
}

TEST(VariadicTypelistTransforms, PublicTransformsWithoutReverse)
{
  typedef cxx14::push_front<cxx14::null_type, int>::type reversed1;
  typedef cxx14::push_front<reversed1, char>::type reversed2;
  typedef cxx14::push_front<reversed2, double>::type reversed3;

  EXPECT_EQ(3u, vtest::meta_value(cxx14::tuple_size<reversed3>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<0, reversed3>::type, double>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<1, reversed3>::type, char>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<2, reversed3>::type, int>::value));

  typedef cxx14::push_back<reversed3, long>::type appended;
  typedef cxx14::concat<reversed3, appended>::type doubled;
  EXPECT_EQ(7u, vtest::meta_value(cxx14::tuple_size<doubled>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<3, doubled>::type, double>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<6, doubled>::type, long>::value));
}
