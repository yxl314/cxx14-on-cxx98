// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/smart_ptr/smart_ptr.hpp>
#include <cxx14/move/move.hpp>

#include "unit/smart_ptr/support_smart_ptr_types.hpp"

#include <exception>

namespace
{

using smart_ptr_test_support::alloc_stats;
using smart_ptr_test_support::base;
using smart_ptr_test_support::derived;
using smart_ptr_test_support::esft_owner;
using smart_ptr_test_support::tracking_allocator;
using smart_ptr_test_support::tracked;

}

TEST(WeakPtr, default_construct_and_reset)
{
  cxx14::weak_ptr<int> empty;
  EXPECT_TRUE(empty.expired());
  EXPECT_EQ(0L, empty.use_count());
  EXPECT_EQ(static_cast<int*>(0), empty.lock().get());

  empty.reset();
  EXPECT_TRUE(empty.expired());
}

TEST(WeakPtr, construct_from_shared_and_weak)
{
  cxx14::shared_ptr<tracked> sp(new tracked(1));
  EXPECT_EQ(1L, sp.use_count());

  cxx14::weak_ptr<tracked> w(sp);
  EXPECT_EQ(1L, sp.use_count());
  EXPECT_EQ(1L, w.use_count());
  EXPECT_FALSE(w.expired());

  cxx14::weak_ptr<tracked> copy(w);
  EXPECT_EQ(1L, sp.use_count());
  EXPECT_EQ(1L, w.use_count());

  sp.reset();
  EXPECT_TRUE(w.expired());
  EXPECT_TRUE(copy.expired());
  EXPECT_EQ(0L, w.use_count());
}

TEST(WeakPtr, assignment_and_swap)
{
  cxx14::shared_ptr<tracked> first(new tracked(2));
  cxx14::shared_ptr<tracked> second(new tracked(3));
  cxx14::weak_ptr<tracked> a;
  cxx14::weak_ptr<tracked> b;

  a = first;
  EXPECT_FALSE(a.expired());
  EXPECT_EQ(1L, first.use_count());

  b = a;
  EXPECT_EQ(1L, first.use_count());
  EXPECT_EQ(1L, b.use_count());

  b = second;
  EXPECT_FALSE(b.expired());
  EXPECT_EQ(1L, second.use_count());

  cxx14::weak_ptr<tracked> moved_source(second);
  EXPECT_FALSE(moved_source.expired());
  a = cxx14::move(moved_source);
  EXPECT_TRUE(moved_source.expired());
  EXPECT_FALSE(a.expired());
  EXPECT_EQ(second.get(), a.lock().get());

  b = first;
  a.swap(b);
  EXPECT_EQ(first.get(), a.lock().get());
  EXPECT_EQ(second.get(), b.lock().get());

  cxx14::swap(a, b);
  EXPECT_EQ(second.get(), a.lock().get());
  EXPECT_EQ(first.get(), b.lock().get());
}

TEST(WeakPtr, tag_move_construct)
{
  cxx14::shared_ptr<tracked> sp(new tracked(4));
  cxx14::weak_ptr<tracked> source(sp);
  EXPECT_EQ(1L, sp.use_count());

  cxx14::weak_ptr<tracked> target(cxx14::move(source));
  EXPECT_TRUE(source.expired());
  EXPECT_FALSE(target.expired());
  EXPECT_EQ(1L, sp.use_count());
  EXPECT_EQ(sp.get(), target.lock().get());

  cxx14::shared_ptr<derived> sd(new derived(5));
  cxx14::weak_ptr<derived> wd(sd);
  cxx14::weak_ptr<base> wb(cxx14::move(wd));
  EXPECT_TRUE(wd.expired());
  cxx14::shared_ptr<base> locked = wb.lock();
  ASSERT_NE(static_cast<base*>(0), locked.get());
  EXPECT_EQ(5, locked->base_value);
  EXPECT_EQ(2, locked->kind());
}

