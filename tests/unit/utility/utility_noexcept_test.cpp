// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/utility/utility.hpp>
#include <cxx14/type_traits/type_traits.hpp>

namespace
{

typedef cxx14::pair<int, long> P;
typedef cxx14::pair<int&, long&> RP;

struct ThrowingElement
{
  int value;

  ThrowingElement() : value(0) {}
  explicit ThrowingElement(int v) : value(v) {}
  ThrowingElement(const ThrowingElement& other) : value(other.value) {}
  ThrowingElement& operator=(const ThrowingElement& other)
  {
    value = other.value;
    return *this;
  }
};

}

TEST(UtilityNoexcept, GetIndexThrowSpec)
{
  int& (*p0)(P&) throw() = &cxx14::get<0>;
  long& (*p1)(P&) throw() = &cxx14::get<1>;
  int& (*q0)(RP&) throw() = &cxx14::get<0>;

  P p(1, 2L);
  int& first = p0(p);
  long& second = p1(p);
  EXPECT_EQ(&p.first, &first);
  EXPECT_EQ(&p.second, &second);
  first = 5;
  second = 6L;
  EXPECT_EQ(5, p.first);
  EXPECT_EQ(6L, p.second);

  int x = 1;
  long y = 2L;
  RP rp(x, y);
  int& r = q0(rp);
  EXPECT_EQ(&x, &r);
  r = 9;
  EXPECT_EQ(9, x);
}

TEST(UtilityNoexcept, GetConstThrowSpec)
{
  const int& (*p0)(const P&) throw() = &cxx14::get<0>;
  const long& (*p1)(const P&) throw() = &cxx14::get<1>;
  int& (*q0)(const RP&) throw() = &cxx14::get<0>;

  const P p(1, 2L);
  EXPECT_EQ(1, p0(p));
  EXPECT_EQ(2L, p1(p));
  EXPECT_EQ(&p.first, &p0(p));
  EXPECT_EQ(&p.second, &p1(p));

  int x = 1;
  long y = 2L;
  const RP rp(x, y);
  EXPECT_EQ(&x, &q0(rp));
}

TEST(UtilityNoexcept, GetTagThrowSpec)
{
  cxx14::tag<int> (*p0)(const cxx14::tag<P>&) throw() = &cxx14::get<0>;
  cxx14::tag<long> (*p1)(const cxx14::tag<P>&) throw() = &cxx14::get<1>;
  int& (*q0)(const cxx14::tag<RP>&) throw() = &cxx14::get<0>;

  P p(1, 2L);
  cxx14::tag<int> t0 = p0(cxx14::tag<P>(p));
  cxx14::tag<long> t1 = p1(cxx14::tag<P>(p));
  EXPECT_EQ(&p.first, &t0.get());
  EXPECT_EQ(&p.second, &t1.get());
  t0.get() = 7;
  EXPECT_EQ(7, p.first);

  int x = 1;
  long y = 2L;
  RP rp(x, y);
  int& r = q0(cxx14::tag<RP>(rp));
  EXPECT_EQ(&x, &r);
  r = 8;
  EXPECT_EQ(8, x);
}

TEST(UtilityNoexcept, GetByTypeThrowSpec)
{
  int& (*a0)(P&) throw() = &cxx14::get<int>;
  long& (*a1)(P&) throw() = &cxx14::get<long>;
  const int& (*b0)(const P&) throw() = &cxx14::get<int>;
  const long& (*b1)(const P&) throw() = &cxx14::get<long>;
  cxx14::tag<int> (*c0)(const cxx14::tag<P>&) throw() = &cxx14::get<int>;
  cxx14::tag<long> (*c1)(const cxx14::tag<P>&) throw() = &cxx14::get<long>;
  int& (*d0)(RP&) throw() = &cxx14::get<int&>;
  int& (*d1)(const cxx14::tag<RP>&) throw() = &cxx14::get<int&>;

  P p(1, 2L);
  const P cp(3, 4L);
  EXPECT_EQ(&p.first, &a0(p));
  EXPECT_EQ(&p.second, &a1(p));
  EXPECT_EQ(3, b0(cp));
  EXPECT_EQ(4L, b1(cp));
  cxx14::tag<int> t0 = c0(cxx14::tag<P>(p));
  cxx14::tag<long> t1 = c1(cxx14::tag<P>(p));
  EXPECT_EQ(&p.first, &t0.get());
  EXPECT_EQ(&p.second, &t1.get());

  int x = 1;
  long y = 2L;
  RP rp(x, y);
  int& r = d0(rp);
  EXPECT_EQ(&x, &r);
  int& r2 = d1(cxx14::tag<RP>(rp));
  EXPECT_EQ(&x, &r2);
  r2 = 11;
  EXPECT_EQ(11, x);
}

TEST(UtilityNoexcept, GetOnThrowingElementDoesNotTouchElement)
{
  typedef cxx14::pair<ThrowingElement, int> TP;
  TP p(ThrowingElement(1), 2);
  ThrowingElement& e0 = cxx14::get<0>(p);
  EXPECT_EQ(1, e0.value);
  const TP& cp = p;
  const ThrowingElement& ce0 = cxx14::get<0>(cp);
  EXPECT_EQ(&p.first, &ce0);
  ThrowingElement& te = cxx14::get<ThrowingElement>(p);
  EXPECT_EQ(&p.first, &te);
  cxx14::tag<ThrowingElement> tag0 =
    cxx14::get<0>(cxx14::tag<TP>(p));
  EXPECT_EQ(&p.first, &tag0.get());
}

TEST(UtilityNoexcept, PiecewiseConstructTypeNoexceptCtor)
{
  cxx14::piecewise_construct_t pc;
  (void)pc;
  EXPECT_FALSE((cxx14::is_nothrow_constructible<cxx14::piecewise_construct_t, int>::value));

  const cxx14::piecewise_construct_t& ref = cxx14::piecewise_construct;
  EXPECT_EQ(&cxx14::piecewise_construct, &ref);
}

TEST(UtilityNoexcept, PairSwapConditionalBoundaryStaysFalse)
{
  P a(1, 2L);
  P b(3, 4L);
  cxx14::swap(a, b);
  EXPECT_EQ(3, a.first);
  EXPECT_EQ(4L, a.second);
  EXPECT_EQ(1, b.first);
  EXPECT_EQ(2L, b.second);
}
