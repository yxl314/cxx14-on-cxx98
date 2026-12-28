// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/utility/utility.hpp>
#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/cstddef.hpp>

#include <string>

#include "unit/utility/support_utility.hpp"

namespace
{
typedef ::std::string host_string;
}

TEST(UtilityPair, TypesAndTupleInterface)
{
  EXPECT_TRUE((cxx14::is_same<cxx14::pair<int, host_string>::first_type,
                              int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::pair<int, host_string>::second_type,
                              host_string>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::pair<const int, char*>::first_type,
                              const int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::pair<const int, char*>::second_type,
                              char*>::value));

  const char c = 'c';
  cxx14::pair<const int, const char*> p(1, &c);
  EXPECT_EQ(1, p.first);
  EXPECT_EQ(&c, p.second);

  EXPECT_EQ(2u, (cxx14::tuple_size<cxx14::pair<int, host_string> >::value));
  EXPECT_TRUE((cxx14::is_same<
               cxx14::tuple_size<cxx14::pair<int, host_string> >::value_type,
               cxx14::size_t>::value));

  EXPECT_TRUE((cxx14::is_same<
               cxx14::tuple_element<0, cxx14::pair<int, host_string> >::type,
               int>::value));
  EXPECT_TRUE((cxx14::is_same<
               cxx14::tuple_element<1, cxx14::pair<int, host_string> >::type,
               host_string>::value));
  EXPECT_TRUE((cxx14::is_same<
               cxx14::tuple_element<0, cxx14::pair<int&, int> >::type,
               int&>::value));

  cxx14::pair<long, host_string> q(7, "seven");
  EXPECT_EQ(7, q.first);
  EXPECT_EQ("seven", q.second);
}

TEST(UtilityPair, Constructors)
{
  cxx14::pair<int, double> d;
  EXPECT_EQ(0, d.first);
  EXPECT_EQ(0.0, d.second);
  cxx14::pair<int, host_string> ds;
  EXPECT_EQ(0, ds.first);
  EXPECT_TRUE(ds.second.empty());

  int x = 1;
  cxx14::pair<int&, int> ref_pair(x, 2);
  EXPECT_EQ(&x, &ref_pair.first);
  EXPECT_EQ(2, ref_pair.second);
  ref_pair.first = 5;
  EXPECT_EQ(5, x);

  int y = 3;
  cxx14::pair<const int&, int> cref_pair(y, 4);
  EXPECT_EQ(&y, &cref_pair.first);
  EXPECT_EQ(3, cref_pair.first);
  EXPECT_EQ(4, cref_pair.second);

  cxx14::pair<host_string, int> a("alpha", 1);
  cxx14::pair<host_string, int> b(a);
  EXPECT_EQ("alpha", b.first);
  EXPECT_EQ(1, b.second);
  b.first = "beta";
  EXPECT_EQ("alpha", a.first);

  cxx14::pair<int&, int> r1(x, 6);
  cxx14::pair<int&, int> r2(r1);
  EXPECT_EQ(&x, &r2.first);
  EXPECT_EQ(6, r2.second);

  cxx14::pair<short, int> small(1, 2);
  cxx14::pair<long, double> widened = small;
  EXPECT_EQ(1, widened.first);
  EXPECT_EQ(2.0, widened.second);
  cxx14::pair<long, double> widened_direct(small);
  EXPECT_EQ(1, widened_direct.first);
  EXPECT_EQ(2.0, widened_direct.second);

  const cxx14::pair<int, int> plain(7, 8);
  cxx14::pair<utility_test::explicit_int, int> explicit_result(plain);
  EXPECT_EQ(7, explicit_result.first.value);
  EXPECT_EQ(8, explicit_result.second);
}

TEST(UtilityPair, TraitsConstraints)
{
  cxx14::pair<int, host_string> defaulted;
  defaulted = cxx14::pair<int, host_string>(5, "y");
  EXPECT_EQ(5, defaulted.first);
  EXPECT_EQ("y", defaulted.second);

  EXPECT_TRUE(static_cast<bool>(cxx14::is_convertible<
                                cxx14::pair<short, int>,
                                cxx14::pair<long, double> >::value));

  EXPECT_FALSE(static_cast<bool>(cxx14::is_convertible<
                                 cxx14::pair<int, int>,
                                 cxx14::pair<utility_test::explicit_int, int>
                                 >::value));

  EXPECT_FALSE((cxx14::is_constructible<
                cxx14::pair<int&, int>, const int&, int>::value));

}

