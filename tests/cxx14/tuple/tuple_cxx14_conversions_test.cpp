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

struct explicit_int
{
  int value;
  explicit explicit_int(int v) : value(v) { }
};

struct implicit_int
{
  int value;
  implicit_int(int v) : value(v) { }
};

struct explicit_copy
{
  int value;
  explicit explicit_copy(int v) : value(v) { }
  explicit_copy(const explicit_copy &other) : value(other.value) { }
};

struct base_type
{
  virtual ~base_type() { }
};

struct derived_type : base_type
{
};

struct move_only_int
{
  int value;
  move_only_int() : value(0) { }
  explicit move_only_int(int v) : value(v) { }
  explicit move_only_int(const cxx14::tag<move_only_int> &other)
      : value(other.get().value)
  {
    other.get().value = -1;
  }
  move_only_int &operator=(const cxx14::tag<move_only_int> &other)
  {
    value = other.get().value;
    other.get().value = -1;
    return *this;
  }
private:
  move_only_int(const move_only_int &);
  move_only_int &operator=(const move_only_int &);
};

struct move_only_base
{
  int value;
  move_only_base() : value(0) { }
  explicit move_only_base(const cxx14::tag<move_only_base> &other)
      : value(other.get().value)
  {
    other.get().value = -1;
  }
  explicit move_only_base(const cxx14::tag<move_only_int> &other)
      : value(other.get().value)
  {
    other.get().value = -1;
  }
  move_only_base &operator=(const cxx14::tag<move_only_base> &other)
  {
    value = other.get().value;
    other.get().value = -1;
    return *this;
  }
  move_only_base &operator=(const cxx14::tag<move_only_int> &other)
  {
    value = other.get().value;
    other.get().value = -1;
    return *this;
  }
private:
  move_only_base(const move_only_base &);
  move_only_base &operator=(const move_only_base &);
};

typedef cxx14::tuple<int> t_int;
typedef cxx14::tuple<long> t_long;
typedef cxx14::tuple<explicit_int> t_explicit;
typedef cxx14::tuple<implicit_int> t_implicit;
typedef cxx14::tuple<explicit_int, int> t_explicit_pair;
typedef cxx14::tuple<implicit_int, implicit_int> t_implicit_pair;
typedef cxx14::tuple<explicit_int, explicit_int> t_explicit_pair2;
typedef cxx14::tuple<int &> t_int_ref;
typedef cxx14::tuple<const int &> t_const_int_ref;
typedef cxx14::tuple<int &, int> t_ref_value;
typedef cxx14::tuple<int, int &> t_value_ref;
typedef cxx14::tuple<const int &, const int &> t_const_ref_pair;
typedef cxx14::pair<int, int> p_int;
typedef cxx14::tuple<move_only_int> t_move_only;
typedef cxx14::tuple<move_only_base> t_move_base;

}

TEST(TupleConv, ExplicitElementConstruction)
{
  t_explicit from_int(1);
  t_explicit from_object = explicit_int(2);
  t_explicit from_tuple(cxx14::make_tuple(3));
  t_explicit from_tuple_lvalue(t_int(4));
  t_explicit_pair2 from_values(5, 6);
  t_explicit_pair from_pair_values(7, 8);
  t_explicit_pair from_pair_object(p_int(9, 10));

  EXPECT_EQ(1, cxx14::get<0>(from_int).value);
  EXPECT_EQ(2, cxx14::get<0>(from_object).value);
  EXPECT_EQ(3, cxx14::get<0>(from_tuple).value);
  EXPECT_EQ(4, cxx14::get<0>(from_tuple_lvalue).value);
  EXPECT_EQ(5, cxx14::get<0>(from_values).value);
  EXPECT_EQ(6, cxx14::get<1>(from_values).value);
  EXPECT_EQ(7, cxx14::get<0>(from_pair_values).value);
  EXPECT_EQ(9, cxx14::get<0>(from_pair_object).value);
  EXPECT_EQ(10, cxx14::get<1>(from_pair_object));

  EXPECT_TRUE((cxx14::is_constructible<t_explicit, int>::value));
  EXPECT_FALSE((cxx14::is_convertible<int, t_explicit>::value));
  EXPECT_TRUE((cxx14::is_constructible<t_explicit, const t_int &>::value));
  EXPECT_FALSE((cxx14::is_convertible<t_int, t_explicit>::value));
  EXPECT_FALSE((cxx14::is_convertible<const t_int &, t_explicit>::value));
  EXPECT_TRUE((cxx14::is_constructible<t_explicit_pair2, int, int>::value));
  EXPECT_FALSE((cxx14::is_convertible<int, t_explicit_pair2>::value));
  EXPECT_TRUE((cxx14::is_constructible<t_explicit_pair, const p_int &>::value));
  EXPECT_FALSE((cxx14::is_convertible<p_int, t_explicit_pair>::value));

  EXPECT_TRUE((cxx14::is_convertible<int, t_implicit>::value));
  EXPECT_TRUE((cxx14::is_convertible<int, t_int>::value));
  EXPECT_TRUE((cxx14::is_convertible<explicit_copy, cxx14::tuple<explicit_copy> >::value));
}

