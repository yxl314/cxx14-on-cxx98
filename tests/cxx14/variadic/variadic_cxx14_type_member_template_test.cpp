// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include "variadic_cxx14_type_member_template_shared.hpp"

#include <cxx14/variadic/variadic.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <tuple>
#include <type_traits>
#include <utility>

extern template struct cxx14::tuple_size<variadic_type_member::tl4>;
extern template struct cxx14::tuple_size<const variadic_type_member::tl4>;
extern template struct cxx14::tuple_size<volatile variadic_type_member::tl4>;
extern template struct cxx14::tuple_size<const volatile variadic_type_member::tl4>;
extern template struct cxx14::tuple_size<variadic_type_member::tl8>;

extern template struct cxx14::contains<variadic_type_member::tl4, int>;
extern template struct cxx14::contains<variadic_type_member::tl4, long>;
extern template struct cxx14::contains<const variadic_type_member::tl4, char>;

extern template struct cxx14::index_of<variadic_type_member::tl4, double>;
extern template struct cxx14::index_of<variadic_type_member::tl4, long>;
extern template struct cxx14::index_of<const variadic_type_member::tl4, double>;
extern template struct cxx14::index_of<variadic_type_member::dup_tl3, int>;

extern template struct cxx14::variadic::construct<
  variadic_type_member::target4, variadic_type_member::tl4>;

namespace {

using variadic_type_member::construct_apply4_sig;
using variadic_type_member::construct_in_place4_sig;
using variadic_type_member::dup_tl3;
using variadic_type_member::target4;
using variadic_type_member::tl0;
using variadic_type_member::tl1;
using variadic_type_member::tl2;
using variadic_type_member::tl4;
using variadic_type_member::tl8;

typedef std::tuple<int, char, double, short> std_tuple4;
typedef std::tuple<int, char, double, short, long, float, unsigned, bool> std_tuple8;
typedef cxx14::typelist<int,
                        cxx14::typelist<int,
                                         cxx14::typelist<int, cxx14::null_type> > > tl3;
typedef cxx14::typelist<int,
                        cxx14::typelist<int,
                                         cxx14::typelist<int,
                                                         cxx14::typelist<int,
                                                                         cxx14::null_type> > > > tl4i;
typedef cxx14::typelist<int,
                        cxx14::typelist<int,
                                         cxx14::typelist<int,
                                                         cxx14::typelist<int,
                                                                         cxx14::typelist<int,
                                                                                         cxx14::null_type> > > > > tl5i;
typedef cxx14::typelist<int,
                        cxx14::typelist<int,
                                         cxx14::typelist<int,
                                                         cxx14::typelist<int,
                                                                         cxx14::typelist<int,
                                                                                         cxx14::typelist<int,
                                                                                                         cxx14::null_type> > > > > > tl6i;
typedef cxx14::typelist<int,
                        cxx14::typelist<int,
                                         cxx14::typelist<int,
                                                         cxx14::typelist<int,
                                                                         cxx14::typelist<int,
                                                                                         cxx14::typelist<int,
                                                                                                         cxx14::typelist<int,
                                                                                                                         cxx14::null_type> > > > > > > tl7i;

typedef cxx14::typelist<const int,
                        cxx14::typelist<volatile char,
                                        cxx14::typelist<const volatile double,
                                                        cxx14::null_type> > > cvtl3;

struct target0
{
  target0() : value(7) {}
  int value;
};

struct target8
{
  template <typename A1, typename A2, typename A3, typename A4,
            typename A5, typename A6, typename A7, typename A8>
  target8(A1 a1, A2 a2, A3 a3, A4 a4, A5 a5, A6 a6, A7 a7, A8 a8)
    : sum(static_cast<int>(a1) + static_cast<int>(a2)
          + static_cast<int>(a3) + static_cast<int>(a4)
          + static_cast<int>(a5) + static_cast<int>(a6)
          + static_cast<int>(a7) + static_cast<int>(a8))
  {
  }
  int sum;
};

template <typename T>
struct has_value_type
{
  template <typename U>
  static char test(typename U::value_type*);
  template <typename U>
  static char (&test(...))[2];
  enum
  {
    value = sizeof(test<T>(0)) == 1
  };
};

template <typename T>
struct has_nested_type
{
  template <typename U>
  static char test(typename U::type*);
  template <typename U>
  static char (&test(...))[2];
  enum
  {
    value = sizeof(test<T>(0)) == 1
  };
};

template <typename T>
struct has_call_operator
{
  template <typename U>
  static auto test(int)
    -> decltype(std::declval<U>()(), std::true_type());
  template <typename U>
  static std::false_type test(...);
  static const bool value = decltype(test<T>(0))::value;
};

}

TEST(VariadicCxx14TypeMemberTemplate, TupleQueriesMatchStdTupleAnalogs)
{
typedef std::tuple<const int, volatile char, const volatile double> std_cvtl;
EXPECT_EQ(4u, (cxx14::index_of<tl4, long>::npos));
}

