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

using smart_ptr_test_support::alloc_stats;
using smart_ptr_test_support::many_args;
using smart_ptr_test_support::throwing_default;
using smart_ptr_test_support::tracked;
using smart_ptr_test_support::tracking_allocator;

template <cxx14::_Lock_policy Lp>
void check_lock_policy()
{
  typedef cxx14::__shared_ptr<tracked, Lp> shared_type;
  typedef cxx14::__weak_ptr<tracked, Lp> weak_type;

  tracked::reset();
  {
    shared_type p(new tracked(1));
    EXPECT_EQ(1L, p.use_count());
    ASSERT_NE(static_cast<tracked*>(0), p.get());
    EXPECT_TRUE(p ? true : false);
    EXPECT_EQ(1, p->value);

    weak_type w(p);
    EXPECT_FALSE(w.expired());
    EXPECT_EQ(1L, w.use_count());
    EXPECT_EQ(1L, p.use_count());

    {
      shared_type copied(p);
      EXPECT_EQ(2L, copied.use_count());
      EXPECT_EQ(p.get(), copied.get());
      EXPECT_EQ(1, tracked::count().live);
    }
    EXPECT_EQ(1L, p.use_count());
    EXPECT_EQ(1, tracked::count().live);

    shared_type locked = w.lock();
    ASSERT_NE(static_cast<tracked*>(0), locked.get());
    EXPECT_EQ(p.get(), locked.get());
    EXPECT_EQ(2L, p.use_count());

    locked.reset();
    p.reset();
    EXPECT_TRUE(w.expired());
    EXPECT_EQ(0L, w.use_count());
    shared_type empty_lock = w.lock();
    EXPECT_EQ(static_cast<tracked*>(0), empty_lock.get());
  }
  EXPECT_EQ(0, tracked::count().live);
  EXPECT_TRUE(smart_ptr_test_support::tracked_balanced());
}

template <cxx14::_Lock_policy Lp>
void check_internal_make_shared()
{
  cxx14::__shared_ptr<many_args, Lp> a0 = cxx14::__make_shared<many_args, Lp>();
  EXPECT_EQ(0, a0->arity);
  cxx14::__shared_ptr<many_args, Lp> a1 =
      cxx14::__make_shared<many_args, Lp>(1);
  EXPECT_EQ(1, a1->sum);
  cxx14::__shared_ptr<many_args, Lp> a2 =
      cxx14::__make_shared<many_args, Lp>(1, 2);
  EXPECT_EQ(3, a2->sum);
  cxx14::__shared_ptr<many_args, Lp> a3 =
      cxx14::__make_shared<many_args, Lp>(1, 2, 3);
  EXPECT_EQ(6, a3->sum);
  cxx14::__shared_ptr<many_args, Lp> a4 =
      cxx14::__make_shared<many_args, Lp>(1, 2, 3, 4);
  EXPECT_EQ(10, a4->sum);
  cxx14::__shared_ptr<many_args, Lp> a5 =
      cxx14::__make_shared<many_args, Lp>(1, 2, 3, 4, 5);
  EXPECT_EQ(15, a5->sum);
  cxx14::__shared_ptr<many_args, Lp> a6 =
      cxx14::__make_shared<many_args, Lp>(1, 2, 3, 4, 5, 6);
  EXPECT_EQ(21, a6->sum);
  cxx14::__shared_ptr<many_args, Lp> a7 =
      cxx14::__make_shared<many_args, Lp>(1, 2, 3, 4, 5, 6, 7);
  EXPECT_EQ(28, a7->sum);
  cxx14::__shared_ptr<many_args, Lp> a8 =
      cxx14::__make_shared<many_args, Lp>(1, 2, 3, 4, 5, 6, 7, 8);
  EXPECT_EQ(36, a8->sum);
  EXPECT_EQ(1L, a8.use_count());
}

