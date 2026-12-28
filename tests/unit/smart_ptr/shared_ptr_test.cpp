// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/smart_ptr/smart_ptr.hpp>
#include <cxx14/move/move.hpp>

#include "unit/smart_ptr/support_smart_ptr_types.hpp"

#include <new>

bool& allocation_failure_armed();

namespace
{

using smart_ptr_test_support::array_element;
using smart_ptr_test_support::del_stats;
using smart_ptr_test_support::int_deleter;
using smart_ptr_test_support::base;
using smart_ptr_test_support::derived;
using smart_ptr_test_support::tracked;

}

TEST(SharedPtr, default_construct)
{
  cxx14::shared_ptr<int> empty;
  EXPECT_EQ(0L, empty.use_count());
  EXPECT_EQ(static_cast<int*>(0), empty.get());
  EXPECT_FALSE(static_cast<bool>(empty));
  EXPECT_FALSE(empty ? true : false);

  cxx14::shared_ptr<tracked> empty_tracked;
  EXPECT_EQ(0L, empty_tracked.use_count());
}

TEST(SharedPtr, raw_pointer_construct)
{
  cxx14::shared_ptr<int> p(new int(5));
  EXPECT_EQ(1L, p.use_count());
  ASSERT_NE(static_cast<int*>(0), p.get());
  EXPECT_EQ(5, *p);
  EXPECT_TRUE(static_cast<bool>(p));

  cxx14::shared_ptr<int> from_nullptr(0);
  EXPECT_EQ(0L, from_nullptr.use_count());
  EXPECT_EQ(static_cast<int*>(0), from_nullptr.get());
}

TEST(SharedPtr, void_element_type_from_conversion)
{
  cxx14::shared_ptr<int> source(new int(9));
  cxx14::shared_ptr<void> as_void(source);
  EXPECT_EQ(source.get(), as_void.get());
  EXPECT_EQ(2L, source.use_count());
  EXPECT_EQ(2L, as_void.use_count());
  EXPECT_TRUE(static_cast<bool>(as_void));

  cxx14::shared_ptr<const void> as_const_void(source);
  EXPECT_EQ(source.get(), as_const_void.get());
  EXPECT_EQ(3L, source.use_count());

  as_void.reset();
  as_const_void.reset();
  EXPECT_EQ(1L, source.use_count());
  EXPECT_EQ(9, *source);
}

TEST(SharedPtr, array_element_type_uses_delete_array)
{
  array_element::reset();
  {
    cxx14::shared_ptr<array_element[]> p(new array_element[3]);
    EXPECT_EQ(3, array_element::count().live);
    p.get()[0].value = 11;
    EXPECT_EQ(11, p.get()[0].value);
    EXPECT_EQ(1L, p.use_count());
  }
  EXPECT_EQ(0, array_element::count().live);
  EXPECT_EQ(3, array_element::count().dtor);
  EXPECT_TRUE(smart_ptr_test_support::array_balanced());

  array_element::reset();
  {
    cxx14::shared_ptr<array_element[]> first(new array_element[2]);
    {
      cxx14::shared_ptr<array_element[]> second(first);
      EXPECT_EQ(2L, first.use_count());
      EXPECT_EQ(2, array_element::count().live);
    }
    EXPECT_EQ(1L, first.use_count());
    EXPECT_EQ(2, array_element::count().live);
  }
  EXPECT_EQ(0, array_element::count().live);
  EXPECT_EQ(2, array_element::count().dtor);
}

TEST(SharedPtr, int_array_pointer_construct)
{
  cxx14::shared_ptr<int[]> p(new int[4]);
  ASSERT_NE(static_cast<int*>(0), p.get());
  EXPECT_EQ(1L, p.use_count());
  p.get()[0] = 3;
  p.get()[3] = 4;
  EXPECT_EQ(3, p.get()[0]);
  EXPECT_EQ(4, p.get()[3]);
}

TEST(SharedPtr, copy_construct_and_assign)
{
  tracked::reset();
  {
    cxx14::shared_ptr<tracked> first(new tracked(1));
    EXPECT_EQ(1L, first.use_count());

    cxx14::shared_ptr<tracked> second(first);
    EXPECT_EQ(2L, first.use_count());
    EXPECT_EQ(2L, second.use_count());
    EXPECT_EQ(first.get(), second.get());

    cxx14::shared_ptr<tracked> third;
    third = second;
    EXPECT_EQ(3L, first.use_count());
    EXPECT_EQ(first.get(), third.get());
    EXPECT_EQ(1, tracked::count().live);

    second.reset();
    EXPECT_EQ(2L, first.use_count());
    EXPECT_EQ(1, tracked::count().live);
  }
  EXPECT_EQ(0, tracked::count().live);
  EXPECT_EQ(1, tracked::count().dtor);
  EXPECT_TRUE(smart_ptr_test_support::tracked_balanced());
}

