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

TEST(TupleConv, CopyInitializationBoundaries)
{
  t_int source(5);
  t_long widened = source;
  EXPECT_EQ(5L, cxx14::get<0>(widened));

  t_implicit implicit_from_int = 6;
  EXPECT_EQ(6, cxx14::get<0>(implicit_from_int).value);
  t_int int_from_value = 7;
  EXPECT_EQ(7, cxx14::get<0>(int_from_value));

  cxx14::tuple<int, int> pair_source(8, 9);
  t_implicit_pair from_tuple = pair_source;
  EXPECT_EQ(8, cxx14::get<0>(from_tuple).value);
  EXPECT_EQ(9, cxx14::get<1>(from_tuple).value);

  p_int pair_value(10, 11);
  t_implicit_pair from_pair = pair_value;
  EXPECT_EQ(10, cxx14::get<0>(from_pair).value);
  EXPECT_EQ(11, cxx14::get<1>(from_pair).value);
  cxx14::tuple<int, int> int_pair = cxx14::make_pair(12, 13);
  EXPECT_EQ(12, cxx14::get<0>(int_pair));

  EXPECT_FALSE((cxx14::is_convertible<int, cxx14::tuple<explicit_int, int> >::value));
  EXPECT_FALSE((cxx14::is_convertible<cxx14::tuple<int, int>,
                                      cxx14::tuple<explicit_int, explicit_int> >::value));
  EXPECT_FALSE((cxx14::is_convertible<p_int, cxx14::tuple<explicit_int, int> >::value));
  EXPECT_TRUE((cxx14::is_convertible<p_int,
                                     cxx14::tuple<implicit_int, implicit_int> >::value));
  EXPECT_FALSE((cxx14::is_convertible<cxx14::tuple<int, int>,
                                      cxx14::tuple<explicit_int, implicit_int> >::value));
  EXPECT_TRUE((cxx14::is_convertible<cxx14::tuple<int, int>,
                                     cxx14::tuple<implicit_int, implicit_int> >::value));
}

TEST(TupleConv, ArityStrictness)
{
  EXPECT_FALSE((cxx14::is_convertible<int, cxx14::tuple<int, int> >::value));
  EXPECT_FALSE((cxx14::is_constructible<cxx14::tuple<int, int>, int>::value));
  EXPECT_FALSE((cxx14::is_constructible<cxx14::tuple<int, int>, int, int, int>::value));
  EXPECT_FALSE((cxx14::is_constructible<cxx14::tuple<int>, int, int>::value));
  EXPECT_TRUE((cxx14::is_convertible<int, cxx14::tuple<int> >::value));
  EXPECT_TRUE((cxx14::is_constructible<cxx14::tuple<int>, int>::value));

  cxx14::tuple<int, int> pair_value(1, 2);
  EXPECT_EQ(1, cxx14::get<0>(pair_value));
  EXPECT_EQ(2, cxx14::get<1>(pair_value));
}

TEST(TupleConv, NoBoolOrArithmeticConversions)
{
  EXPECT_FALSE((cxx14::is_convertible<t_int, bool>::value));
  EXPECT_FALSE((cxx14::is_convertible<t_int, int>::value));
  EXPECT_FALSE((cxx14::is_convertible<t_int, long>::value));
  EXPECT_FALSE((cxx14::is_convertible<t_int, double>::value));
  EXPECT_FALSE((cxx14::is_convertible<cxx14::tuple<int, int>, bool>::value));
  EXPECT_FALSE((cxx14::is_convertible<p_int, bool>::value));
  EXPECT_FALSE((cxx14::is_convertible<p_int, int>::value));
  EXPECT_FALSE((cxx14::is_convertible<t_long, long>::value));

  EXPECT_FALSE((cxx14::is_constructible<bool, t_int>::value));
  EXPECT_FALSE((cxx14::is_constructible<int, t_int>::value));
  EXPECT_FALSE((cxx14::is_constructible<bool, p_int>::value));
  EXPECT_FALSE((cxx14::is_constructible<bool, t_int_ref>::value));
}

TEST(TupleConv, ConversionRegressionWithExistingSemantics)
{
  cxx14::tuple<int, int> source(1, 2);
  cxx14::tuple<long, long> widened = source;
  EXPECT_EQ(1L, cxx14::get<0>(widened));
  EXPECT_EQ(2L, cxx14::get<1>(widened));

  cxx14::tuple<int, int> assigned(0, 0);
  assigned = source;
  EXPECT_EQ(2, cxx14::get<1>(assigned));

  int a = 0;
  int b = 0;
  cxx14::tie(a, b) = cxx14::make_pair(3, 4);
  EXPECT_EQ(3, a);
  EXPECT_EQ(4, b);

  int x = 1;
  int y = 2;
  t_ref_value mixed(x, 5);
  EXPECT_EQ(1, cxx14::get<0>(mixed));
  EXPECT_EQ(5, cxx14::get<1>(mixed));
  t_value_ref mixed2(6, y);
  EXPECT_EQ(6, cxx14::get<0>(mixed2));
  EXPECT_EQ(2, cxx14::get<1>(mixed2));

  const int &const_bound = cxx14::get<0>(t_const_ref_pair(x, y));
  EXPECT_EQ(1, const_bound);
}