template <cxx14::_Lock_policy Lp>
void check_internal_allocate_shared()
{
  alloc_stats s0;
  {
    cxx14::__shared_ptr<many_args, Lp> p =
        cxx14::__allocate_shared<many_args, Lp>(
            tracking_allocator<many_args>(&s0));
    EXPECT_EQ(0, p->arity);
  }
  EXPECT_EQ(1L, s0.allocate_calls);
  EXPECT_EQ(1L, s0.deallocate_calls);

  alloc_stats s1;
  {
    cxx14::__shared_ptr<many_args, Lp> p =
        cxx14::__allocate_shared<many_args, Lp>(
            tracking_allocator<many_args>(&s1), 1);
    EXPECT_EQ(1, p->sum);
  }
  EXPECT_EQ(1L, s1.allocate_calls);
  EXPECT_EQ(1L, s1.deallocate_calls);

  alloc_stats s5;
  cxx14::__shared_ptr<many_args, Lp> a5 =
      cxx14::__allocate_shared<many_args, Lp>(
          tracking_allocator<many_args>(&s5), 1, 2, 3, 4, 5);
  EXPECT_EQ(15, a5->sum);

  alloc_stats s6;
  cxx14::__shared_ptr<many_args, Lp> a6 =
      cxx14::__allocate_shared<many_args, Lp>(
          tracking_allocator<many_args>(&s6), 1, 2, 3, 4, 5, 6);
  EXPECT_EQ(21, a6->sum);

  alloc_stats s7;
  cxx14::__shared_ptr<many_args, Lp> a7 =
      cxx14::__allocate_shared<many_args, Lp>(
          tracking_allocator<many_args>(&s7), 1, 2, 3, 4, 5, 6, 7);
  EXPECT_EQ(28, a7->sum);

  alloc_stats s8;
  cxx14::__shared_ptr<many_args, Lp> a8 =
      cxx14::__allocate_shared<many_args, Lp>(
          tracking_allocator<many_args>(&s8), 1, 2, 3, 4, 5, 6, 7, 8);
  EXPECT_EQ(36, a8->sum);

  EXPECT_EQ(1L, s5.allocate_calls);
  EXPECT_EQ(1L, s6.allocate_calls);
  EXPECT_EQ(1L, s7.allocate_calls);
  EXPECT_EQ(1L, s8.allocate_calls);

  a5.reset();
  a6.reset();
  a7.reset();
  a8.reset();
  EXPECT_EQ(1L, s5.deallocate_calls);
  EXPECT_EQ(1L, s6.deallocate_calls);
  EXPECT_EQ(1L, s7.deallocate_calls);
  EXPECT_EQ(1L, s8.deallocate_calls);
}

template <cxx14::_Lock_policy Lp>
void check_internal_factory_exceptions()
{
  throwing_default::reset();
  bool threw = false;
  try
    {
      cxx14::__shared_ptr<throwing_default, Lp> p =
          cxx14::__make_shared<throwing_default, Lp>();
      (void)p;
    }
  catch (int code)
    {
      threw = (code == 31);
    }
  EXPECT_TRUE(threw);

  throwing_default::reset();
  threw = false;
  try
    {
      cxx14::__shared_ptr<throwing_default, Lp> p =
          cxx14::__make_shared<throwing_default, Lp>(1);
      (void)p;
    }
  catch (int code)
    {
      threw = (code == 32);
    }
  EXPECT_TRUE(threw);

  throwing_default::reset();
  threw = false;
  try
    {
      cxx14::__shared_ptr<throwing_default, Lp> p =
          cxx14::__make_shared<throwing_default, Lp>(1, 2);
      (void)p;
    }
  catch (int code)
    {
      threw = (code == 33);
    }
  EXPECT_TRUE(threw);

  throwing_default::reset();
  threw = false;
  try
    {
      cxx14::__shared_ptr<throwing_default, Lp> p =
          cxx14::__make_shared<throwing_default, Lp>(1, 2, 3);
      (void)p;
    }
  catch (int code)
    {
      threw = (code == 34);
    }
  EXPECT_TRUE(threw);

  throwing_default::reset();
  threw = false;
  try
    {
      cxx14::__shared_ptr<throwing_default, Lp> p =
          cxx14::__make_shared<throwing_default, Lp>(1, 2, 3, 4);
      (void)p;
    }
  catch (int code)
    {
      threw = (code == 35);
    }
  EXPECT_TRUE(threw);

  alloc_stats a0;
  throwing_default::reset();
  threw = false;
  try
    {
      cxx14::__shared_ptr<throwing_default, Lp> p =
          cxx14::__allocate_shared<throwing_default, Lp>(
              tracking_allocator<throwing_default>(&a0));
      (void)p;
    }
  catch (int code)
    {
      threw = (code == 31);
    }
  EXPECT_TRUE(threw);
  EXPECT_EQ(1L, a0.allocate_calls);
  EXPECT_EQ(1L, a0.deallocate_calls);

  alloc_stats a1;
  threw = false;
  try
    {
      cxx14::__shared_ptr<throwing_default, Lp> p =
          cxx14::__allocate_shared<throwing_default, Lp>(
              tracking_allocator<throwing_default>(&a1), 1);
      (void)p;
    }
  catch (int code)
    {
      threw = (code == 32);
    }
  EXPECT_TRUE(threw);
  EXPECT_EQ(1L, a1.deallocate_calls);

  alloc_stats a2;
  threw = false;
  try
    {
      cxx14::__shared_ptr<throwing_default, Lp> p =
          cxx14::__allocate_shared<throwing_default, Lp>(
              tracking_allocator<throwing_default>(&a2), 1, 2);
      (void)p;
    }
  catch (int code)
    {
      threw = (code == 33);
    }
  EXPECT_TRUE(threw);
  EXPECT_EQ(1L, a2.deallocate_calls);

  alloc_stats a3;
  threw = false;
  try
    {
      cxx14::__shared_ptr<throwing_default, Lp> p =
          cxx14::__allocate_shared<throwing_default, Lp>(
              tracking_allocator<throwing_default>(&a3), 1, 2, 3);
      (void)p;
    }
  catch (int code)
    {
      threw = (code == 34);
    }
  EXPECT_TRUE(threw);
  EXPECT_EQ(1L, a3.deallocate_calls);

  alloc_stats a4;
  threw = false;
  try
    {
      cxx14::__shared_ptr<throwing_default, Lp> p =
          cxx14::__allocate_shared<throwing_default, Lp>(
              tracking_allocator<throwing_default>(&a4), 1, 2, 3, 4);
      (void)p;
    }
  catch (int code)
    {
      threw = (code == 35);
    }
  EXPECT_TRUE(threw);
  EXPECT_EQ(1L, a4.deallocate_calls);
}

