// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/variadic/variadic.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include "unit/variadic/support_variadic_targets.hpp"
#include "unit/variadic/support_variadic_types.hpp"

namespace
{

typedef cxx14::null_type L0;
typedef cxx14::typelist<int> L1;
typedef cxx14::typelist<int, L1> L2;
typedef cxx14::typelist<int, L2> L3;
typedef cxx14::typelist<int, L3> L4;
typedef cxx14::typelist<int, L4> L5;
typedef cxx14::typelist<int, L5> L6;
typedef cxx14::typelist<int, L6> L7;
typedef cxx14::typelist<int, L7> L8;

typedef cxx14::typelist<char> mixed4_char;
typedef cxx14::typelist<const char*, mixed4_char> mixed4_text;
typedef cxx14::typelist<double, mixed4_text> mixed4_double;
typedef cxx14::typelist<int, mixed4_double> mixed4;

}

TEST(VariadicConstruct, MetaTypes)
{
  EXPECT_EQ(0, (static_cast<int>(
                    cxx14::variadic::construct<vtest::Recorder, L0>::arity)));
  EXPECT_EQ(1, (static_cast<int>(
                    cxx14::variadic::construct<vtest::Recorder, L1>::arity)));
  EXPECT_EQ(2, (static_cast<int>(
                    cxx14::variadic::construct<vtest::Recorder, L2>::arity)));
  EXPECT_EQ(3, (static_cast<int>(
                    cxx14::variadic::construct<vtest::Recorder, L3>::arity)));
  EXPECT_EQ(4, (static_cast<int>(
                    cxx14::variadic::construct<vtest::Recorder, L4>::arity)));
  EXPECT_EQ(5, (static_cast<int>(
                    cxx14::variadic::construct<vtest::Recorder, L5>::arity)));
  EXPECT_EQ(6, (static_cast<int>(
                    cxx14::variadic::construct<vtest::Recorder, L6>::arity)));
  EXPECT_EQ(7, (static_cast<int>(
                    cxx14::variadic::construct<vtest::Recorder, L7>::arity)));
  EXPECT_EQ(8, (static_cast<int>(
                    cxx14::variadic::construct<vtest::Recorder, L8>::arity)));

  EXPECT_TRUE((cxx14::is_same<cxx14::variadic::construct<vtest::Recorder, L3>::value_type,
                              vtest::Recorder>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::variadic::construct<vtest::Recorder, L3>::typelist_type,
                              L3>::value));

  typedef cxx14::typelist<unsigned, cxx14::typelist<short> > ints2;
  typedef cxx14::variadic::construct<vtest::Recorder, ints2> c_ints2;
  EXPECT_TRUE((cxx14::is_same<c_ints2::param1, const unsigned&>::value));
  EXPECT_TRUE((cxx14::is_same<c_ints2::param2, const short&>::value));

  typedef cxx14::typelist<double, cxx14::typelist<char> > mixed_tail;
  typedef cxx14::typelist<int, mixed_tail> mixed3;
  typedef cxx14::variadic::construct<vtest::Recorder, mixed3> c_mixed3;
  EXPECT_TRUE((cxx14::is_same<c_mixed3::param1, const int&>::value));
  EXPECT_TRUE((cxx14::is_same<c_mixed3::param2, const double&>::value));
  EXPECT_TRUE((cxx14::is_same<c_mixed3::param3, const char&>::value));

  typedef cxx14::variadic::construct<vtest::Recorder, L8> c8;
  EXPECT_TRUE((cxx14::is_same<c8::param1, const int&>::value));
  EXPECT_TRUE((cxx14::is_same<c8::param2, const int&>::value));
  EXPECT_TRUE((cxx14::is_same<c8::param3, const int&>::value));
  EXPECT_TRUE((cxx14::is_same<c8::param4, const int&>::value));
  EXPECT_TRUE((cxx14::is_same<c8::param5, const int&>::value));
  EXPECT_TRUE((cxx14::is_same<c8::param6, const int&>::value));
  EXPECT_TRUE((cxx14::is_same<c8::param7, const int&>::value));
  EXPECT_TRUE((cxx14::is_same<c8::param8, const int&>::value));

  typedef cxx14::variadic::construct<vtest::RefTarget, cxx14::typelist<int&> > c_ref;
  EXPECT_TRUE((cxx14::is_same<c_ref::param1, int&>::value));
}