TEST(UtilityPair, Assignment)
{
  cxx14::pair<int, host_string> a(1, "a");
  cxx14::pair<int, host_string> b(2, "b");
  cxx14::pair<int, host_string>& returned = (a = b);
  EXPECT_EQ(&a, &returned);
  EXPECT_EQ(2, a.first);
  EXPECT_EQ("b", a.second);
  b.second = "c";
  EXPECT_EQ("b", a.second);

  int x = 1;
  int y = 2;
  int u = 3;
  int v = 4;
  cxx14::pair<int&, int&> pa(x, y);
  cxx14::pair<int&, int&> pb(u, v);
  pa = pb;
  EXPECT_EQ(3, x);
  EXPECT_EQ(4, y);
  EXPECT_EQ(&x, &pa.first);
  EXPECT_EQ(&y, &pa.second);

  cxx14::pair<short, int> from(1, 2);
  cxx14::pair<long, double> to(0, 0.0);
  to = from;
  EXPECT_EQ(1, to.first);
  EXPECT_EQ(2.0, to.second);

  cxx14::pair<host_string, int> sa("x", 1);
  cxx14::pair<host_string, int> sb("y", 2);
  sb = sa;
  EXPECT_EQ("x", sb.first);
  EXPECT_EQ(1, sb.second);
}

TEST(UtilityPair, Swap)
{
  cxx14::pair<int, host_string> a(1, "a");
  cxx14::pair<int, host_string> b(2, "b");
  a.swap(b);
  EXPECT_EQ(2, a.first);
  EXPECT_EQ("b", a.second);
  EXPECT_EQ(1, b.first);
  EXPECT_EQ("a", b.second);

  cxx14::swap(a, b);
  EXPECT_EQ(1, a.first);
  EXPECT_EQ("a", a.second);
  EXPECT_EQ(2, b.first);
  EXPECT_EQ("b", b.second);

  swap(a, b);
  EXPECT_EQ(2, a.first);
  EXPECT_EQ(1, b.first);

  int x = 1;
  int y = 2;
  int u = 10;
  int v = 20;
  cxx14::pair<int&, int&> ra(x, y);
  cxx14::pair<int&, int&> rb(u, v);
  ra.swap(rb);
  EXPECT_EQ(10, x);
  EXPECT_EQ(20, y);
  EXPECT_EQ(1, u);
  EXPECT_EQ(2, v);
  EXPECT_EQ(&x, &ra.first);
  EXPECT_EQ(&y, &ra.second);
  EXPECT_EQ(&u, &rb.first);
  EXPECT_EQ(&v, &rb.second);

  int alias = 7;
  cxx14::pair<int&, int> aa(alias, 100);
  cxx14::pair<int&, int> bb(alias, 200);
  aa.swap(bb);
  EXPECT_EQ(7, alias);
  EXPECT_EQ(200, aa.second);
  EXPECT_EQ(100, bb.second);
  EXPECT_EQ(&alias, &aa.first);
  EXPECT_EQ(&alias, &bb.first);

  cxx14::pair<int, host_string> self(5, "self");
  self.swap(self);
  EXPECT_EQ(5, self.first);
  EXPECT_EQ("self", self.second);

  utility_test::counted_movable m1(1);
  utility_test::counted_movable m2(2);
  cxx14::tag<utility_test::counted_movable> tm1(m1);
  cxx14::tag<utility_test::counted_movable> tm2(m2);
  utility_test::reset_counts();
  cxx14::pair<utility_test::counted_movable, int> mp1(tm1, 10);
  cxx14::pair<utility_test::counted_movable, int> mp2(tm2, 20);
  utility_test::reset_counts();
  mp1.swap(mp2);
  EXPECT_EQ(2, mp1.first.value);
  EXPECT_EQ(1, mp2.first.value);
  EXPECT_EQ(0, utility_test::copy_ctor_count());
  EXPECT_EQ(0, utility_test::copy_assign_count());
  EXPECT_EQ(1, utility_test::tag_ctor_count());
  EXPECT_EQ(2, utility_test::tag_assign_count());

  utility_test::copy_only c1(3);
  utility_test::copy_only c2(4);
  cxx14::pair<utility_test::copy_only, int> cp1(c1, 1);
  cxx14::pair<utility_test::copy_only, int> cp2(c2, 2);
  utility_test::reset_counts();
  cp1.swap(cp2);
  EXPECT_EQ(4, cp1.first.value);
  EXPECT_EQ(3, cp2.first.value);
  EXPECT_EQ(0, utility_test::tag_ctor_count());
  EXPECT_EQ(0, utility_test::tag_assign_count());
  EXPECT_TRUE(utility_test::copy_ctor_count() +
              utility_test::copy_assign_count() > 0);

  utility_test::move_only k1(5);
  utility_test::move_only k2(6);
  cxx14::tag<utility_test::move_only> tk1(k1);
  cxx14::tag<utility_test::move_only> tk2(k2);
  cxx14::pair<utility_test::move_only, int> kp1(tk1, 1);
  cxx14::pair<utility_test::move_only, int> kp2(tk2, 2);
  cxx14::swap(kp1, kp2);
  EXPECT_EQ(6, kp1.first.value);
  EXPECT_EQ(5, kp2.first.value);
  EXPECT_EQ(2, kp1.second);
  EXPECT_EQ(1, kp2.second);
}

