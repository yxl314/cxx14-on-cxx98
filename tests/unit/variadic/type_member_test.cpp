// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/variadic/variadic.hpp>

#include <new>

#include "unit/variadic/support_variadic_types.hpp"

namespace {

typedef cxx14::typelist<int, cxx14::null_type> tl1;
typedef cxx14::typelist<int,
                        cxx14::typelist<char,
                                         cxx14::typelist<double,
                                                         cxx14::typelist<short,
                                                                         cxx14::null_type> > > > tl4;
typedef cxx14::typelist<int,
                        cxx14::typelist<char,
                                         cxx14::typelist<double,
                                                         cxx14::typelist<short,
                                                                         cxx14::typelist<long,
                                                                                         cxx14::typelist<float,
                                                                                                         cxx14::typelist<unsigned,
                                                                                                                         cxx14::typelist<bool, cxx14::null_type> > > > > > > > tl8;
typedef cxx14::typelist<int,
                        cxx14::typelist<int,
                                         cxx14::typelist<char,
                                                         cxx14::null_type> > > dup_tl3;
typedef cxx14::typelist<const int,
                        cxx14::typelist<volatile char,
                                         cxx14::null_type> > cvtl2;

struct unit_target4
{
  unit_target4(int a, char b, double c, short d) : a_(a), b_(b), c_(c), d_(d) {}
  int a_;
  char b_;
  double c_;
  short d_;
};

struct unit_target8
{
  unit_target8(int a, char b, double c, short d, long e, float f, unsigned g, bool h)
    : sum(a + static_cast<int>(b) + static_cast<int>(c) + static_cast<int>(d)
          + static_cast<int>(e) + static_cast<int>(f) + static_cast<int>(g)
          + (h ? 1 : 0))
  {
  }
  int sum;
};

struct unit_target0
{
  unit_target0() : v(7) {}
  int v;
};

}

TEST(VariadicTypeMember, TypelistHeadTailAndTransforms)
{
  EXPECT_TRUE((cxx14::is_same<tl4::head, int>::value));
  EXPECT_TRUE((cxx14::is_same<tl4::tail,
                              cxx14::typelist<char,
                                              cxx14::typelist<double,
                                                              cxx14::typelist<short, cxx14::null_type> > > >::value));
  EXPECT_TRUE((cxx14::is_same<tl1::head, int>::value));
  EXPECT_TRUE((cxx14::is_same<tl1::tail, cxx14::null_type>::value));

  EXPECT_TRUE((cxx14::is_same<cxx14::push_front<cxx14::null_type, int>::type,
                              tl1>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::push_back<cxx14::null_type, int>::type,
                              tl1>::value));
  EXPECT_EQ(0u, vtest::meta_value(cxx14::tuple_size<cxx14::null_type>::value));

  typedef vtest::list8 eight;
  EXPECT_TRUE((cxx14::is_same<eight::head, vtest::numbered<0> >::value));
  typedef cxx14::push_back<eight, vtest::numbered<8> >::type nine;
  EXPECT_EQ(9u, vtest::meta_value(cxx14::tuple_size<nine>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<8, nine>::type,
                              vtest::numbered<8> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<7, nine>::type,
                              vtest::numbered<7> >::value));

  EXPECT_EQ(5u, vtest::meta_value(cxx14::tuple_size<cxx14::concat<tl4, tl1>::type>::value));
  EXPECT_EQ(8u, vtest::meta_value(cxx14::tuple_size<cxx14::concat<tl4, tl4>::type>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<4, cxx14::concat<tl4, tl1>::type>::type,
                              int>::value));
  typedef cxx14::push_front<tl4, long>::type front5;
  EXPECT_EQ(5u, vtest::meta_value(cxx14::tuple_size<front5>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<0, front5>::type, long>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<4, front5>::type, short>::value));
}

