// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/move/move.hpp>
#include <cxx14/tuple/tuple.hpp>
#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/utility/utility.hpp>

namespace
{

struct no_default
{
  explicit no_default(int) { }
};

struct no_assign
{
  no_assign() { }
  no_assign(const no_assign &) { }
private:
  no_assign &operator=(const no_assign &);
};

struct no_copy
{
  no_copy() { }
private:
  no_copy(const no_copy &);
};

struct tag_movable
{
  int value;
  tag_movable() : value(0) { }
  explicit tag_movable(int v) : value(v) { }
  tag_movable(const tag_movable &other) : value(other.value) { }
  tag_movable &operator=(const tag_movable &other)
  {
    value = other.value;
    return *this;
  }
  explicit tag_movable(const cxx14::tag<tag_movable> &other)
      : value(other.get().value)
  {
    other.get().value = -1;
  }
  tag_movable &operator=(const cxx14::tag<tag_movable> &other)
  {
    value = other.get().value;
    other.get().value = -1;
    return *this;
  }
};

typedef cxx14::tuple<int> t1;
typedef cxx14::tuple<int, int> t2;
typedef cxx14::tuple<int, long, double> t3;

}

TEST(TupleSpecial, ConstructorArityStrictness)
{
  EXPECT_TRUE((cxx14::is_constructible<t1, int>::value));
  EXPECT_TRUE((cxx14::is_constructible<t2, int, int>::value));
  EXPECT_TRUE((cxx14::is_constructible<t1, const t1 &>::value));
  EXPECT_TRUE((cxx14::is_constructible<cxx14::tuple<long>, const t1 &>::value));
  EXPECT_TRUE((cxx14::is_constructible<t2, const cxx14::pair<int, int> &>::value));
  EXPECT_TRUE((cxx14::is_constructible<t1, const cxx14::tag<t1> &>::value));

  EXPECT_FALSE((cxx14::is_constructible<t1, int, int>::value));
  EXPECT_FALSE((cxx14::is_constructible<t1, int, void *>::value));
  EXPECT_FALSE((cxx14::is_constructible<t2, int, int, int>::value));
  EXPECT_FALSE((cxx14::is_constructible<t2, int, int, void *>::value));
  EXPECT_FALSE((cxx14::is_constructible<t1, const t1 &, int>::value));
  EXPECT_FALSE((cxx14::is_constructible<cxx14::tuple<long>, const t1 &, int>::value));
  EXPECT_FALSE((cxx14::is_constructible<t2, const cxx14::pair<int, int> &,
                                        int>::value));
  EXPECT_FALSE((cxx14::is_constructible<t1, const cxx14::tag<t1> &, int>::value));
}

TEST(TupleSpecial, CopyAssignmentParticipation)
{
  EXPECT_TRUE((cxx14::is_copy_assignable<t1>::value));
  EXPECT_TRUE((cxx14::is_copy_assignable<t2>::value));
  EXPECT_TRUE((cxx14::is_copy_assignable<cxx14::tuple<int &> >::value));
  EXPECT_TRUE((cxx14::is_copy_assignable<cxx14::tuple<> >::value));
  EXPECT_TRUE((cxx14::is_assignable<t1 &, const t1 &>::value));
  EXPECT_TRUE((cxx14::is_assignable<t1 &, t1>::value));
  EXPECT_TRUE((cxx14::is_assignable<cxx14::tuple<int &> &,
                                    const cxx14::tuple<int &> &>::value));
  EXPECT_TRUE((cxx14::is_move_assignable<t1>::value));

  EXPECT_FALSE((cxx14::is_copy_assignable<cxx14::tuple<const int> >::value));
  EXPECT_FALSE((cxx14::is_copy_assignable<cxx14::tuple<const int, int> >::value));
  EXPECT_FALSE((cxx14::is_copy_assignable<cxx14::tuple<const int &> >::value));
  EXPECT_FALSE((cxx14::is_copy_assignable<cxx14::tuple<no_assign> >::value));
  EXPECT_FALSE((cxx14::is_copy_assignable<cxx14::tuple<no_assign, int> >::value));
  EXPECT_FALSE((cxx14::is_assignable<cxx14::tuple<const int> &,
                                     const cxx14::tuple<const int> &>::value));
  EXPECT_FALSE((cxx14::is_assignable<cxx14::tuple<const int> &,
                                     cxx14::tuple<const int> >::value));
  EXPECT_FALSE((cxx14::is_assignable<cxx14::tuple<const int &> &,
                                     const cxx14::tuple<const int &> &>::value));
  EXPECT_FALSE((cxx14::is_assignable<cxx14::tuple<no_assign> &,
                                     const cxx14::tuple<no_assign> &>::value));
  EXPECT_FALSE((cxx14::is_assignable<cxx14::tuple<const int, int> &,
                                     const cxx14::pair<const int, int> &>::value));
  EXPECT_FALSE((cxx14::is_move_assignable<cxx14::tuple<const int> >::value));
  EXPECT_FALSE((cxx14::is_move_assignable<cxx14::tuple<const int &> >::value));
}

TEST(TupleSpecial, DefaultConstructionAndLayout)
{
  t1 default_value;
  t2 pair_default;
  cxx14::tuple<double, int> mixed_default;

  EXPECT_EQ(0, cxx14::get<0>(default_value));
  EXPECT_EQ(0, cxx14::get<0>(pair_default));
  EXPECT_EQ(0, cxx14::get<1>(pair_default));
  EXPECT_EQ(0.0, cxx14::get<0>(mixed_default));
  EXPECT_EQ(0, cxx14::get<1>(mixed_default));

  cxx14::tuple<> empty;
  (void)empty;

  EXPECT_TRUE((cxx14::is_default_constructible<t1>::value));
  EXPECT_TRUE((cxx14::is_default_constructible<t2>::value));
  EXPECT_TRUE((cxx14::is_default_constructible<cxx14::tuple<> >::value));
  EXPECT_FALSE((cxx14::is_trivially_default_constructible<t1>::value));
  EXPECT_FALSE((cxx14::is_trivial<t1>::value));
  EXPECT_TRUE((cxx14::is_standard_layout<t1>::value));
  EXPECT_TRUE((cxx14::is_empty<cxx14::tuple<> >::value));
  EXPECT_EQ(sizeof(int), sizeof(t1));
  EXPECT_EQ(2 * sizeof(int), sizeof(t2));
  EXPECT_EQ(1u, static_cast<unsigned>(sizeof(cxx14::tuple<>)));
}
