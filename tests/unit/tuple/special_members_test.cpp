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

TEST(TupleSpecial, CopyAndAssignSemantics)
{
  t2 source(1, 2);
  t2 copy(source);
  EXPECT_EQ(1, cxx14::get<0>(copy));
  EXPECT_EQ(2, cxx14::get<1>(copy));

  t2 assigned(0, 0);
  assigned = source;
  EXPECT_EQ(1, cxx14::get<0>(assigned));

  t2 *assigned_pointer = &assigned;
  assigned = *assigned_pointer;
  EXPECT_EQ(2, cxx14::get<1>(assigned));

  const t2 const_source(3, 4);
  t2 from_const(const_source);
  from_const = const_source;
  EXPECT_EQ(3, cxx14::get<0>(from_const));

  cxx14::pair<int, int> pair_source(5, 6);
  t2 from_pair(0, 0);
  from_pair = pair_source;
  EXPECT_EQ(5, cxx14::get<0>(from_pair));
  from_pair = cxx14::move(pair_source);
  EXPECT_EQ(6, cxx14::get<1>(from_pair));

  cxx14::tuple<long, long> wide(0L, 0L);
  wide = source;
  EXPECT_EQ(2L, cxx14::get<1>(wide));

  int x = 1;
  int y = 2;
  cxx14::tuple<int &> ref_a(x);
  cxx14::tuple<int &> ref_b(y);
  ref_a = ref_b;
  EXPECT_EQ(2, x);

  cxx14::tuple<> empty_a;
  cxx14::tuple<> empty_b(empty_a);
  empty_b = empty_a;
  (void)empty_b;

  struct derived_tuple : t2
  {
    derived_tuple() : t2(7, 8) { }
  };
  derived_tuple derived_value;
  derived_tuple derived_copy(derived_value);
  derived_copy = derived_value;
  EXPECT_EQ(7, cxx14::get<0>(derived_copy));
}

TEST(TupleSpecial, TagMoveAndConvertingSpecialMembers)
{
  tag_movable first(11);
  tag_movable second(22);
  cxx14::tuple<tag_movable, tag_movable> source(first, second);

  cxx14::tuple<tag_movable, tag_movable> moved(cxx14::move(source));
  EXPECT_EQ(11, cxx14::get<0>(moved).value);
  EXPECT_EQ(22, cxx14::get<1>(moved).value);

  tag_movable third(33);
  tag_movable fourth(44);
  cxx14::tuple<tag_movable, tag_movable> target(third, fourth);
  target = cxx14::move(moved);
  EXPECT_EQ(11, cxx14::get<0>(target).value);

  cxx14::tuple<int, long> small(1, 2L);
  cxx14::tuple<long, long> widened(cxx14::move(small));
  EXPECT_EQ(1L, cxx14::get<0>(widened));
  EXPECT_EQ(2L, cxx14::get<1>(widened));

  cxx14::tuple<int, int> narrow(0, 0);
  cxx14::tuple<long, long> wide_source(5L, 6L);
  narrow = wide_source;
  EXPECT_EQ(5, cxx14::get<0>(narrow));
  EXPECT_EQ(6, cxx14::get<1>(narrow));
}

TEST(TupleSpecial, PairInteropSpecialMembers)
{
  const cxx14::pair<int, double> pair_value(3, 4.5);
  cxx14::tuple<int, double> from_const(pair_value);
  EXPECT_EQ(3, cxx14::get<0>(from_const));
  EXPECT_EQ(4.5, cxx14::get<1>(from_const));

  cxx14::pair<int, double> mutable_pair(5, 6.5);
  cxx14::tuple<int, double> from_move(cxx14::move(mutable_pair));
  EXPECT_EQ(5, cxx14::get<0>(from_move));

  cxx14::tuple<int, double> assigned(0, 0.0);
  assigned = pair_value;
  EXPECT_EQ(4.5, cxx14::get<1>(assigned));

  int x = 1;
  int y = 2;
  cxx14::pair<int &, int &> ref_pair(x, y);
  cxx14::tuple<int &, int &> ref_tuple(cxx14::move(ref_pair));
  cxx14::get<0>(ref_tuple) = 9;
  EXPECT_EQ(9, x);

  cxx14::tuple<int, int> implicit = cxx14::make_pair(7, 8);
  EXPECT_EQ(7, cxx14::get<0>(implicit));
}

TEST(TupleSpecial, AccessControlAndEncapsulation)
{
  t2 value(1, 2);
  cxx14::get<0>(value) = 10;
  EXPECT_EQ(10, cxx14::get<0>(value));

  t2 other(3, 4);
  value.swap(other);
  EXPECT_EQ(3, cxx14::get<0>(value));
  EXPECT_EQ(10, cxx14::get<0>(other));

  cxx14::swap(value, other);
  EXPECT_EQ(10, cxx14::get<0>(value));

  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<0, t2>::type, int>::value));
  EXPECT_EQ(2u, (cxx14::tuple_size<t2>::value));
  EXPECT_TRUE(value == t2(10, 2));
}

TEST(TupleSpecial, ComparisonAndZeroArityRegression)
{
  t2 a(1, 2);
  t2 b(1, 3);
  EXPECT_TRUE(a != b);
  EXPECT_TRUE(a < b);
  EXPECT_TRUE(a <= b);
  EXPECT_TRUE(b > a);
  EXPECT_TRUE(b >= a);
  EXPECT_TRUE(a == t2(1, 2));

  cxx14::tuple<> empty_a;
  cxx14::tuple<> empty_b;
  EXPECT_TRUE(empty_a == empty_b);
  EXPECT_TRUE(!(empty_a != empty_b));
  EXPECT_TRUE(!(empty_a < empty_b));
  EXPECT_TRUE(empty_a <= empty_b);

  const t2 const_value(1, 2);
  EXPECT_TRUE(const_value == a);
}
