// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/utility/utility.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <string>

#include "unit/utility/support_utility.hpp"

TEST(UtilityGet, MutableReferences)
{
  cxx14::pair<int, std::string> p(1, "one");

  int& first = cxx14::get<0>(p);
  EXPECT_EQ(&p.first, &first);
  first = 5;
  EXPECT_EQ(5, p.first);

  std::string& second = cxx14::get<1>(p);
  EXPECT_EQ(&p.second, &second);
  second = "changed";
  EXPECT_EQ("changed", p.second);

  int* raw = &cxx14::get<0>(p);
  EXPECT_EQ(&p.first, raw);
  *raw = 9;
  EXPECT_EQ(9, p.first);
}

TEST(UtilityGet, ReferenceFolding)
{
  int x = 1;
  cxx14::pair<int&, int> rp(x, 2);
  int& r = cxx14::get<0>(rp);
  EXPECT_EQ(&x, &r);
  r = 42;
  EXPECT_EQ(42, x);
  EXPECT_EQ(42, rp.first);

  int y = 3;
  cxx14::pair<int, int&> rq(4, y);
  int& r2 = cxx14::get<1>(rq);
  EXPECT_EQ(&y, &r2);
  r2 = 43;
  EXPECT_EQ(43, y);

  int z = 5;
  cxx14::pair<const int&, int> cr(z, 6);
  const int& cz = cxx14::get<0>(cr);
  EXPECT_EQ(&z, &cz);
  EXPECT_EQ(5, cz);

  int a = 7;
  int b = 8;
  cxx14::pair<int&, int&> both(a, b);
  EXPECT_EQ(&a, &cxx14::get<0>(both));
  EXPECT_EQ(&b, &cxx14::get<1>(both));
  cxx14::get<1>(both) = 80;
  EXPECT_EQ(80, b);
}

TEST(UtilityGet, ConstReferences)
{
  const cxx14::pair<int, std::string> p(1, "one");

  const int& first = cxx14::get<0>(p);
  EXPECT_EQ(&p.first, &first);
  EXPECT_EQ(1, first);

  const std::string& second = cxx14::get<1>(p);
  EXPECT_EQ(&p.second, &second);
  EXPECT_EQ("one", second);

  const int* raw = &cxx14::get<0>(p);
  EXPECT_EQ(&p.first, raw);

  cxx14::pair<int, std::string> q(2, "two");
  const cxx14::pair<int, std::string>& cq = q;
  EXPECT_EQ(2, cxx14::get<0>(cq));
  EXPECT_EQ("two", cxx14::get<1>(cq));
}

TEST(UtilityGet, TagGetTrivialElement)
{
  cxx14::pair<int, double> p(1, 2.0);

  cxx14::tag<int> first =
    cxx14::get<0>(cxx14::tag<cxx14::pair<int, double> >(p));
  EXPECT_EQ(&p.first, &first.get());
  first.get() = 42;
  EXPECT_EQ(42, p.first);

  cxx14::tag<double> second =
    cxx14::get<1>(cxx14::tag<cxx14::pair<int, double> >(p));
  EXPECT_EQ(&p.second, &second.get());
  second.get() = 4.5;
  EXPECT_EQ(4.5, p.second);

  cxx14::tag<int> again =
    cxx14::get<0>(cxx14::tag<cxx14::pair<int, double> >(p));
  ++again.get();
  EXPECT_EQ(43, p.first);
}

TEST(UtilityGet, TagGetNonTrivialElement)
{
  cxx14::pair<std::string, int> p("before", 1);

  cxx14::tag<std::string> first =
    cxx14::get<0>(cxx14::tag<cxx14::pair<std::string, int> >(p));
  EXPECT_EQ(&p.first, &first.get());
  first.get() = "after";
  EXPECT_EQ("after", p.first);

  cxx14::tag<int> second =
    cxx14::get<1>(cxx14::tag<cxx14::pair<std::string, int> >(p));
  EXPECT_EQ(&p.second, &second.get());
  second.get() = 7;
  EXPECT_EQ(7, p.second);

  int x = 3;
  cxx14::pair<int&, int> rp(x, 4);
  int& ref =
    cxx14::get<0>(cxx14::tag<cxx14::pair<int&, int> >(rp));
  EXPECT_EQ(&x, &ref);
  ref = 30;
  EXPECT_EQ(30, x);

  utility_test::move_only m(5);
  cxx14::tag<utility_test::move_only> tm(m);
  cxx14::pair<utility_test::move_only, int> mp(tm, 6);
  cxx14::tag<utility_test::move_only> moved_tag =
    cxx14::get<0>(cxx14::tag<cxx14::pair<utility_test::move_only, int> >(mp));
  EXPECT_EQ(&mp.first, &moved_tag.get());
  EXPECT_EQ(5, moved_tag.get().value);
}

TEST(UtilityGet, ByTypePairForms)
{
  cxx14::pair<int, long> p(3, 4L);
  int& first = cxx14::get<int>(p);
  EXPECT_EQ(&p.first, &first);
  first = 30;
  EXPECT_EQ(30, p.first);

  long& second = cxx14::get<long>(p);
  EXPECT_EQ(&p.second, &second);
  second = 40L;
  EXPECT_EQ(40L, p.second);

  const cxx14::pair<int, long> cp(5, 6L);
  const int& cfirst = cxx14::get<int>(cp);
  const long& csecond = cxx14::get<long>(cp);
  EXPECT_EQ(cp.first, cfirst);
  EXPECT_EQ(cp.second, csecond);
  EXPECT_EQ(&cp.first, &cfirst);
  EXPECT_EQ(&cp.second, &csecond);

  cxx14::pair<long, int> q(7L, 8);
  EXPECT_EQ(8, cxx14::get<int>(q));
  EXPECT_EQ(&q.second, &cxx14::get<int>(q));

  int referent = 9;
  cxx14::pair<int&, long> rp(referent, 10L);
  cxx14::get<int&>(rp) = 90;
  EXPECT_EQ(90, referent);
  EXPECT_EQ(&referent, &cxx14::get<int&>(rp));
}
