// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/move/move.hpp>
#include <cxx14/tuple/tuple.hpp>

namespace hunt_r1_c8_tuple
{

struct tag_adl_value
{
  int value;

  explicit tag_adl_value(int v = 0) : value(v) {}

  tag_adl_value(const cxx14::tag<tag_adl_value> &marker)
      : value(marker.get().value)
  {
    marker.get().value = -1;
  }

  tag_adl_value &operator=(const cxx14::tag<tag_adl_value> &marker)
  {
    value = marker.get().value;
    marker.get().value = -1;
    return *this;
  }
};

int &tag_adl_swap_calls()
{
  static int calls = 0;
  return calls;
}

void swap(tag_adl_value &lhs, tag_adl_value &rhs)
{
  ++tag_adl_swap_calls();
  const int tmp = lhs.value;
  lhs.value = rhs.value;
  rhs.value = tmp;
}

struct member_and_free
{
  int value;

  explicit member_and_free(int v = 0) : value(v) {}

  member_and_free(const cxx14::tag<member_and_free> &marker)
      : value(marker.get().value)
  {
    marker.get().value = -1;
  }

  member_and_free &operator=(const cxx14::tag<member_and_free> &marker)
  {
    value = marker.get().value;
    marker.get().value = -1;
    return *this;
  }

  void swap(member_and_free &other)
  {
    ++member_calls_ref();
    const int tmp = value;
    value = other.value;
    other.value = tmp;
  }

  static int &member_calls_ref()
  {
    static int calls = 0;
    return calls;
  }
};

int &free_swap_calls()
{
  static int calls = 0;
  return calls;
}

void swap(member_and_free &lhs, member_and_free &rhs)
{
  ++free_swap_calls();
  lhs.swap(rhs);
}

}

TEST(TupleRegression, HuntR1C802TagMovableElementCallsAdlCustomSwap)
{
  using hunt_r1_c8_tuple::tag_adl_swap_calls;
  using hunt_r1_c8_tuple::tag_adl_value;

  tag_adl_value first(1);
  tag_adl_value second(2);
  cxx14::tag<tag_adl_value> tfirst(first);
  cxx14::tag<tag_adl_value> tsecond(second);
  cxx14::tuple<tag_adl_value> a(tfirst);
  cxx14::tuple<tag_adl_value> b(tsecond);

  tag_adl_swap_calls() = 0;
  a.swap(b);

  EXPECT_EQ(1, tag_adl_swap_calls());
  EXPECT_EQ(2, cxx14::get<0>(a).value);
  EXPECT_EQ(1, cxx14::get<0>(b).value);
}

TEST(TupleRegression, HuntR1C802MultiElementCallsAdlCustomSwapPerElement)
{
  using hunt_r1_c8_tuple::tag_adl_swap_calls;
  using hunt_r1_c8_tuple::tag_adl_value;

  tag_adl_value p(3);
  tag_adl_value q(4);
  tag_adl_value r(5);
  tag_adl_value s(6);
  cxx14::tag<tag_adl_value> tp(p);
  cxx14::tag<tag_adl_value> tq(q);
  cxx14::tag<tag_adl_value> tr(r);
  cxx14::tag<tag_adl_value> ts(s);
  cxx14::tuple<tag_adl_value, tag_adl_value> a(tp, tq);
  cxx14::tuple<tag_adl_value, tag_adl_value> b(tr, ts);

  tag_adl_swap_calls() = 0;
  a.swap(b);

  EXPECT_EQ(2, tag_adl_swap_calls());
  EXPECT_EQ(5, cxx14::get<0>(a).value);
  EXPECT_EQ(6, cxx14::get<1>(a).value);
  EXPECT_EQ(3, cxx14::get<0>(b).value);
  EXPECT_EQ(4, cxx14::get<1>(b).value);

  tag_adl_swap_calls() = 0;
  cxx14::swap(a, b);
  EXPECT_EQ(2, tag_adl_swap_calls());
  EXPECT_EQ(3, cxx14::get<0>(a).value);
  EXPECT_EQ(5, cxx14::get<0>(b).value);
}

TEST(TupleRegression, HuntR1C802FreeSwapPreferredOverMemberSwap)
{
  using hunt_r1_c8_tuple::free_swap_calls;
  using hunt_r1_c8_tuple::member_and_free;

  member_and_free first(7);
  member_and_free second(8);
  cxx14::tag<member_and_free> tfirst(first);
  cxx14::tag<member_and_free> tsecond(second);
  cxx14::tuple<member_and_free> a(tfirst);
  cxx14::tuple<member_and_free> b(tsecond);

  free_swap_calls() = 0;
  member_and_free::member_calls_ref() = 0;
  a.swap(b);

  EXPECT_EQ(1, free_swap_calls());
  EXPECT_EQ(1, member_and_free::member_calls_ref());
  EXPECT_EQ(8, cxx14::get<0>(a).value);
  EXPECT_EQ(7, cxx14::get<0>(b).value);
}