TEST(UtilityPair, SwapExplicitTagCopyAssign)
{
  utility_test::tag_ctor_copy_assign a1(1);
  utility_test::tag_ctor_copy_assign a2(2);
  cxx14::tag<utility_test::tag_ctor_copy_assign> ta1(a1);
  cxx14::tag<utility_test::tag_ctor_copy_assign> ta2(a2);
  cxx14::pair<utility_test::tag_ctor_copy_assign, int> p1(ta1, 10);
  cxx14::pair<utility_test::tag_ctor_copy_assign, int> p2(ta2, 20);

  utility_test::reset_counts();
  p1.swap(p2);
  EXPECT_EQ(2, p1.first.value);
  EXPECT_EQ(1, p2.first.value);
  EXPECT_EQ(20, p1.second);
  EXPECT_EQ(10, p2.second);
  EXPECT_TRUE(utility_test::tag_ctor_count() > 0);
  EXPECT_EQ(0, utility_test::tag_assign_count());
  EXPECT_TRUE(utility_test::copy_assign_count() > 0);

  cxx14::swap(p1, p2);
  EXPECT_EQ(1, p1.first.value);
  EXPECT_EQ(2, p2.first.value);
}

TEST(UtilityPair, Comparisons)
{
  cxx14::pair<int, int> a(1, 5);
  cxx14::pair<int, int> b(1, 7);
  cxx14::pair<int, int> c(2, 0);

  EXPECT_TRUE(a < b);
  EXPECT_FALSE(b < a);
  EXPECT_TRUE(a <= b);
  EXPECT_TRUE(b <= b);
  EXPECT_TRUE(c > a);
  EXPECT_TRUE(c >= b);
  EXPECT_FALSE(a > b);
  EXPECT_TRUE(a != b);
  EXPECT_FALSE(a == b);
  EXPECT_TRUE((c == cxx14::pair<int, int>(2, 0)));

  EXPECT_TRUE(a < c);
  EXPECT_FALSE(c < a);

  EXPECT_EQ(a < b, b > a);
  EXPECT_EQ(a <= b, b >= a);
  EXPECT_EQ(a < b, !(b <= a));
  EXPECT_TRUE((a == cxx14::pair<int, int>(1, 5)));
  EXPECT_FALSE((a != cxx14::pair<int, int>(1, 5)));

  cxx14::pair<int, utility_test::throwing_compare> t1(
    1, utility_test::throwing_compare(0));
  cxx14::pair<int, utility_test::throwing_compare> t2(
    2, utility_test::throwing_compare(0));
  bool equal_result = true;
  EXPECT_NO_THROW(equal_result = (t1 == t2));
  EXPECT_FALSE(equal_result);
  bool not_equal_result = false;
  EXPECT_NO_THROW(not_equal_result = (t1 != t2));
  EXPECT_TRUE(not_equal_result);
  bool less = false;
  EXPECT_NO_THROW(less = (t1 < t2));
  EXPECT_TRUE(less);
  bool greater = true;
  EXPECT_NO_THROW(greater = (t1 > t2));
  EXPECT_FALSE(greater);

  cxx14::pair<int, utility_test::throwing_compare> t3(
    1, utility_test::throwing_compare(0));
  bool threw = false;
  try
    {
      const bool result = (t1 == t3);
      (void)result;
    }
  catch (...)
    {
      threw = true;
    }
  EXPECT_TRUE(threw);
}