TEST(TupleConv, ReferenceElementImplicitBinding)
{
  int x = 1;
  t_int_ref bound = x;
  cxx14::get<0>(bound) = 2;
  EXPECT_EQ(2, x);

  int y = 3;
  t_const_int_ref const_bound = y;
  y = 4;
  EXPECT_EQ(4, cxx14::get<0>(const_bound));

  t_int_ref direct(x);
  cxx14::get<0>(direct) = 5;
  EXPECT_EQ(5, x);

  t_ref_value mixed(x, 7);
  cxx14::get<0>(mixed) = 8;
  EXPECT_EQ(8, x);
  EXPECT_EQ(7, cxx14::get<1>(mixed));

  int w = 9;
  t_value_ref value_ref(10, w);
  cxx14::get<1>(value_ref) = 11;
  EXPECT_EQ(11, w);
  EXPECT_EQ(10, cxx14::get<0>(value_ref));

  int u = 12;
  int v = 13;
  t_const_ref_pair const_pair(u, v);
  EXPECT_EQ(12, cxx14::get<0>(const_pair));
  EXPECT_EQ(13, cxx14::get<1>(const_pair));

  EXPECT_TRUE((cxx14::is_convertible<int &, t_int_ref>::value));
  EXPECT_TRUE((cxx14::is_convertible<int &, t_const_int_ref>::value));
  EXPECT_TRUE((cxx14::is_convertible<int, t_const_int_ref>::value));
  EXPECT_FALSE((cxx14::is_convertible<int, t_int_ref>::value));
  EXPECT_TRUE((cxx14::is_constructible<t_int_ref, int &>::value));
  EXPECT_FALSE((cxx14::is_constructible<t_int_ref, int>::value));
  EXPECT_TRUE((cxx14::is_constructible<t_ref_value, int &, int>::value));
  EXPECT_TRUE((cxx14::is_constructible<t_value_ref, int, int &>::value));
  EXPECT_FALSE((cxx14::is_constructible<t_ref_value, int, int>::value));

  derived_type derived;
  cxx14::tuple<const base_type &> base_ref = derived;
  EXPECT_TRUE(&cxx14::get<0>(base_ref) == static_cast<base_type *>(&derived));
}

TEST(TupleConv, TagMoveExplicitBoundaries)
{
  t_int source(1);
  t_long widened = cxx14::move(source);
  EXPECT_EQ(1L, cxx14::get<0>(widened));

  t_int source2(2);
  t_implicit implicit_moved = cxx14::move(source2);
  EXPECT_EQ(2, cxx14::get<0>(implicit_moved).value);

  t_int source3(3);
  t_explicit explicit_direct(cxx14::move(source3));
  EXPECT_EQ(3, cxx14::get<0>(explicit_direct).value);

  p_int pair_value(4, 5);
  t_implicit_pair pair_moved = cxx14::move(pair_value);
  EXPECT_EQ(4, cxx14::get<0>(pair_moved).value);
  EXPECT_EQ(5, cxx14::get<1>(pair_moved).value);

  EXPECT_FALSE((cxx14::is_convertible<const cxx14::tag<t_int> &, t_explicit>::value));
  EXPECT_TRUE((cxx14::is_constructible<t_explicit, const cxx14::tag<t_int> &>::value));
  EXPECT_FALSE((cxx14::is_convertible<const cxx14::tag<t_int> &,
                                      cxx14::tuple<explicit_int, explicit_int> >::value));
  EXPECT_FALSE((cxx14::is_convertible<const cxx14::tag<p_int> &,
                                      t_explicit_pair>::value));
  EXPECT_TRUE((cxx14::is_constructible<t_explicit_pair,
                                       const cxx14::tag<p_int> &>::value));
  EXPECT_TRUE((cxx14::is_convertible<const cxx14::tag<t_int> &, t_long>::value));
  EXPECT_TRUE((cxx14::is_convertible<const cxx14::tag<t_int> &, t_implicit>::value));
  EXPECT_TRUE((cxx14::is_convertible<const cxx14::tag<p_int> &,
                                     t_implicit_pair>::value));
}