TEST(VariadicConstruct, ArityMatrixApply)
{
  vtest::Recorder* p0 = cxx14::variadic::construct<vtest::Recorder, L0>::apply();
  vtest::Recorder* p0b = cxx14::variadic::construct<vtest::Recorder, L0>::apply();
  EXPECT_TRUE(p0 != 0);
  EXPECT_TRUE(p0b != 0);
  EXPECT_NE(p0, p0b);
  EXPECT_EQ(0, p0->arity);
  EXPECT_EQ(0, p0->sum);
  delete p0;
  delete p0b;

  vtest::Recorder* p1 = cxx14::variadic::construct<vtest::Recorder, L1>::apply(1);
  EXPECT_EQ(1, p1->arity);
  EXPECT_EQ(1, p1->sum);
  delete p1;

  vtest::Recorder* p2 = cxx14::variadic::construct<vtest::Recorder, L2>::apply(1, 2);
  EXPECT_EQ(2, p2->arity);
  EXPECT_EQ(21, p2->sum);
  delete p2;

  vtest::Recorder* p3 = cxx14::variadic::construct<vtest::Recorder, L3>::apply(1, 2, 3);
  EXPECT_EQ(3, p3->arity);
  EXPECT_EQ(321, p3->sum);
  delete p3;

  vtest::Recorder* p4 =
    cxx14::variadic::construct<vtest::Recorder, L4>::apply(1, 2, 3, 4);
  EXPECT_EQ(4, p4->arity);
  EXPECT_EQ(4321, p4->sum);
  delete p4;

  vtest::Recorder* p5 =
    cxx14::variadic::construct<vtest::Recorder, L5>::apply(1, 2, 3, 4, 5);
  EXPECT_EQ(5, p5->arity);
  EXPECT_EQ(54321, p5->sum);
  delete p5;

  vtest::Recorder* p6 =
    cxx14::variadic::construct<vtest::Recorder, L6>::apply(1, 2, 3, 4, 5, 6);
  EXPECT_EQ(6, p6->arity);
  EXPECT_EQ(654321, p6->sum);
  delete p6;

  vtest::Recorder* p7 =
    cxx14::variadic::construct<vtest::Recorder, L7>::apply(1, 2, 3, 4, 5, 6, 7);
  EXPECT_EQ(7, p7->arity);
  EXPECT_EQ(7654321, p7->sum);
  delete p7;

  vtest::Recorder* p8 =
    cxx14::variadic::construct<vtest::Recorder, L8>::apply(1, 2, 3, 4, 5, 6, 7, 8);
  EXPECT_EQ(8, p8->arity);
  EXPECT_EQ(87654321, p8->sum);
  delete p8;

  vtest::Mixed4* m =
    cxx14::variadic::construct<vtest::Mixed4, mixed4>::apply(7, 2.5, "abc", 'z');
  EXPECT_EQ(7, m->i);
  EXPECT_EQ(2.5, m->d);
  EXPECT_STREQ("abc", m->text);
  EXPECT_EQ('z', m->c);
  delete m;
}

TEST(VariadicConstruct, ArityMatrixInPlace)
{
  {
    vtest::storage<vtest::Recorder> s;
    vtest::Recorder* p = cxx14::variadic::construct<vtest::Recorder, L0>::in_place(s.address());
    EXPECT_EQ(s.address(), static_cast<void*>(p));
    EXPECT_EQ(0, p->arity);
    EXPECT_EQ(0, p->sum);
    p->~Recorder();
  }
  {
    vtest::storage<vtest::Recorder> s;
    vtest::Recorder* p =
      cxx14::variadic::construct<vtest::Recorder, L1>::in_place(s.address(), 1);
    EXPECT_EQ(s.address(), static_cast<void*>(p));
    EXPECT_EQ(1, p->arity);
    EXPECT_EQ(1, p->sum);
    p->~Recorder();
  }
  {
    vtest::storage<vtest::Recorder> s;
    vtest::Recorder* p =
      cxx14::variadic::construct<vtest::Recorder, L2>::in_place(s.address(), 1, 2);
    EXPECT_EQ(s.address(), static_cast<void*>(p));
    EXPECT_EQ(2, p->arity);
    EXPECT_EQ(21, p->sum);
    p->~Recorder();
  }
  {
    vtest::storage<vtest::Recorder> s;
    vtest::Recorder* p =
      cxx14::variadic::construct<vtest::Recorder, L3>::in_place(s.address(), 1, 2, 3);
    EXPECT_EQ(s.address(), static_cast<void*>(p));
    EXPECT_EQ(3, p->arity);
    EXPECT_EQ(321, p->sum);
    p->~Recorder();
  }
  {
    vtest::storage<vtest::Recorder> s;
    vtest::Recorder* p =
      cxx14::variadic::construct<vtest::Recorder, L4>::in_place(s.address(), 1, 2, 3,
                                                               4);
    EXPECT_EQ(s.address(), static_cast<void*>(p));
    EXPECT_EQ(4, p->arity);
    EXPECT_EQ(4321, p->sum);
    p->~Recorder();
  }
  {
    vtest::storage<vtest::Recorder> s;
    vtest::Recorder* p =
      cxx14::variadic::construct<vtest::Recorder, L5>::in_place(s.address(), 1, 2, 3,
                                                               4, 5);
    EXPECT_EQ(s.address(), static_cast<void*>(p));
    EXPECT_EQ(5, p->arity);
    EXPECT_EQ(54321, p->sum);
    p->~Recorder();
  }
  {
    vtest::storage<vtest::Recorder> s;
    vtest::Recorder* p =
      cxx14::variadic::construct<vtest::Recorder, L6>::in_place(s.address(), 1, 2, 3,
                                                               4, 5, 6);
    EXPECT_EQ(s.address(), static_cast<void*>(p));
    EXPECT_EQ(6, p->arity);
    EXPECT_EQ(654321, p->sum);
    p->~Recorder();
  }
  {
    vtest::storage<vtest::Recorder> s;
    vtest::Recorder* p =
      cxx14::variadic::construct<vtest::Recorder, L7>::in_place(s.address(), 1, 2, 3,
                                                               4, 5, 6, 7);
    EXPECT_EQ(s.address(), static_cast<void*>(p));
    EXPECT_EQ(7, p->arity);
    EXPECT_EQ(7654321, p->sum);
    p->~Recorder();
  }
  {
    vtest::storage<vtest::Recorder> s;
    vtest::Recorder* p =
      cxx14::variadic::construct<vtest::Recorder, L8>::in_place(s.address(), 1, 2, 3,
                                                               4, 5, 6, 7, 8);
    EXPECT_EQ(s.address(), static_cast<void*>(p));
    EXPECT_EQ(8, p->arity);
    EXPECT_EQ(87654321, p->sum);
    p->~Recorder();
  }

  {
    vtest::storage<vtest::Mixed4> s;
    vtest::Mixed4* m = cxx14::variadic::construct<vtest::Mixed4, mixed4>::in_place(
      s.address(), 7, 2.5, "abc", 'z');
    EXPECT_EQ(s.address(), static_cast<void*>(m));
    EXPECT_EQ(7, m->i);
    EXPECT_EQ(2.5, m->d);
    EXPECT_STREQ("abc", m->text);
    EXPECT_EQ('z', m->c);
    m->~Mixed4();
  }
}

