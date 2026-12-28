// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/smart_ptr/smart_ptr.hpp>

#include "unit/smart_ptr/support_smart_ptr_types.hpp"

#include <exception>

namespace
{

using smart_ptr_test_support::esft_owner;
using smart_ptr_test_support::int_deleter;

}

TEST(SmartPtrSpecialMembers, UniquePtrMoveOnlyThroughTag)
{
  cxx14::unique_ptr<int> empty;
  EXPECT_EQ(static_cast<int*>(0), empty.get());

  cxx14::unique_ptr<int> source(new int(1));
  cxx14::unique_ptr<int> moved(cxx14::move(source));
  EXPECT_EQ(static_cast<int*>(0), source.get());
  ASSERT_TRUE(moved.get() != 0);
  EXPECT_EQ(1, *moved);

  cxx14::unique_ptr<int> assigned;
  assigned = cxx14::move(moved);
  EXPECT_EQ(static_cast<int*>(0), moved.get());
  ASSERT_TRUE(assigned.get() != 0);
  EXPECT_EQ(1, *assigned);

  cxx14::unique_ptr<int[]> array_source(new int[2]());
  cxx14::unique_ptr<int[]> array_moved(cxx14::move(array_source));
  EXPECT_EQ(static_cast<int*>(0), array_source.get());
  ASSERT_TRUE(array_moved.get() != 0);
  array_moved[1] = 7;
  EXPECT_EQ(7, array_moved[1]);
}

TEST(SmartPtrSpecialMembers, DefaultDeleteSpecialMembers)
{
  cxx14::default_delete<int> first;
  cxx14::default_delete<int> second(first);
  second = first;

  const cxx14::default_delete<const int> converted(first);
  (void)converted;

  int* pointer = new int(3);
  second(pointer);

  cxx14::unique_ptr<int> default_deleter_owner(new int(4));
  const cxx14::default_delete<int>& deleter =
      default_deleter_owner.get_deleter();
  (void)deleter;

  cxx14::unique_ptr<int, int_deleter> custom(new int(5));
  EXPECT_EQ(5, *custom);
}

TEST(SmartPtrSpecialMembers, SharedPtrDefaultedCopyAndMove)
{
  cxx14::shared_ptr<int> empty;
  EXPECT_EQ(static_cast<int*>(0), empty.get());
  EXPECT_EQ(0L, empty.use_count());

  cxx14::shared_ptr<int> source(new int(1));
  EXPECT_EQ(1L, source.use_count());

  cxx14::shared_ptr<int> copied(source);
  EXPECT_EQ(2L, source.use_count());
  EXPECT_EQ(source.get(), copied.get());

  cxx14::shared_ptr<int> assigned;
  assigned = copied;
  EXPECT_EQ(3L, source.use_count());
  EXPECT_EQ(source.get(), assigned.get());

  cxx14::shared_ptr<int> moved(cxx14::move(source));
  EXPECT_EQ(static_cast<int*>(0), source.get());
  EXPECT_EQ(3L, moved.use_count());
}

TEST(SmartPtrSpecialMembers, WeakPtrDefaultedSpecialMembers)
{
  cxx14::weak_ptr<int> empty;
  EXPECT_TRUE(empty.expired());
  EXPECT_EQ(0L, empty.use_count());

  cxx14::shared_ptr<int> owner(new int(2));
  cxx14::weak_ptr<int> from_shared(owner);
  cxx14::weak_ptr<int> copied(from_shared);
  cxx14::weak_ptr<int> assigned;
  assigned = copied;
  EXPECT_EQ(1L, copied.use_count());
  EXPECT_EQ(1L, assigned.use_count());
  EXPECT_EQ(owner.get(), assigned.lock().get());

  cxx14::weak_ptr<int> assigned_from_shared;
  assigned_from_shared = owner;
  EXPECT_EQ(owner.get(), assigned_from_shared.lock().get());

  owner.reset();
  EXPECT_TRUE(copied.expired());
  EXPECT_TRUE(assigned.expired());
}

TEST(SmartPtrSpecialMembers, BadWeakPtrSpecialMembers)
{
  const cxx14::bad_weak_ptr error = cxx14::bad_weak_ptr();
  cxx14::bad_weak_ptr copied(error);
  cxx14::bad_weak_ptr assigned;
  assigned = copied;
  EXPECT_TRUE(error.what() != 0);
  EXPECT_TRUE(*error.what() != '\0');

  bool caught = false;
  try
    {
      throw error;
    }
  catch (const std::exception& exception)
    {
      caught = true;
      EXPECT_TRUE(exception.what() != 0);
    }
  EXPECT_TRUE(caught);
}

TEST(SmartPtrSpecialMembers, EnableSharedFromThisProtectedMembers)
{
  cxx14::shared_ptr<esft_owner> owner = cxx14::make_shared<esft_owner>(3);
  cxx14::shared_ptr<esft_owner> from_this = owner->shared_from_this();
  EXPECT_EQ(owner.get(), from_this.get());

  esft_owner stack_like(4);
  esft_owner stack_copy(stack_like);
  EXPECT_EQ(4, stack_copy.value);

  cxx14::shared_ptr<esft_owner> raw_owner(new esft_owner(5));
  cxx14::shared_ptr<esft_owner> raw_from_this = raw_owner->shared_from_this();
  EXPECT_EQ(raw_owner.get(), raw_from_this.get());
}

TEST(SmartPtrSpecialMembers, AtomicOperationsStillWorkAfterLockerSeal)
{
  const cxx14::shared_ptr<int> source(new int(6));
  EXPECT_FALSE(cxx14::atomic_is_lock_free(&source));

  cxx14::shared_ptr<int> loaded = cxx14::atomic_load(&source);
  EXPECT_EQ(source.get(), loaded.get());
  EXPECT_EQ(2L, source.use_count());

  cxx14::shared_ptr<int> target(new int(7));
  cxx14::atomic_store(&target, loaded);
  EXPECT_EQ(source.get(), target.get());

  cxx14::shared_ptr<int> previous = cxx14::atomic_exchange(&target, loaded);
  EXPECT_EQ(source.get(), target.get());
  EXPECT_EQ(source.get(), previous.get());

  cxx14::shared_ptr<int> expected(source);
  cxx14::shared_ptr<int> desired(new int(8));
  EXPECT_TRUE(cxx14::atomic_compare_exchange_strong(&target, &expected, desired));
  EXPECT_EQ(desired.get(), target.get());
}

TEST(SmartPtrSpecialMembers, UniquePtrMoveTransfersDeleter)
{
  smart_ptr_test_support::del_stats stats;
  cxx14::unique_ptr<int, int_deleter> source(new int(9), int_deleter(&stats));
  cxx14::unique_ptr<int, int_deleter> target(cxx14::move(source));
  EXPECT_EQ(static_cast<int*>(0), source.get());
  ASSERT_TRUE(target.get() != 0);
  EXPECT_EQ(9, *target);
  EXPECT_EQ(&stats, target.get_deleter().stats);

  target.reset();
  EXPECT_EQ(1, stats.calls);
  EXPECT_EQ(1, stats.nonnull_calls);
}