TEST(WeakPtr, lock_semantics)
{
  cxx14::weak_ptr<tracked> w;
  {
    cxx14::shared_ptr<tracked> sp(new tracked(6));
    w = sp;
    EXPECT_EQ(1L, sp.use_count());
    {
      cxx14::shared_ptr<tracked> locked = w.lock();
      ASSERT_NE(static_cast<tracked*>(0), locked.get());
      EXPECT_EQ(sp.get(), locked.get());
      EXPECT_EQ(2L, sp.use_count());
      EXPECT_EQ(6, locked->value);
    }
    EXPECT_EQ(1L, sp.use_count());
  }
  EXPECT_TRUE(w.expired());
  cxx14::shared_ptr<tracked> expired = w.lock();
  EXPECT_EQ(static_cast<tracked*>(0), expired.get());
  EXPECT_EQ(0L, expired.use_count());
}

TEST(WeakPtr, expired_count_and_owner_before)
{
  cxx14::shared_ptr<int> sp(new int(1));
  cxx14::weak_ptr<int> w(sp);
  EXPECT_FALSE(w.expired());
  EXPECT_EQ(1L, w.use_count());

  cxx14::weak_ptr<int> same(sp);
  EXPECT_EQ(1L, same.use_count());
  EXPECT_FALSE(w.owner_before(same));
  EXPECT_FALSE(same.owner_before(w));

  cxx14::shared_ptr<int> other(new int(2));
  cxx14::weak_ptr<int> different(other);
  EXPECT_EQ(w.owner_before(different), !different.owner_before(w));

  EXPECT_FALSE(w.owner_before(sp));
  EXPECT_FALSE(sp.owner_before(w));
  EXPECT_EQ(sp.owner_before(other), w.owner_before(different));

  sp.reset();
  EXPECT_TRUE(w.expired());
  EXPECT_EQ(0L, w.use_count());
}

TEST(WeakPtr, weak_count_keeps_control_block_alive)
{
  alloc_stats stats;
  cxx14::weak_ptr<int> w;
  {
    cxx14::shared_ptr<int> sp = cxx14::allocate_shared<int>(
        tracking_allocator<int>(&stats), 8);
    w = sp;
    EXPECT_EQ(1L, stats.allocate_calls);
    EXPECT_EQ(0L, stats.deallocate_calls);
  }
  EXPECT_TRUE(w.expired());
  EXPECT_EQ(0L, stats.deallocate_calls);

  {
    cxx14::shared_ptr<int> relocked = w.lock();
    EXPECT_EQ(static_cast<int*>(0), relocked.get());
  }
  w.reset();
  EXPECT_EQ(1L, stats.deallocate_calls);
}

TEST(WeakPtr, shared_from_weak)
{
  cxx14::weak_ptr<tracked> w;
  {
    cxx14::shared_ptr<tracked> sp(new tracked(7));
    w = sp;
    EXPECT_EQ(1L, sp.use_count());
    cxx14::shared_ptr<tracked> revived(w);
    EXPECT_EQ(sp.get(), revived.get());
    EXPECT_EQ(2L, sp.use_count());
    EXPECT_EQ(2L, revived.use_count());
  }
  EXPECT_TRUE(w.expired());

  bool threw = false;
  try
    {
      cxx14::shared_ptr<tracked> should_throw(w);
      (void)should_throw;
    }
  catch (const cxx14::bad_weak_ptr&)
    {
      threw = true;
    }
  EXPECT_TRUE(threw);
}

TEST(WeakPtr, enable_shared_from_this_make_shared)
{
  cxx14::shared_ptr<esft_owner> owner = cxx14::make_shared<esft_owner>(3);
  EXPECT_EQ(1L, owner.use_count());

  cxx14::shared_ptr<esft_owner> from_this = owner->shared_from_this();
  EXPECT_EQ(owner.get(), from_this.get());
  EXPECT_EQ(2L, owner.use_count());
  EXPECT_EQ(2L, from_this.use_count());
  EXPECT_EQ(3, from_this->value);

  from_this.reset();
  EXPECT_EQ(1L, owner.use_count());
}