TEST(VariadicCxx14TypeMemberTemplate, CarrierTraitsAndStaticConstantTypes)
{
EXPECT_EQ(4, static_cast<int>(cxx14::variadic::construct<target4, tl4>::arity));
  EXPECT_EQ(0, static_cast<int>(cxx14::variadic::construct<target0, tl0>::arity));
}

TEST(VariadicCxx14TypeMemberTemplate, ConstructMemberTypedefsAndArities)
{
  typedef cxx14::variadic::construct<target0, tl0> c0;
typedef cxx14::variadic::construct<int, tl1> c1;
  typedef cxx14::variadic::construct<int, tl2> c2;
  typedef cxx14::variadic::construct<int, tl3> c3;
  typedef cxx14::variadic::construct<int, tl4i> c4;
  typedef cxx14::variadic::construct<int, tl5i> c5;
  typedef cxx14::variadic::construct<int, tl6i> c6;
  typedef cxx14::variadic::construct<int, tl7i> c7;
  typedef cxx14::variadic::construct<int, tl8> c8;

typedef cxx14::typelist<cxx14::tag<int>,
                          cxx14::typelist<int&,
                                          cxx14::typelist<int[3],
                                                          cxx14::typelist<int(double),
                                                                          cxx14::null_type> > > > kinds4;
  typedef cxx14::variadic::construct<target4, kinds4> ck;
typedef cxx14::typelist<volatile int,
                          cxx14::typelist<const int,
                                          cxx14::typelist<const volatile int,
                                                          cxx14::null_type> > > cv3;
  typedef cxx14::variadic::construct<target4, cv3> ccv;
target0* p0 = cxx14::variadic::construct<target0, tl0>::apply();
  EXPECT_EQ(7, p0->value);
  delete p0;
  {
    void* storage = ::operator new(sizeof(target0));
    target0* q0 = cxx14::variadic::construct<target0, tl0>::in_place(storage);
    EXPECT_EQ(storage, static_cast<void*>(q0));
    EXPECT_EQ(7, q0->value);
    q0->~target0();
    ::operator delete(storage);
  }
  int a1 = 1;
  char a2 = 2;
  double a3 = 3.0;
  short a4 = 4;
  long a5 = 5;
  float a6 = 6.0f;
  unsigned a7 = 7;
  bool a8 = true;
  target8* p8 = cxx14::variadic::construct<target8, tl8>::apply(
    a1, a2, a3, a4, a5, a6, a7, a8);
  EXPECT_EQ(29, p8->sum);
  delete p8;
  {
    void* storage = ::operator new(sizeof(target8));
    target8* q8 = cxx14::variadic::construct<target8, tl8>::in_place(
      storage, a1, a2, a3, a4, a5, a6, a7, a8);
    EXPECT_EQ(storage, static_cast<void*>(q8));
    EXPECT_EQ(29, q8->sum);
    q8->~target8();
    ::operator delete(storage);
  }
}

TEST(VariadicCxx14TypeMemberTemplate, ExplicitInstantiationSharesEntityAcrossTus)
{
EXPECT_EQ(variadic_type_member::index_double_npos_tl4_address_tu2(),
            (&cxx14::index_of<tl4, double>::npos));
  EXPECT_EQ(variadic_type_member::index_absent_npos_tl4_address_tu2(),
            (&cxx14::index_of<tl4, long>::npos));
EXPECT_EQ(variadic_type_member::index_int_dup_tl3_npos_address_tu2(),
            (&cxx14::index_of<dup_tl3, int>::npos));

  construct_apply4_sig apply4 =
    &cxx14::variadic::construct<target4, tl4>::apply;
  construct_in_place4_sig in_place4 =
    &cxx14::variadic::construct<target4, tl4>::in_place;
  EXPECT_EQ(variadic_type_member::construct_apply4_address_tu2(), apply4);
  EXPECT_EQ(variadic_type_member::construct_in_place4_address_tu2(), in_place4);

  target4* p = apply4(5, 'x', 2.5, 9);
  ASSERT_TRUE(p != 0);
  EXPECT_EQ(5, p->a_);
  EXPECT_EQ('x', p->b_);
  EXPECT_DOUBLE_EQ(2.5, p->c_);
  EXPECT_EQ(9, p->d_);
  delete p;
  {
    void* storage = ::operator new(sizeof(target4));
    target4* q = in_place4(storage, -1, 'y', 0.5, 3);
    EXPECT_EQ(storage, static_cast<void*>(q));
    EXPECT_EQ(-1, q->a_);
    EXPECT_EQ('y', q->b_);
    EXPECT_DOUBLE_EQ(0.5, q->c_);
    EXPECT_EQ(3, q->d_);
    q->~target4();
    ::operator delete(storage);
  }
}

TEST(VariadicCxx14TypeMemberTemplate, TupleSizeMemberSurfaceIsValueOnlyBoundary)
{
cxx14::tuple_size<tl4> agg = {};
  EXPECT_EQ(4u, +agg.value);
  cxx14::tuple_size<const tl4> cv_obj = cxx14::tuple_size<const tl4>();
  EXPECT_EQ(4u, +cv_obj.value);
}