struct bare_counted_block : cxx14::_Sp_counted_base<cxx14::_S_atomic>
{
	static int& disposed()
	{
		static int n = 0;
		return n;
	}

	virtual void _M_dispose() throw() { ++disposed(); }
	virtual void* _M_get_deleter(const std::type_info&) throw() { return 0; }
};

}

TEST(SmartPtrAtomic, atomic_is_lock_free_false)
{
  cxx14::shared_ptr<int> sp(new int(1));
  EXPECT_FALSE(cxx14::atomic_is_lock_free(&sp));

  cxx14::__shared_ptr<int, cxx14::_S_atomic> internal(new int(2));
  EXPECT_FALSE(cxx14::atomic_is_lock_free(&internal));
}

TEST(SmartPtrAtomic, atomic_load_copies)
{
  cxx14::shared_ptr<tracked> sp(new tracked(3));
  EXPECT_EQ(1L, sp.use_count());
  {
    cxx14::shared_ptr<tracked> loaded = cxx14::atomic_load(&sp);
    EXPECT_EQ(sp.get(), loaded.get());
    EXPECT_EQ(2L, sp.use_count());
    EXPECT_EQ(2L, loaded.use_count());
    EXPECT_EQ(3, loaded->value);
  }
  EXPECT_EQ(1L, sp.use_count());

  cxx14::__shared_ptr<tracked, cxx14::_S_atomic> internal(new tracked(4));
  cxx14::__shared_ptr<tracked, cxx14::_S_atomic> loaded_internal =
      cxx14::atomic_load(&internal);
  EXPECT_EQ(internal.get(), loaded_internal.get());
  EXPECT_EQ(2L, internal.use_count());
}

TEST(SmartPtrAtomic, atomic_store_replaces_and_releases)
{
  tracked::reset();
  {
    cxx14::shared_ptr<tracked> target(new tracked(1));
    cxx14::shared_ptr<tracked> replacement(new tracked(2));
    EXPECT_EQ(2, tracked::count().live);

    cxx14::atomic_store(&target, replacement);
    EXPECT_EQ(replacement.get(), target.get());
    EXPECT_EQ(2L, target.use_count());
    EXPECT_EQ(1, tracked::count().live);
    EXPECT_EQ(2, target->value);
  }
  EXPECT_EQ(0, tracked::count().live);

  cxx14::__shared_ptr<int, cxx14::_S_atomic> internal(new int(5));
  cxx14::__shared_ptr<int, cxx14::_S_atomic> other(new int(6));
  cxx14::atomic_store(&internal, other);
  EXPECT_EQ(other.get(), internal.get());
  EXPECT_EQ(2L, internal.use_count());
}