TEST(WeakPtr, enable_shared_from_this_raw_and_const)
{
  cxx14::shared_ptr<esft_owner> owner(new esft_owner(9));
  cxx14::shared_ptr<esft_owner> from_this = owner->shared_from_this();
  EXPECT_EQ(owner.get(), from_this.get());
  EXPECT_EQ(2L, owner.use_count());

  const cxx14::shared_ptr<esft_owner>& const_owner = owner;
  cxx14::shared_ptr<const esft_owner> from_const =
      const_owner->shared_from_this();
  EXPECT_EQ(const_cast<const esft_owner*>(owner.get()), from_const.get());
  EXPECT_EQ(3L, owner.use_count());
  EXPECT_EQ(9, from_const->value);
}

TEST(WeakPtr, enable_shared_from_this_null_raw_pointer)
{
  cxx14::shared_ptr<esft_owner> empty((esft_owner*)0);
  EXPECT_EQ(static_cast<esft_owner*>(0), empty.get());
  EXPECT_FALSE(static_cast<bool>(empty));
}

TEST(WeakPtr, unowned_shared_from_this_throws_bad_weak_ptr)
{
  esft_owner stack_object(1);
  bool threw = false;
  try
    {
      cxx14::shared_ptr<esft_owner> p = stack_object.shared_from_this();
      (void)p;
    }
  catch (const cxx14::bad_weak_ptr&)
    {
      threw = true;
    }
  EXPECT_TRUE(threw);
}

TEST(WeakPtr, bad_weak_ptr_type)
{
  cxx14::bad_weak_ptr exception;
  const std::exception& as_std_exception = exception;
  const char* what = as_std_exception.what();
  ASSERT_NE(static_cast<const char*>(0), what);
  EXPECT_NE(0, static_cast<int>(*what));

  cxx14::bad_weak_ptr copy(exception);
  EXPECT_NE(static_cast<const char*>(0), copy.what());

  bool caught = false;
  try
    {
      throw cxx14::bad_weak_ptr();
    }
  catch (const std::exception&)
    {
      caught = true;
    }
  EXPECT_TRUE(caught);
}

TEST(WeakPtr, cross_type_assignment_overwrites_existing)
{
  cxx14::shared_ptr<derived> sd(new derived(11));
  cxx14::shared_ptr<base> sb(new base(12));
  cxx14::weak_ptr<derived> wd(sd);
  cxx14::weak_ptr<base> wb(sb);

  EXPECT_FALSE(wb.expired());
  wb = wd;
  ASSERT_NE(static_cast<base*>(0), wb.lock().get());
  EXPECT_EQ(11, wb.lock()->base_value);

  cxx14::weak_ptr<derived> wd2(sd);
  cxx14::weak_ptr<derived> wd3(wd);
  wd3 = wd2;
  EXPECT_EQ(sd.get(), wd3.lock().get());

  sb.reset();
  EXPECT_FALSE(wb.expired());
  sd.reset();
  EXPECT_TRUE(wb.expired());
}

TEST(WeakPtr, empty_copy_assign_and_tag_move)
{
  cxx14::weak_ptr<int> empty;
  cxx14::weak_ptr<int> copy(empty);
  EXPECT_TRUE(copy.expired());
  EXPECT_EQ(0L, copy.use_count());

  cxx14::weak_ptr<int> other;
  other = empty;
  EXPECT_TRUE(other.expired());

  other = cxx14::move(empty);
  EXPECT_TRUE(other.expired());
  EXPECT_TRUE(empty.expired());

  cxx14::shared_ptr<int> no_owner;
  cxx14::weak_ptr<int> from_shared(no_owner);
  EXPECT_TRUE(from_shared.expired());
  from_shared = no_owner;
  EXPECT_TRUE(from_shared.expired());

  cxx14::shared_ptr<int> sp(new int(1));
  cxx14::weak_ptr<int> alive(sp);
  EXPECT_FALSE(alive.expired());
  alive = cxx14::weak_ptr<int>();
  EXPECT_TRUE(alive.expired());
  sp.reset();
}