TEST(SharedPtr, move_construct_and_assign)
{
  cxx14::shared_ptr<tracked> source(new tracked(2));
  tracked* const raw = source.get();

  cxx14::shared_ptr<tracked> moved(cxx14::move(source));
  EXPECT_EQ(0L, source.use_count());
  EXPECT_EQ(static_cast<tracked*>(0), source.get());
  EXPECT_EQ(raw, moved.get());
  EXPECT_EQ(1L, moved.use_count());

  cxx14::shared_ptr<tracked> target(new tracked(3));
  target = cxx14::move(moved);
  EXPECT_EQ(0L, moved.use_count());
  EXPECT_EQ(raw, target.get());
  EXPECT_EQ(1L, target.use_count());
  EXPECT_EQ(1, tracked::count().live);
  target.reset();
  EXPECT_EQ(0, tracked::count().live);
}

TEST(SharedPtr, converting_construct_and_assign)
{
  cxx14::shared_ptr<derived> source(new derived(6));
  derived* const raw_derived = source.get();
  base* const raw_base = raw_derived;

  cxx14::shared_ptr<base> as_base(source);
  EXPECT_EQ(raw_base, as_base.get());
  EXPECT_EQ(raw_derived, source.get());
  EXPECT_EQ(2L, source.use_count());
  EXPECT_EQ(6, as_base->base_value);
  EXPECT_EQ(2, as_base->kind());

  cxx14::shared_ptr<base> assigned;
  assigned = source;
  EXPECT_EQ(raw_base, assigned.get());
  EXPECT_EQ(3L, source.use_count());

  cxx14::shared_ptr<base> moved(cxx14::move(source));
  EXPECT_EQ(0L, source.use_count());
  EXPECT_EQ(raw_base, moved.get());
}

TEST(SharedPtr, unique_ptr_interop)
{
  tracked::reset();
  {
    cxx14::unique_ptr<tracked> up(new tracked(8));
    tracked* const raw = up.get();
    cxx14::shared_ptr<tracked> sp(cxx14::move(up));
    EXPECT_EQ(static_cast<tracked*>(0), up.get());
    EXPECT_EQ(raw, sp.get());
    EXPECT_EQ(1L, sp.use_count());
    EXPECT_EQ(8, sp->value);
    EXPECT_EQ(1, tracked::count().live);
  }
  EXPECT_EQ(0, tracked::count().live);
  EXPECT_EQ(1, tracked::count().dtor);
  EXPECT_TRUE(smart_ptr_test_support::tracked_balanced());

  cxx14::unique_ptr<tracked> empty_up;
  cxx14::shared_ptr<tracked> from_empty(cxx14::move(empty_up));
  EXPECT_EQ(static_cast<tracked*>(0), from_empty.get());
  EXPECT_EQ(0L, from_empty.use_count());
}

TEST(SharedPtr, unique_ptr_array_interop)
{
  array_element::reset();
  {
    cxx14::unique_ptr<array_element[]> up(new array_element[3]);
    EXPECT_EQ(3, array_element::count().live);
    cxx14::shared_ptr<array_element[]> sp(cxx14::move(up));
    EXPECT_EQ(static_cast<array_element*>(0), up.get());
    EXPECT_EQ(1L, sp.use_count());
    EXPECT_EQ(3, array_element::count().live);
    sp.get()[0].value = 5;
    EXPECT_EQ(5, sp.get()[0].value);
  }
  EXPECT_EQ(0, array_element::count().live);
  EXPECT_EQ(3, array_element::count().dtor);
  EXPECT_TRUE(smart_ptr_test_support::array_balanced());
}

TEST(SharedPtr, unique_ptr_reference_deleter_interop)
{
  del_stats stats;
  {
    int_deleter deleter(&stats);
    cxx14::unique_ptr<int, int_deleter&> up(new int(9), deleter);
    cxx14::shared_ptr<int> sp(cxx14::move(up));
    EXPECT_EQ(static_cast<int*>(0), up.get());
    EXPECT_EQ(1L, sp.use_count());
    EXPECT_EQ(9, *sp);
    EXPECT_EQ(0, stats.calls);
  }
  EXPECT_EQ(1, stats.calls);
  EXPECT_EQ(1, stats.nonnull_calls);
}

TEST(SharedPtr, aliasing_construct)
{
  cxx14::shared_ptr<tracked> owner(new tracked(17));
  tracked* const raw_owner = owner.get();
  const int* const raw_value = &owner->value;

  cxx14::shared_ptr<int> alias(owner, &owner->value);
  EXPECT_EQ(raw_value, alias.get());
  EXPECT_EQ(raw_owner, owner.get());
  EXPECT_EQ(2L, owner.use_count());
  EXPECT_EQ(2L, alias.use_count());
  EXPECT_EQ(17, *alias);

  cxx14::shared_ptr<int> empty_alias(owner, static_cast<int*>(0));
  EXPECT_EQ(static_cast<int*>(0), empty_alias.get());
  EXPECT_EQ(3L, empty_alias.use_count());
  EXPECT_FALSE(static_cast<bool>(empty_alias));

  empty_alias.reset();
  alias.reset();
  EXPECT_EQ(1L, owner.use_count());
  EXPECT_EQ(17, owner->value);
}