TEST(SmartPtrAtomic, atomic_exchange_returns_old)
{
  tracked::reset();
  {
    cxx14::shared_ptr<tracked> target(new tracked(1));
    cxx14::shared_ptr<tracked> replacement(new tracked(2));
    cxx14::shared_ptr<tracked> previous = cxx14::atomic_exchange(
        &target, replacement);
    EXPECT_EQ(replacement.get(), target.get());
    ASSERT_NE(static_cast<tracked*>(0), previous.get());
    EXPECT_EQ(1, previous->value);
    EXPECT_EQ(2, target->value);
    EXPECT_EQ(2L, target.use_count());
    EXPECT_EQ(2, tracked::count().live);
    previous.reset();
    EXPECT_EQ(1, tracked::count().live);
  }
  EXPECT_EQ(0, tracked::count().live);

  cxx14::__shared_ptr<int, cxx14::_S_atomic> internal(new int(7));
  cxx14::__shared_ptr<int, cxx14::_S_atomic> replacement(new int(8));
  cxx14::__shared_ptr<int, cxx14::_S_atomic> old = cxx14::atomic_exchange(
      &internal, replacement);
  EXPECT_EQ(7, *old);
  EXPECT_EQ(8, *internal);
}

TEST(SmartPtrAtomic, atomic_compare_exchange_strong_semantics)
{
  cxx14::shared_ptr<int> target(new int(1));
  cxx14::shared_ptr<int> expected(target);
  cxx14::shared_ptr<int> desired(new int(2));

  const bool success = cxx14::atomic_compare_exchange_strong(
      &target, &expected, desired);
  EXPECT_TRUE(success);
  EXPECT_EQ(desired.get(), target.get());
  EXPECT_EQ(2, *target);
  EXPECT_EQ(1, *expected);
  EXPECT_EQ(2L, target.use_count());

  cxx14::shared_ptr<int> stale(new int(9));
  cxx14::shared_ptr<int> desired2(new int(3));
  const bool failed = cxx14::atomic_compare_exchange_strong(
      &target, &stale, desired2);
  EXPECT_FALSE(failed);
  EXPECT_EQ(desired.get(), target.get());
  EXPECT_EQ(desired.get(), stale.get());
  EXPECT_EQ(3, *desired2);
}

TEST(SmartPtrAtomic, atomic_compare_exchange_weak_semantics)
{
  cxx14::shared_ptr<int> target(new int(4));
  cxx14::shared_ptr<int> expected(target);
  cxx14::shared_ptr<int> desired(new int(5));
  EXPECT_TRUE(cxx14::atomic_compare_exchange_weak(&target, &expected, desired));
  EXPECT_EQ(desired.get(), target.get());

  cxx14::shared_ptr<int> stale(new int(6));
  cxx14::shared_ptr<int> desired2(new int(7));
  EXPECT_FALSE(cxx14::atomic_compare_exchange_weak(&target, &stale, desired2));
  EXPECT_EQ(desired.get(), stale.get());
  EXPECT_EQ(desired.get(), target.get());
}

TEST(SmartPtrAtomic, internal_shared_ptr_atomic_family)
{
  typedef cxx14::__shared_ptr<int, cxx14::_S_atomic> shared_type;
  shared_type target(new int(11));
  cxx14::atomic_store(&target, shared_type(new int(12)));
  EXPECT_EQ(12, *target);

  shared_type loaded = cxx14::atomic_load(&target);
  EXPECT_EQ(target.get(), loaded.get());
  EXPECT_EQ(2L, target.use_count());

  shared_type expected(target);
  shared_type desired(new int(13));
  EXPECT_TRUE(cxx14::atomic_compare_exchange_strong(
      &target, &expected, desired));
  EXPECT_EQ(13, *target);

  shared_type stale(new int(14));
  shared_type desired2(new int(15));
  EXPECT_FALSE(cxx14::atomic_compare_exchange_weak(
      &target, &stale, desired2));
  EXPECT_EQ(desired.get(), stale.get());
}

