// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/tuple/tuple.hpp>
#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/utility/utility.hpp>

namespace hunt_r2_e_02
{

struct empty
{
};

template <typename T>
typename cxx14::enable_if<
    cxx14::is_convertible<T, cxx14::tuple<int, int> >::value, int>::type
pick(T)
{
  return 1;
}

template <typename T>
typename cxx14::enable_if<
    !cxx14::is_convertible<T, cxx14::tuple<int, int> >::value, int>::type
pick(T)
{
  return 2;
}

TEST(TupleRegression, HuntR2E02ConversionConstructTraitsMatchStd)
{
  typedef cxx14::tuple<int, int> target;

  EXPECT_FALSE((cxx14::is_constructible<target, cxx14::pair<int *, int *> >::value));
  EXPECT_FALSE((cxx14::is_constructible<target, cxx14::pair<int *, int> >::value));
  EXPECT_FALSE((cxx14::is_constructible<target, cxx14::tuple<int *, int *> >::value));

  EXPECT_FALSE((cxx14::is_convertible<cxx14::pair<int *, int *>, target>::value));
  EXPECT_FALSE((cxx14::is_convertible<cxx14::tuple<int *, int *>, target>::value));

  EXPECT_TRUE((cxx14::is_constructible<target, cxx14::pair<int, int> >::value));
  EXPECT_TRUE((cxx14::is_constructible<target, cxx14::pair<bool, char> >::value));
  EXPECT_TRUE((cxx14::is_constructible<target, cxx14::tuple<long, short> >::value));
  EXPECT_TRUE((cxx14::is_convertible<cxx14::pair<int, int>, target>::value));
  EXPECT_TRUE((cxx14::is_convertible<cxx14::tuple<long, long>, target>::value));

  EXPECT_TRUE((cxx14::is_constructible<target, cxx14::tuple<int, int> >::value));
}

TEST(TupleRegression, HuntR2E02ConversionAssignTraitsMatchStd)
{
  typedef cxx14::tuple<int, int> target;

  EXPECT_FALSE(
      (cxx14::is_assignable<target &, cxx14::pair<int *, int *> >::value));
  EXPECT_FALSE(
      (cxx14::is_assignable<target &, cxx14::tuple<int *, int *> >::value));

  EXPECT_TRUE((cxx14::is_assignable<target &, cxx14::pair<int, int> >::value));
  EXPECT_TRUE((cxx14::is_assignable<target &, cxx14::pair<short, char> >::value));
  EXPECT_TRUE(
      (cxx14::is_assignable<target &, cxx14::tuple<long, short> >::value));

  target t(0, 0);
  cxx14::pair<short, short> p(static_cast<short>(5), static_cast<short>(6));
  t = p;
  EXPECT_EQ(5, cxx14::get<0>(t));
  EXPECT_EQ(6, cxx14::get<1>(t));

  cxx14::tuple<long, long> u(7, 8);
  t = u;
  EXPECT_EQ(7, cxx14::get<0>(t));
  EXPECT_EQ(8, cxx14::get<1>(t));
}

TEST(TupleRegression, HuntR2E02ForwardConstructTraitsMatchStd)
{
  EXPECT_FALSE((cxx14::is_constructible<cxx14::tuple<int>, empty>::value));

  cxx14::tuple<int, int> t;
  EXPECT_EQ(0, cxx14::get<0>(t));
  EXPECT_EQ(0, cxx14::get<1>(t));

  EXPECT_TRUE((cxx14::is_constructible<cxx14::tuple<int>, int>::value));
  cxx14::tuple<int> one(9);
  EXPECT_EQ(9, cxx14::get<0>(one));
}

TEST(TupleRegression, HuntR2E02SfinaeDispatchMatchesStd)
{
  EXPECT_EQ(2, pick(cxx14::pair<int *, int *>()));
  EXPECT_EQ(2, pick(cxx14::tuple<int *, int *>()));

  EXPECT_EQ(1, pick(cxx14::pair<int, int>()));
  EXPECT_EQ(1, pick(cxx14::tuple<long, long>()));
}

TEST(TupleRegression, HuntR2E02ReferenceElementConstructibility)
{
  typedef cxx14::tuple<int &, int &> ref_target;

  EXPECT_FALSE((cxx14::is_constructible<ref_target,
                                         cxx14::tuple<int, int> >::value));
  EXPECT_FALSE((cxx14::is_constructible<ref_target,
                                         cxx14::pair<int, int> >::value));
  EXPECT_FALSE((cxx14::is_constructible<ref_target,
                                         cxx14::tuple<const int &, const int &> >::value));

  EXPECT_TRUE((cxx14::is_constructible<ref_target,
                                        cxx14::tuple<int &, int &> >::value));

  typedef cxx14::tuple<int, int> value_target;
  EXPECT_TRUE((cxx14::is_constructible<value_target,
                                        cxx14::tuple<int &, int &> >::value));
}

}
