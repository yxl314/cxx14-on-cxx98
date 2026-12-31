// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/utility/utility.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <string>
#include <utility>

#include "unit/utility/support_utility.hpp"

TEST(UtilityPairTag, TagTagCtor)
{
  utility_test::move_only a(1);
  utility_test::move_only b(2);
  cxx14::tag<utility_test::move_only> ta(a);
  cxx14::tag<utility_test::move_only> tb(b);
  cxx14::pair<utility_test::move_only, utility_test::move_only> p(ta, tb);
  EXPECT_EQ(1, p.first.value);
  EXPECT_EQ(2, p.second.value);
  EXPECT_EQ(-1, a.value);
  EXPECT_EQ(-1, b.value);

  utility_test::counted_movable c(3);
  utility_test::counted_movable d(4);
  cxx14::tag<utility_test::counted_movable> tc(c);
  cxx14::tag<utility_test::counted_movable> td(d);
  utility_test::reset_counts();
  cxx14::pair<utility_test::counted_movable, utility_test::counted_movable>
    counted(tc, td);
  EXPECT_EQ(3, counted.first.value);
  EXPECT_EQ(4, counted.second.value);
  EXPECT_EQ(2, utility_test::tag_ctor_count());
  EXPECT_EQ(0, utility_test::copy_ctor_count());
  EXPECT_EQ(-1, c.value);
  EXPECT_EQ(-1, d.value);

  utility_test::move_only e(5);
  cxx14::tag<utility_test::move_only> te(e);
  cxx14::pair<utility_test::move_only, int> mixed(te, 6);
  EXPECT_EQ(5, mixed.first.value);
  EXPECT_EQ(6, mixed.second);
}

TEST(UtilityPairTag, TagValueCtor)
{
  utility_test::move_only a(1);
  cxx14::tag<utility_test::move_only> ta(a);
  cxx14::pair<utility_test::move_only, std::string> first_moved(ta, "value");
  EXPECT_EQ(1, first_moved.first.value);
  EXPECT_EQ("value", first_moved.second);
  EXPECT_EQ(-1, a.value);

  utility_test::move_only b(2);
  cxx14::tag<utility_test::move_only> tb(b);
  cxx14::pair<std::string, utility_test::move_only> second_moved("value2", tb);
  EXPECT_EQ("value2", second_moved.first);
  EXPECT_EQ(2, second_moved.second.value);
  EXPECT_EQ(-1, b.value);

  utility_test::counted_movable c(3);
  cxx14::tag<utility_test::counted_movable> tc(c);
  utility_test::reset_counts();
  cxx14::pair<utility_test::counted_movable, int> counted(tc, 4);
  EXPECT_EQ(3, counted.first.value);
  EXPECT_EQ(4, counted.second);
  EXPECT_EQ(1, utility_test::tag_ctor_count());
  EXPECT_EQ(0, utility_test::copy_ctor_count());

  utility_test::move_only d(5);
  cxx14::tag<utility_test::move_only> td(d);
  cxx14::pair<int, utility_test::move_only> leading_value(9, td);
  EXPECT_EQ(9, leading_value.first);
  EXPECT_EQ(5, leading_value.second.value);
}

TEST(UtilityPairTag, StdPairInteropCtor)
{
  const std::pair<int, std::string> host(1, "one");
  cxx14::pair<long, std::string> widened = host;
  EXPECT_EQ(1, widened.first);
  EXPECT_EQ("one", widened.second);

  cxx14::pair<long, std::string> direct(host);
  EXPECT_EQ(1, direct.first);
  EXPECT_EQ("one", direct.second);

  cxx14::pair<int, int> from_make_pair = std::make_pair(3, 4);
  EXPECT_EQ(3, from_make_pair.first);
  EXPECT_EQ(4, from_make_pair.second);

  utility_test::move_only key(7);
  cxx14::tag<utility_test::move_only> tagged_key(key);
  const std::pair<cxx14::tag<utility_test::move_only>, int> carrier(tagged_key, 8);
  cxx14::pair<utility_test::move_only, int> moved(carrier);
  EXPECT_EQ(7, moved.first.value);
  EXPECT_EQ(8, moved.second);
  EXPECT_EQ(-1, key.value);
}

TEST(UtilityPairTag, TagMoveCtorAndAssign)
{
  utility_test::move_only a(1);
  cxx14::tag<utility_test::move_only> ta(a);
  cxx14::pair<utility_test::move_only, int> source(ta, 10);
  cxx14::tag<cxx14::pair<utility_test::move_only, int> > source_tag(source);
  cxx14::pair<utility_test::move_only, int> moved(source_tag);
  EXPECT_EQ(1, moved.first.value);
  EXPECT_EQ(10, moved.second);
  EXPECT_EQ(-1, source.first.value);

  utility_test::move_only b(2);
  cxx14::tag<utility_test::move_only> tb(b);
  cxx14::pair<utility_test::move_only, int> target(tb, 20);
  cxx14::tag<cxx14::pair<utility_test::move_only, int> > target_tag(target);
  source = target_tag;
  EXPECT_EQ(2, source.first.value);
  EXPECT_EQ(20, source.second);
  EXPECT_EQ(-1, target.first.value);

  utility_test::copy_only c(3);
  cxx14::pair<utility_test::copy_only, int> copy_source(c, 30);
  cxx14::tag<cxx14::pair<utility_test::copy_only, int> > copy_tag(copy_source);
  cxx14::pair<utility_test::copy_only, int> copy_moved(copy_tag);
  EXPECT_EQ(3, copy_moved.first.value);
  EXPECT_EQ(30, copy_moved.second);
  EXPECT_EQ(3, c.value);

  int x = 4;
  cxx14::pair<int&, int> ref_source(x, 40);
  cxx14::tag<cxx14::pair<int&, int> > ref_tag(ref_source);
  cxx14::pair<int&, int> ref_moved(ref_tag);
  EXPECT_EQ(&x, &ref_moved.first);
  EXPECT_EQ(4, ref_moved.first);
  EXPECT_EQ(40, ref_moved.second);
  ref_moved.first = 41;
  EXPECT_EQ(41, x);
}

TEST(UtilityPairTag, PiecewiseConstructType)
{
  cxx14::piecewise_construct_t local;
  cxx14::piecewise_construct_t copied(local);
  cxx14::piecewise_construct_t temporary = cxx14::piecewise_construct_t();
  copied = temporary;

  const cxx14::piecewise_construct_t& reference = cxx14::piecewise_construct;
  const cxx14::piecewise_construct_t* address = &reference;
  EXPECT_EQ(address, &cxx14::piecewise_construct);
  EXPECT_NE(address, &local);

  cxx14::piecewise_construct_t global_copy(cxx14::piecewise_construct);
  EXPECT_NE(&global_copy, &reference);
  copied = global_copy;
}