TEST(SmartPtrInternal, lock_policy_control_blocks)
{
  check_lock_policy<cxx14::_S_single>();
  check_lock_policy<cxx14::_S_mutex>();
  check_lock_policy<cxx14::_S_atomic>();
}

TEST(SmartPtrInternal, internal_make_and_allocate_shared)
{
  check_internal_make_shared<cxx14::_S_atomic>();
  check_internal_make_shared<cxx14::_S_mutex>();
  check_internal_allocate_shared<cxx14::_S_mutex>();
  check_internal_allocate_shared<cxx14::_S_atomic>();
}

TEST(SmartPtrInternal, internal_factory_ctor_throws)
{
  check_internal_factory_exceptions<cxx14::_S_atomic>();
  check_internal_factory_exceptions<cxx14::_S_single>();
}

TEST(SmartPtrInternal, sp_array_delete)
{
  cxx14::__sp_array_delete array_delete;

  tracked::reset();
  tracked* raw = new tracked[3];
  EXPECT_EQ(3, tracked::count().live);
  array_delete(raw);
  EXPECT_EQ(0, tracked::count().live);
  EXPECT_EQ(3, tracked::count().dtor);
  EXPECT_TRUE(smart_ptr_test_support::tracked_balanced());

  tracked::reset();
  {
    cxx14::shared_ptr<tracked[]> owned(new tracked[2]);
    EXPECT_EQ(2, tracked::count().live);
  }
  EXPECT_EQ(0, tracked::count().live);
  EXPECT_EQ(2, tracked::count().dtor);
}

TEST(SmartPtrInternal, control_block_default_destroy)
{
  bare_counted_block* block = new bare_counted_block();
  const int before = bare_counted_block::disposed();
  block->_M_release();
  EXPECT_EQ(before + 1, bare_counted_block::disposed());
}

TEST(SmartPtrInternal, bool_dummy_member_pointer_invocation)
{
  typedef cxx14::__shared_ptr<int, cxx14::_S_atomic> shared_type;
  typedef void (shared_type::*bool_type)() const;

  shared_type empty;
  shared_type nonnull(new int(3));
  bool_type empty_flag = empty;
  bool_type nonnull_flag = nonnull;
  EXPECT_EQ(static_cast<bool_type>(0), empty_flag);
  EXPECT_NE(static_cast<bool_type>(0), nonnull_flag);

  (nonnull.*nonnull_flag)();
  EXPECT_EQ(3, *nonnull);
  EXPECT_EQ(1L, nonnull.use_count());
}

TEST(SmartPtrInternal, single_policy_release_without_weak_refs)
{
  tracked::reset();
  {
    cxx14::__shared_ptr<tracked, cxx14::_S_single> a(new tracked(1));
    cxx14::__shared_ptr<tracked, cxx14::_S_single> b(a);
    EXPECT_EQ(2L, a.use_count());
    EXPECT_EQ(1, tracked::count().live);
  }
  EXPECT_EQ(0, tracked::count().live);
  EXPECT_EQ(1, tracked::count().dtor);

  tracked::reset();
  cxx14::__shared_ptr<tracked, cxx14::_S_single> single(new tracked(2));
  single.reset();
  EXPECT_EQ(0, tracked::count().live);
}

TEST(SmartPtrAtomic, compare_exchange_with_aliased_expected)
{
  cxx14::shared_ptr<int> target(new int(21));
  cxx14::shared_ptr<int> desired(new int(22));

  const bool success = cxx14::atomic_compare_exchange_strong(
      &target, &target, desired);
  EXPECT_TRUE(success);
  EXPECT_EQ(desired.get(), target.get());
  EXPECT_EQ(22, *target);

  cxx14::shared_ptr<int> stale(new int(23));
  cxx14::shared_ptr<int> current(target);
  const bool second = cxx14::atomic_compare_exchange_weak(
      &target, &target, stale);
  EXPECT_TRUE(second);
  EXPECT_EQ(stale.get(), target.get());
  EXPECT_NE(desired.get(), target.get());
  (void)current;
}

TEST(SmartPtrInternal, single_policy_multiple_weak_releases)
{
  typedef cxx14::__shared_ptr<tracked, cxx14::_S_single> shared_type;
  typedef cxx14::__weak_ptr<tracked, cxx14::_S_single> weak_type;

  tracked::reset();
  {
    shared_type owner(new tracked(1));
    {
      weak_type first(owner);
      weak_type second(owner);
      weak_type third(second);
      EXPECT_FALSE(first.expired());
      EXPECT_FALSE(third.expired());
    }
    owner.reset();
  }
  EXPECT_EQ(0, tracked::count().live);
  EXPECT_EQ(1, tracked::count().dtor);
}