TEST(SharedPtr, aliasing_keeps_owner_alive)
{
  tracked::reset();
  cxx14::shared_ptr<int> alias;
  {
    cxx14::shared_ptr<tracked> owner(new tracked(23));
    alias = cxx14::shared_ptr<int>(owner, &owner->value);
    EXPECT_EQ(23, *alias);
    EXPECT_EQ(2L, owner.use_count());
  }
  EXPECT_EQ(1, tracked::count().live);
  EXPECT_EQ(23, *alias);
  alias.reset();
  EXPECT_EQ(0, tracked::count().live);
  EXPECT_EQ(1, tracked::count().dtor);
}

TEST(SharedPtr, reset_series)
{
  tracked::reset();
  {
    cxx14::shared_ptr<tracked> p(new tracked(1));
    EXPECT_EQ(1L, p.use_count());

    cxx14::shared_ptr<tracked> keep(p);
    p.reset();
    EXPECT_EQ(0L, p.use_count());
    EXPECT_EQ(1L, keep.use_count());
    EXPECT_EQ(1, tracked::count().live);

    p.reset(new tracked(2));
    EXPECT_EQ(1L, p.use_count());
    EXPECT_NE(keep.get(), p.get());
    EXPECT_EQ(2, tracked::count().live);

    p.reset();
    EXPECT_EQ(1, tracked::count().live);
    EXPECT_EQ(1L, keep.use_count());
  }
  EXPECT_EQ(0, tracked::count().live);
  EXPECT_TRUE(smart_ptr_test_support::tracked_balanced());
}

TEST(SharedPtr, destructor_releases_last_owner)
{
  tracked::reset();
  {
    cxx14::shared_ptr<tracked> a(new tracked(1));
    cxx14::shared_ptr<tracked> b(a);
    EXPECT_EQ(1, tracked::count().live);
    EXPECT_EQ(2L, a.use_count());
  }
  EXPECT_EQ(0, tracked::count().live);
  EXPECT_EQ(1, tracked::count().dtor);
  EXPECT_TRUE(smart_ptr_test_support::tracked_balanced());
}

TEST(SharedPtr, observers)
{
  cxx14::shared_ptr<tracked> p(new tracked(29));
  ASSERT_NE(static_cast<tracked*>(0), p.get());
  EXPECT_EQ(29, p.get()->value);
  EXPECT_EQ(29, p->value);
  EXPECT_EQ(29, (*p).value);
  EXPECT_TRUE(static_cast<bool>(p));
  EXPECT_FALSE(!p);
  EXPECT_EQ(1L, p.use_count());

  cxx14::shared_ptr<tracked> copy(p);
  EXPECT_EQ(2L, p.use_count());
  copy.reset();
  EXPECT_EQ(1L, p.use_count());
}

TEST(SharedPtr, raw_pointer_construct_bad_alloc_releases_pointer)
{
  tracked::reset();
  tracked* raw = new tracked(1);
  EXPECT_EQ(1, tracked::count().live);

  allocation_failure_armed() = true;
  bool threw = false;
  try
    {
      cxx14::shared_ptr<tracked> p(raw);
      (void)p;
    }
  catch (const std::bad_alloc&)
    {
      threw = true;
    }
  allocation_failure_armed() = false;

  EXPECT_TRUE(threw);
  EXPECT_EQ(0, tracked::count().live);
  EXPECT_EQ(1, tracked::count().dtor);
  EXPECT_TRUE(smart_ptr_test_support::tracked_balanced());

  cxx14::shared_ptr<tracked> good(new tracked(2));
  EXPECT_EQ(1L, good.use_count());
  EXPECT_EQ(2, good->value);
}

TEST(SharedPtr, copy_assign_overwrites_existing_owner)
{
  tracked::reset();
  {
    cxx14::shared_ptr<tracked> target(new tracked(1));
    cxx14::shared_ptr<tracked> source(new tracked(2));
    EXPECT_EQ(2, tracked::count().live);

    target = source;
    EXPECT_EQ(source.get(), target.get());
    EXPECT_EQ(2L, source.use_count());
    EXPECT_EQ(2L, target.use_count());
    EXPECT_EQ(1, tracked::count().live);
    EXPECT_EQ(2, target->value);
  }
  EXPECT_EQ(0, tracked::count().live);
  EXPECT_TRUE(smart_ptr_test_support::tracked_balanced());
}

TEST(SharedPtr, empty_copy_and_assign)
{
  cxx14::shared_ptr<int> empty;
  cxx14::shared_ptr<int> copy(empty);
  EXPECT_EQ(0L, copy.use_count());
  EXPECT_EQ(static_cast<int*>(0), copy.get());

  cxx14::shared_ptr<int> assigned;
  assigned = empty;
  EXPECT_EQ(0L, assigned.use_count());

  tracked::reset();
  {
    cxx14::shared_ptr<tracked> target(new tracked(3));
    cxx14::shared_ptr<tracked> empty_tracked;
    target = empty_tracked;
    EXPECT_EQ(0L, target.use_count());
    EXPECT_EQ(0, tracked::count().live);
    EXPECT_EQ(1, tracked::count().dtor);
  }

  empty = assigned;
  EXPECT_EQ(0L, empty.use_count());
}