TEST(VariadicConstruct, CtorExceptionPropagates)
{
  EXPECT_THROW((cxx14::variadic::construct<vtest::Thrower, L0>::apply()), int);

  vtest::storage<vtest::Thrower> s;
  EXPECT_THROW((cxx14::variadic::construct<vtest::Thrower, L0>::in_place(s.address())),
               int);
}

TEST(VariadicConstruct, ArityExceptionPropagates)
{
  EXPECT_THROW((cxx14::variadic::construct<vtest::Thrower, L1>::apply(1)), int);
  EXPECT_THROW((cxx14::variadic::construct<vtest::Thrower, L2>::apply(1, 2)), int);
  EXPECT_THROW((cxx14::variadic::construct<vtest::Thrower, L3>::apply(1, 2, 3)), int);
  EXPECT_THROW((cxx14::variadic::construct<vtest::Thrower, L4>::apply(1, 2, 3, 4)),
               int);
  EXPECT_THROW((cxx14::variadic::construct<vtest::Thrower, L5>::apply(1, 2, 3, 4, 5)),
               int);
  EXPECT_THROW(
    (cxx14::variadic::construct<vtest::Thrower, L6>::apply(1, 2, 3, 4, 5, 6)), int);
  EXPECT_THROW(
    (cxx14::variadic::construct<vtest::Thrower, L7>::apply(1, 2, 3, 4, 5, 6, 7)),
    int);
  EXPECT_THROW(
    (cxx14::variadic::construct<vtest::Thrower, L8>::apply(1, 2, 3, 4, 5, 6, 7, 8)),
    int);

  vtest::storage<vtest::Thrower> s;
  EXPECT_THROW((cxx14::variadic::construct<vtest::Thrower, L1>::in_place(s.address(), 1)),
               int);
  EXPECT_THROW((cxx14::variadic::construct<vtest::Thrower, L2>::in_place(s.address(), 1, 2)),
               int);
  EXPECT_THROW(
    (cxx14::variadic::construct<vtest::Thrower, L3>::in_place(s.address(), 1, 2, 3)),
    int);
  EXPECT_THROW(
    (cxx14::variadic::construct<vtest::Thrower, L4>::in_place(s.address(), 1, 2, 3, 4)),
    int);
  EXPECT_THROW(
    (cxx14::variadic::construct<vtest::Thrower, L5>::in_place(s.address(), 1, 2, 3, 4,
                                                              5)),
    int);
  EXPECT_THROW(
    (cxx14::variadic::construct<vtest::Thrower, L6>::in_place(s.address(), 1, 2, 3, 4,
                                                              5, 6)),
    int);
  EXPECT_THROW(
    (cxx14::variadic::construct<vtest::Thrower, L7>::in_place(s.address(), 1, 2, 3, 4,
                                                              5, 6, 7)),
    int);
  EXPECT_THROW(
    (cxx14::variadic::construct<vtest::Thrower, L8>::in_place(s.address(), 1, 2, 3, 4,
                                                              5, 6, 7, 8)),
    int);
}