TEST(SmartPtrAtomic, locker_distinct_keys_both_orders)
{
  const int slot_count = 24;
  cxx14::shared_ptr<int>* slots = new cxx14::shared_ptr<int>[slot_count];
  for (int i = 0; i < slot_count; ++i)
    slots[i] = cxx14::make_shared<int>(i);

  cxx14::shared_ptr<int> desired = cxx14::make_shared<int>(999);
  for (int i = 0; i < slot_count; ++i)
    {
      const int j = (i + 7) % slot_count;
      if (i == j)
        continue;
      cxx14::atomic_compare_exchange_strong(&slots[i], &slots[j], desired);
      cxx14::atomic_compare_exchange_strong(&slots[j], &slots[i], desired);
    }

  for (int i = 0; i < slot_count; ++i)
    EXPECT_NE(static_cast<int*>(0), slots[i].get());
  delete[] slots;
}

namespace
{

struct alias_holder
{
  int value;
  explicit alias_holder(int value_value) : value(value_value) { }
};

}

TEST(SmartPtrAtomic, compare_exchange_same_pointer_different_owners_fails)
{
  cxx14::shared_ptr<alias_holder> first(new alias_holder(1));
  cxx14::shared_ptr<alias_holder> second(new alias_holder(2));
  int shared_value = 5;
  cxx14::shared_ptr<int> desired(new int(9));
  cxx14::shared_ptr<int> left(first, &shared_value);
  cxx14::shared_ptr<int> right(second, &shared_value);
  EXPECT_TRUE(left.get() == right.get());
  EXPECT_TRUE(left.owner_before(right) != right.owner_before(left));
  EXPECT_FALSE(cxx14::atomic_compare_exchange_strong(&left, &right, desired));
  EXPECT_TRUE(left.get() == &shared_value);
  EXPECT_TRUE(right.get() == &shared_value);
  EXPECT_FALSE(left.owner_before(right));
  EXPECT_FALSE(right.owner_before(left));
  EXPECT_TRUE(left == right);

  cxx14::shared_ptr<int> swapped_left(first, &shared_value);
  cxx14::shared_ptr<int> swapped_right(second, &shared_value);
  EXPECT_FALSE(cxx14::atomic_compare_exchange_strong(
      &swapped_right, &swapped_left, desired));
  EXPECT_TRUE(swapped_left.get() == &shared_value);
  EXPECT_TRUE(swapped_right.get() == &shared_value);
  EXPECT_FALSE(swapped_left.owner_before(swapped_right));
  EXPECT_FALSE(swapped_right.owner_before(swapped_left));

  typedef cxx14::__shared_ptr<int, cxx14::_S_atomic> internal_shared;
  cxx14::__shared_ptr<alias_holder, cxx14::_S_atomic> internal_first(
      new alias_holder(3));
  cxx14::__shared_ptr<alias_holder, cxx14::_S_atomic> internal_second(
      new alias_holder(4));
  internal_shared internal_left(internal_first, &shared_value);
  internal_shared internal_right(internal_second, &shared_value);
  internal_shared internal_desired(new int(10));
  EXPECT_FALSE(cxx14::atomic_compare_exchange_strong(
      &internal_left, &internal_right, internal_desired));
  EXPECT_TRUE(internal_left.get() == &shared_value);
  EXPECT_TRUE(internal_right.get() == &shared_value);
  EXPECT_FALSE(internal_left.owner_before(internal_right));
  EXPECT_FALSE(internal_right.owner_before(internal_left));

  internal_shared internal_swapped_left(internal_first, &shared_value);
  internal_shared internal_swapped_right(internal_second, &shared_value);
  EXPECT_FALSE(cxx14::atomic_compare_exchange_strong(
      &internal_swapped_right, &internal_swapped_left, internal_desired));
  EXPECT_TRUE(internal_swapped_left.get() == &shared_value);
  EXPECT_TRUE(internal_swapped_right.get() == &shared_value);
  EXPECT_FALSE(internal_swapped_left.owner_before(internal_swapped_right));
  EXPECT_FALSE(internal_swapped_right.owner_before(internal_swapped_left));
}
