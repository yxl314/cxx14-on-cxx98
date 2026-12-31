// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/smart_ptr/smart_ptr.hpp>
#include <cxx14/move/move.hpp>

#include "unit/smart_ptr/support_smart_ptr_types.hpp"

namespace
{

using smart_ptr_test_support::array_deleter;
using smart_ptr_test_support::array_element;
using smart_ptr_test_support::base;
using smart_ptr_test_support::del_stats;
using smart_ptr_test_support::derived;
using smart_ptr_test_support::tracked;

}

TEST(UniquePtrArray, default_construct)
{
  cxx14::unique_ptr<int[]> empty;
  EXPECT_EQ(static_cast<int*>(0), empty.get());
  EXPECT_FALSE(static_cast<bool>(empty));
  EXPECT_FALSE(empty ? true : false);
}

TEST(UniquePtrArray, pointer_construct_index_and_bool)
{
  array_element::reset();
  {
    cxx14::unique_ptr<array_element[]> p(new array_element[3]);
    ASSERT_NE(static_cast<array_element*>(0), p.get());
    EXPECT_TRUE(static_cast<bool>(p));
    EXPECT_EQ(0, p[0].value);
    p[1].value = 7;
    EXPECT_EQ(7, p[1].value);
    EXPECT_EQ(3, array_element::count().live);
    EXPECT_EQ(3, array_element::count().ctor);
  }
  EXPECT_EQ(0, array_element::count().live);
  EXPECT_EQ(3, array_element::count().dtor);
  EXPECT_TRUE(smart_ptr_test_support::array_balanced());
}

TEST(UniquePtrArray, pointer_with_deleter_and_get_deleter)
{
  del_stats stats;
  {
    cxx14::unique_ptr<int[], array_deleter<int> > p(
        new int[2], array_deleter<int>(&stats));
    p[0] = 1;
    p[1] = 2;
    EXPECT_EQ(1, p[0]);
    EXPECT_EQ(2, p[1]);
    array_deleter<int>& deleter = p.get_deleter();
    EXPECT_EQ(&stats, deleter.stats);
  }
  EXPECT_EQ(1, stats.calls);
  EXPECT_EQ(1, stats.nonnull_calls);
}

TEST(UniquePtrArray, tag_deleter_construction)
{
  del_stats stats;
  array_deleter<int> deleter(&stats);
  cxx14::unique_ptr<int[], array_deleter<int> > p(
      new int[2], cxx14::tag<array_deleter<int> >(deleter));
  p[0] = 8;
  EXPECT_EQ(8, p[0]);
  EXPECT_EQ(&stats, p.get_deleter().stats);
}

TEST(UniquePtrArray, move_construct_and_assign)
{
  del_stats stats;
  cxx14::unique_ptr<int[], array_deleter<int> > src(
      new int[2], array_deleter<int>(&stats));
  int* const raw = src.get();

  cxx14::unique_ptr<int[], array_deleter<int> > moved(cxx14::move(src));
  EXPECT_EQ(raw, moved.get());
  EXPECT_EQ(static_cast<int*>(0), src.get());
  EXPECT_EQ(&stats, moved.get_deleter().stats);

  cxx14::unique_ptr<int[], array_deleter<int> > target(
      new int[1], array_deleter<int>(&stats));
  target = cxx14::move(moved);
  EXPECT_EQ(raw, target.get());
  EXPECT_EQ(static_cast<int*>(0), moved.get());
  EXPECT_EQ(1, stats.calls);
}

TEST(UniquePtrArray, converting_move_preserves_array_delete)
{
  array_element::reset();
  {
    cxx14::unique_ptr<array_element[]> src(new array_element[2]);
    src[0].value = 3;
    src[1].value = 4;
    array_element* const raw = src.get();

    cxx14::unique_ptr<const array_element[]> converted(cxx14::move(src));
    EXPECT_EQ(static_cast<array_element*>(0), src.get());
    EXPECT_EQ(raw, converted.get());
    EXPECT_EQ(3, converted[0].value);
    EXPECT_EQ(4, converted[1].value);
  }
  EXPECT_EQ(0, array_element::count().live);
  EXPECT_EQ(2, array_element::count().dtor);
  EXPECT_TRUE(smart_ptr_test_support::array_balanced());

  cxx14::unique_ptr<array_element[]> src2(new array_element[1]);
  cxx14::unique_ptr<const array_element[]> assigned;
  assigned = cxx14::move(src2);
  EXPECT_EQ(static_cast<array_element*>(0), src2.get());
  ASSERT_NE(static_cast<const array_element*>(0), assigned.get());
}