TEST(VariadicTypeMember, TupleQueriesPredicatesAndNpos)
{
  EXPECT_EQ(0u, vtest::meta_value(cxx14::tuple_size<cxx14::null_type>::value));
  EXPECT_EQ(1u, vtest::meta_value(cxx14::tuple_size<tl1>::value));
  EXPECT_EQ(4u, vtest::meta_value(cxx14::tuple_size<tl4>::value));
  EXPECT_EQ(8u, vtest::meta_value(cxx14::tuple_size<tl8>::value));
  EXPECT_EQ(4u, vtest::meta_value(cxx14::tuple_size<const tl4>::value));
  EXPECT_EQ(4u, vtest::meta_value(cxx14::tuple_size<volatile tl4>::value));
  EXPECT_EQ(4u, vtest::meta_value(cxx14::tuple_size<const volatile tl4>::value));

  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<0, tl4>::type, int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<1, tl4>::type, char>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<2, tl4>::type, double>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<3, tl4>::type, short>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<1, tl8>::type, char>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<7, tl8>::type, bool>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<0, const tl4>::type, const int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<1, const tl4>::type, const char>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<0, cvtl2>::type, const int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<1, const cvtl2>::type,
                              const volatile char>::value));

  EXPECT_EQ(0u, vtest::meta_value(cxx14::index_of<dup_tl3, int>::value));
  EXPECT_EQ(2u, vtest::meta_value(cxx14::index_of<dup_tl3, char>::value));
  EXPECT_EQ(3u, vtest::meta_value(cxx14::index_of<dup_tl3, int>::npos));
  EXPECT_EQ(3u, vtest::meta_value(cxx14::index_of<dup_tl3, double>::value));
  EXPECT_EQ(3u, vtest::meta_value(cxx14::index_of<dup_tl3, double>::npos));

  EXPECT_EQ(0u, vtest::meta_value(cxx14::index_of<tl4, int>::value));
  EXPECT_EQ(3u, vtest::meta_value(cxx14::index_of<tl4, short>::value));
  EXPECT_EQ(4u, vtest::meta_value(cxx14::index_of<tl4, long>::value));
  EXPECT_EQ(4u, vtest::meta_value(cxx14::index_of<tl4, long>::npos));
  EXPECT_EQ(4u, vtest::meta_value(cxx14::index_of<const tl4, double>::npos));
  EXPECT_EQ(2u, vtest::meta_value(cxx14::index_of<const tl4, double>::value));
  EXPECT_EQ(0u, vtest::meta_value(cxx14::index_of<cxx14::null_type, int>::value));
  EXPECT_EQ(0u, vtest::meta_value(cxx14::index_of<cxx14::null_type, int>::npos));

  EXPECT_TRUE(vtest::meta_bool(cxx14::contains<tl4, int>::value));
  EXPECT_TRUE(vtest::meta_bool(cxx14::contains<tl4, short>::value));
  EXPECT_FALSE(vtest::meta_bool(cxx14::contains<tl4, long>::value));
  EXPECT_TRUE(vtest::meta_bool(cxx14::contains<const tl4, char>::value));
  EXPECT_FALSE(vtest::meta_bool(cxx14::contains<volatile tl4, long>::value));
  EXPECT_FALSE(vtest::meta_bool(cxx14::contains<cxx14::null_type, int>::value));
  EXPECT_TRUE(vtest::meta_bool(cxx14::contains<dup_tl3, int>::value));

  EXPECT_TRUE((cxx14::is_base_of<cxx14::tuple_size<tl4>,
                                cxx14::tuple_size<const tl4> >::value));
  EXPECT_TRUE((cxx14::is_base_of<cxx14::tuple_size<tl4>,
                                cxx14::tuple_size<volatile tl4> >::value));
  EXPECT_TRUE((cxx14::is_base_of<cxx14::tuple_size<tl4>,
                                cxx14::tuple_size<const volatile tl4> >::value));
}

TEST(VariadicTypeMember, ConstructMemberTypedefsAndRuntime)
{
  typedef cxx14::variadic::construct<unit_target4, tl4> c4;
  typedef cxx14::variadic::construct<unit_target8, tl8> c8;
  typedef cxx14::variadic::construct<unit_target0, cxx14::null_type> c0;

  EXPECT_TRUE((cxx14::is_same<c4::value_type, unit_target4>::value));
  EXPECT_TRUE((cxx14::is_same<c4::typelist_type, tl4>::value));
  EXPECT_EQ(4, static_cast<int>(c4::arity));
  EXPECT_TRUE((cxx14::is_same<c8::value_type, unit_target8>::value));
  EXPECT_EQ(8, static_cast<int>(c8::arity));
  EXPECT_TRUE((cxx14::is_same<c0::value_type, unit_target0>::value));
  EXPECT_TRUE((cxx14::is_same<c0::typelist_type, cxx14::null_type>::value));
  EXPECT_EQ(0, static_cast<int>(c0::arity));

  EXPECT_TRUE((cxx14::is_same<c4::param1, const int&>::value));
  EXPECT_TRUE((cxx14::is_same<c4::param2, const char&>::value));
  EXPECT_TRUE((cxx14::is_same<c4::param3, const double&>::value));
  EXPECT_TRUE((cxx14::is_same<c4::param4, const short&>::value));
  EXPECT_TRUE((cxx14::is_same<c4::lparam1, int&>::value));
  EXPECT_TRUE((cxx14::is_same<c4::lparam2, char&>::value));
  EXPECT_TRUE((cxx14::is_same<c4::lparam3, double&>::value));
  EXPECT_TRUE((cxx14::is_same<c4::lparam4, short&>::value));
  EXPECT_TRUE((cxx14::is_same<c8::param8, const bool&>::value));
  EXPECT_TRUE((cxx14::is_same<c8::lparam8, bool&>::value));

  unit_target0* p0 = c0::apply();
  ASSERT_TRUE(p0 != 0);
  EXPECT_EQ(7, p0->v);
  delete p0;

  unit_target4* p4 = c4::apply(5, static_cast<char>('x'), 2.5, static_cast<short>(9));
  ASSERT_TRUE(p4 != 0);
  EXPECT_EQ(5, p4->a_);
  EXPECT_EQ('x', p4->b_);
  EXPECT_DOUBLE_EQ(2.5, p4->c_);
  EXPECT_EQ(9, p4->d_);
  delete p4;

  vtest::storage<unit_target4> s;
  unit_target4* q4 = c4::in_place(s.address(), -1, static_cast<char>('y'), 0.5,
                                  static_cast<short>(3));
  EXPECT_EQ(static_cast<void*>(s.address()), static_cast<void*>(q4));
  EXPECT_EQ(-1, q4->a_);
  EXPECT_EQ('y', q4->b_);
  EXPECT_DOUBLE_EQ(0.5, q4->c_);
  EXPECT_EQ(3, q4->d_);
  q4->~unit_target4();

  vtest::storage<unit_target8> s8;
  unit_target8* q8 = c8::in_place(s8.address(), 1, static_cast<char>(2), 3.0,
                                  static_cast<short>(4), 5L, 6.0f, 7u, true);
  ASSERT_TRUE(q8 != 0);
  EXPECT_EQ(29, q8->sum);
  q8->~unit_target8();
}