TEST(TupleConv, PairInteropExplicitBoundaries)
{
  p_int pair_value(1, 2);
  t_implicit_pair from_pair = pair_value;
  EXPECT_EQ(1, cxx14::get<0>(from_pair).value);
  EXPECT_EQ(2, cxx14::get<1>(from_pair).value);

  t_explicit_pair direct(pair_value);
  EXPECT_EQ(1, cxx14::get<0>(direct).value);
  EXPECT_EQ(2, cxx14::get<1>(direct));

  EXPECT_TRUE((cxx14::is_constructible<t_explicit_pair, const p_int &>::value));
  EXPECT_FALSE((cxx14::is_convertible<const p_int &, t_explicit_pair>::value));
  EXPECT_TRUE((cxx14::is_convertible<const p_int &, t_implicit_pair>::value));
  EXPECT_FALSE((cxx14::is_convertible<const p_int &,
                                      cxx14::tuple<explicit_int, explicit_int> >::value));
  EXPECT_FALSE((cxx14::is_convertible<const p_int &,
                                      cxx14::tuple<explicit_int, implicit_int> >::value));
  EXPECT_TRUE((cxx14::is_convertible<p_int, cxx14::tuple<int, int> >::value));
}

TEST(TupleConv, ConstAndExplicitCopyElements)
{
  cxx14::tuple<const int> const_value(1);
  EXPECT_EQ(1, cxx14::get<0>(const_value));
  cxx14::tuple<const int> const_copy_init = 2;
  EXPECT_EQ(2, cxx14::get<0>(const_copy_init));
  cxx14::tuple<const explicit_int> const_explicit(3);
  EXPECT_EQ(3, cxx14::get<0>(const_explicit).value);
  EXPECT_TRUE((cxx14::is_constructible<cxx14::tuple<const explicit_int>, int>::value));
  EXPECT_FALSE((cxx14::is_convertible<int, cxx14::tuple<const explicit_int> >::value));

  cxx14::tuple<explicit_copy> copy_direct(4);
  EXPECT_EQ(4, cxx14::get<0>(copy_direct).value);
  cxx14::tuple<explicit_copy> copy_from_object = explicit_copy(5);
  EXPECT_EQ(5, cxx14::get<0>(copy_from_object).value);
  cxx14::tuple<explicit_copy, explicit_copy> two_direct(6, 7);
  EXPECT_EQ(6, cxx14::get<0>(two_direct).value);
  EXPECT_EQ(7, cxx14::get<1>(two_direct).value);
}

TEST(TupleConv, MoveOnlyElementSemantics)
{
  move_only_int first(5);
  t_move_only owner(cxx14::move(first));
  EXPECT_EQ(5, cxx14::get<0>(owner).value);
  EXPECT_EQ(-1, first.value);

  move_only_int second(6);
  t_move_only target(cxx14::move(second));
  target = cxx14::move(owner);
  EXPECT_EQ(5, cxx14::get<0>(target).value);
  EXPECT_EQ(-1, cxx14::get<0>(owner).value);

  move_only_int source(7);
  t_move_only converted_owner(cxx14::move(source));
  t_move_base base_owner(cxx14::move(converted_owner));
  EXPECT_EQ(7, cxx14::get<0>(base_owner).value);

  EXPECT_TRUE((cxx14::is_constructible<t_move_only,
                                       const cxx14::tag<t_move_only> &>::value));
  EXPECT_TRUE((cxx14::is_constructible<t_move_base,
                                       const cxx14::tag<t_move_only> &>::value));
  EXPECT_FALSE((cxx14::is_copy_assignable<t_move_only>::value));
  EXPECT_FALSE((cxx14::is_copy_assignable<cxx14::tuple<move_only_int, move_only_int> >::value));
}