TEST(UniquePtrArray, release_and_reset)
{
  del_stats stats;
  cxx14::unique_ptr<int[], array_deleter<int> > p(
      new int[1], array_deleter<int>(&stats));

  int* const raw = p.release();
  ASSERT_NE(static_cast<int*>(0), raw);
  EXPECT_EQ(static_cast<int*>(0), p.get());
  EXPECT_EQ(0, stats.calls);
  delete[] raw;

  p.reset(new int[2]);
  EXPECT_NE(static_cast<int*>(0), p.get());
  p.reset(new int[3]);
  EXPECT_EQ(1, stats.calls);

  p.reset();
  EXPECT_EQ(static_cast<int*>(0), p.get());
  EXPECT_EQ(2, stats.calls);

  p.reset(new int[4]);
  p.reset(0);
  EXPECT_EQ(static_cast<int*>(0), p.get());
  EXPECT_EQ(3, stats.calls);
}

TEST(UniquePtrArray, swap)
{
  del_stats stats_a;
  del_stats stats_b;
  cxx14::unique_ptr<int[], array_deleter<int> > a(
      new int[1], array_deleter<int>(&stats_a));
  cxx14::unique_ptr<int[], array_deleter<int> > b(
      new int[2], array_deleter<int>(&stats_b));
  int* const raw_a = a.get();
  int* const raw_b = b.get();

  a.swap(b);
  EXPECT_EQ(raw_b, a.get());
  EXPECT_EQ(raw_a, b.get());
  EXPECT_EQ(&stats_b, a.get_deleter().stats);
  EXPECT_EQ(&stats_a, b.get_deleter().stats);

  cxx14::swap(a, b);
  EXPECT_EQ(raw_a, a.get());
  EXPECT_EQ(raw_b, b.get());
  EXPECT_EQ(&stats_a, a.get_deleter().stats);
  EXPECT_EQ(&stats_b, b.get_deleter().stats);
}

TEST(UniquePtrArray, destructor_uses_delete_array)
{
  array_element::reset();
  {
    cxx14::unique_ptr<array_element[]> p(new array_element[4]);
    EXPECT_EQ(4, array_element::count().live);
  }
  EXPECT_EQ(0, array_element::count().live);
  EXPECT_EQ(4, array_element::count().dtor);
  EXPECT_TRUE(smart_ptr_test_support::array_balanced());

  del_stats stats;
  array_element::reset();
  {
    cxx14::unique_ptr<array_element[], array_deleter<array_element> > p(
        new array_element[2], array_deleter<array_element>(&stats));
    EXPECT_EQ(2, array_element::count().live);
  }
  EXPECT_EQ(0, array_element::count().live);
  EXPECT_EQ(2, array_element::count().dtor);
  EXPECT_EQ(1, stats.calls);
}

TEST(UniquePtrArray, default_delete_single_and_array)
{
  tracked::reset();
  {
    cxx14::default_delete<tracked> single;
    single(new tracked(5));
    EXPECT_EQ(0, tracked::count().live);
    EXPECT_EQ(1, tracked::count().dtor);
  }

  tracked::reset();
  {
    cxx14::default_delete<tracked[]> array;
    array(new tracked[3]);
    EXPECT_EQ(0, tracked::count().live);
    EXPECT_EQ(3, tracked::count().dtor);
  }

  cxx14::default_delete<derived> derived_deleter;
  cxx14::default_delete<base> base_deleter(derived_deleter);
  base* p = new derived(1);
  base_deleter(p);

  cxx14::default_delete<base> copied(base_deleter);
  cxx14::default_delete<base> assigned;
  assigned = copied;
  assigned(new base(2));
}

TEST(UniquePtrArray, make_unique_array_value_initializes)
{
  cxx14::unique_ptr<int[]> zeros(cxx14::make_unique<int[]>(4));
  ASSERT_NE(static_cast<int*>(0), zeros.get());
  EXPECT_EQ(0, zeros[0]);
  EXPECT_EQ(0, zeros[1]);
  EXPECT_EQ(0, zeros[2]);
  EXPECT_EQ(0, zeros[3]);

  array_element::reset();
  {
    cxx14::unique_ptr<array_element[]> p(cxx14::make_unique<array_element[]>(3));
    EXPECT_EQ(3, array_element::count().ctor);
    EXPECT_EQ(3, array_element::count().live);
    EXPECT_EQ(0, p[0].value);
    p[2].value = 9;
    EXPECT_EQ(9, p[2].value);
  }
  EXPECT_EQ(0, array_element::count().live);
  EXPECT_EQ(3, array_element::count().dtor);
  EXPECT_TRUE(smart_ptr_test_support::array_balanced());

  cxx14::unique_ptr<int[]> none(cxx14::make_unique<int[]>(0));
  EXPECT_NE(static_cast<int*>(0), none.get());
}
