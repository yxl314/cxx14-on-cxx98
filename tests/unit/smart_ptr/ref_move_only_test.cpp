// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/smart_ptr/smart_ptr.hpp>

#include "unit/smart_ptr/support_smart_ptr_types.hpp"

namespace
{

using smart_ptr_test_support::base;
using smart_ptr_test_support::del_stats;
using smart_ptr_test_support::derived;
using smart_ptr_test_support::int_deleter;
using smart_ptr_test_support::tracked;

}

TEST(RefMoveOnly, RvalueUniquePtrMemberInvocation)
{
  int* released = cxx14::unique_ptr<int>(new int(1)).release();
  ASSERT_TRUE(released != 0);
  EXPECT_EQ(1, *released);
  delete released;

  EXPECT_EQ(2, *cxx14::unique_ptr<int>(new int(2)).get());
  EXPECT_EQ(3, *cxx14::unique_ptr<int>(new int(3)));

  EXPECT_TRUE(cxx14::unique_ptr<int>(new int(4)) ? true : false);
  EXPECT_FALSE(!cxx14::unique_ptr<int>(new int(5)));

  cxx14::unique_ptr<int> other(new int(6));
  cxx14::unique_ptr<int>(new int(7)).swap(other);
  EXPECT_EQ(7, *other);

  cxx14::unique_ptr<int>(new int(8)).reset();
  cxx14::default_delete<int>& deleter =
      cxx14::unique_ptr<int>(new int(9)).get_deleter();
  (void)deleter;

  tracked::reset();
  {
    cxx14::unique_ptr<tracked> temporary(new tracked(10));
    EXPECT_EQ(1, tracked::count().live);
    EXPECT_TRUE(temporary.get() != 0);
  }
  EXPECT_EQ(0, tracked::count().live);
  EXPECT_EQ(1, tracked::count().ctor);
  EXPECT_EQ(1, tracked::count().dtor);
}

TEST(RefMoveOnly, RvalueSharedAndWeakPtrMemberInvocation)
{
  EXPECT_EQ(1L, cxx14::shared_ptr<int>(new int(1)).use_count());
  EXPECT_FALSE(cxx14::shared_ptr<int>(new int(2)).owner_before(
      cxx14::shared_ptr<int>()));
  EXPECT_TRUE(cxx14::shared_ptr<int>(new int(3)) ? true : false);

  EXPECT_EQ(4, *cxx14::shared_ptr<int>(new int(4)).get());
  EXPECT_EQ(5, *cxx14::shared_ptr<int>(new int(5)));

  cxx14::shared_ptr<int> other(new int(6));
  cxx14::shared_ptr<int>(new int(7)).swap(other);
  EXPECT_EQ(7, *other);

  cxx14::shared_ptr<int>(new int(8)).reset();

  cxx14::shared_ptr<int> owner(new int(9));
  cxx14::weak_ptr<int> weak(owner);
  EXPECT_EQ(1L, cxx14::weak_ptr<int>(weak).use_count());
  EXPECT_FALSE(cxx14::weak_ptr<int>(weak).expired());
  EXPECT_TRUE(cxx14::weak_ptr<int>(weak).lock().get() != 0);
  EXPECT_FALSE(cxx14::weak_ptr<int>(weak).owner_before(cxx14::weak_ptr<int>()));
  cxx14::weak_ptr<int>(weak).reset();
}

TEST(RefMoveOnly, MoveConstructorAndAssignmentFromTag)
{
  tracked::reset();
  {
    cxx14::unique_ptr<tracked> source(new tracked(1));
    cxx14::unique_ptr<tracked> target(cxx14::move(source));
    EXPECT_TRUE(source.get() == 0);
    ASSERT_TRUE(target.get() != 0);
    EXPECT_EQ(1, target->value);
    EXPECT_EQ(1, tracked::count().live);

    cxx14::unique_ptr<tracked> assigned(new tracked(2));
    EXPECT_EQ(2, tracked::count().live);
    assigned = cxx14::move(target);
    EXPECT_TRUE(target.get() == 0);
    EXPECT_EQ(1, tracked::count().live);
    EXPECT_EQ(1, assigned->value);
  }
  EXPECT_EQ(0, tracked::count().live);
  EXPECT_EQ(tracked::count().ctor, tracked::count().dtor);

  {
    cxx14::unique_ptr<derived> source(new derived(3));
    cxx14::unique_ptr<base> target(cxx14::move(source));
    EXPECT_TRUE(source.get() == 0);
    ASSERT_TRUE(target.get() != 0);
    EXPECT_EQ(3, target->base_value);
  }

  {
    cxx14::shared_ptr<derived> source(new derived(4));
    cxx14::shared_ptr<base> target(cxx14::move(source));
    EXPECT_TRUE(source.get() == 0);
    EXPECT_EQ(1L, target.use_count());
    EXPECT_EQ(4, target->base_value);

    cxx14::shared_ptr<base> assigned;
    assigned = cxx14::move(target);
    EXPECT_TRUE(target.get() == 0);
    EXPECT_EQ(1L, assigned.use_count());
  }

  {
    cxx14::unique_ptr<derived> source(new derived(5));
    cxx14::shared_ptr<base> target(cxx14::move(source));
    EXPECT_TRUE(source.get() == 0);
    EXPECT_EQ(1L, target.use_count());
    EXPECT_EQ(5, target->base_value);
  }

  {
    cxx14::shared_ptr<int> owner(new int(6));
    cxx14::weak_ptr<int> source(owner);
    cxx14::weak_ptr<int> target(cxx14::move(source));
    EXPECT_TRUE(source.expired());
    EXPECT_EQ(1L, target.use_count());
    cxx14::weak_ptr<int> assigned;
    assigned = cxx14::move(target);
    EXPECT_TRUE(target.expired());
    EXPECT_EQ(1L, assigned.use_count());
  }
}

TEST(RefMoveOnly, MoveOnlyFactoryCarrierResults)
{
  cxx14::unique_ptr<int> owner(cxx14::make_unique<int>(1));
  ASSERT_TRUE(owner.get() != 0);
  EXPECT_EQ(1, *owner);

  owner = cxx14::make_unique<int>(2);
  EXPECT_EQ(2, *owner);

  cxx14::unique_ptr<int> moved_owner(cxx14::move(cxx14::make_unique<int>(3)));
  ASSERT_TRUE(moved_owner.get() != 0);
  EXPECT_EQ(3, *moved_owner);

  cxx14::shared_ptr<int> shared_owner(cxx14::make_unique<int>(4));
  EXPECT_EQ(1L, shared_owner.use_count());
  EXPECT_EQ(4, *shared_owner);

  cxx14::shared_ptr<int> moved_shared(
      cxx14::move(cxx14::make_unique<int>(5)));
  EXPECT_EQ(1L, moved_shared.use_count());
  EXPECT_EQ(5, *moved_shared);

  cxx14::rvalue<cxx14::unique_ptr<int> > carried = cxx14::make_unique<int>(6);
  ASSERT_FALSE(carried.empty());
  cxx14::rvalue<cxx14::unique_ptr<int> > second = carried;
  EXPECT_TRUE(carried.empty());
  ASSERT_FALSE(second.empty());
  cxx14::unique_ptr<int> consumed(second);
  ASSERT_TRUE(consumed.get() != 0);
  EXPECT_EQ(6, *consumed);
}

TEST(RefMoveOnly, CarrierCopyIsTransferNotDuplicate)
{
  tracked::reset();
  {
    cxx14::unique_ptr<tracked> source(new tracked(7));
    cxx14::rvalue<cxx14::unique_ptr<tracked> > first(cxx14::move(source));
    EXPECT_TRUE(source.get() == 0);
    EXPECT_FALSE(first.empty());

    cxx14::rvalue<cxx14::unique_ptr<tracked> > second(first);
    EXPECT_TRUE(first.empty());
    EXPECT_FALSE(second.empty());
    EXPECT_EQ(1, tracked::count().live);

    cxx14::rvalue<cxx14::unique_ptr<tracked> > third(second);
    EXPECT_TRUE(second.empty());
    EXPECT_FALSE(third.empty());
    EXPECT_EQ(1, tracked::count().live);

    cxx14::unique_ptr<tracked> another(new tracked(8));
    cxx14::rvalue<cxx14::unique_ptr<tracked> > fresh(cxx14::move(another));
    EXPECT_EQ(2, tracked::count().live);
    third = fresh;
    EXPECT_TRUE(fresh.empty());
    EXPECT_FALSE(third.empty());
    EXPECT_EQ(1, tracked::count().live);

    cxx14::unique_ptr<tracked> target(third);
    EXPECT_EQ(8, target->value);
    EXPECT_EQ(1, tracked::count().live);
  }
  EXPECT_EQ(0, tracked::count().live);
  EXPECT_EQ(tracked::count().ctor, tracked::count().dtor);
}

TEST(RefMoveOnly, TagDeferredTransferLeavesCarrierShell)
{
  tracked::reset();
  {
    cxx14::unique_ptr<tracked> source(new tracked(9));
    cxx14::rvalue<cxx14::unique_ptr<tracked> > carrier(cxx14::move(source));
    cxx14::rvalue<cxx14::unique_ptr<tracked> > deferred(cxx14::move(carrier));
    EXPECT_FALSE(carrier.empty());
    EXPECT_FALSE(deferred.empty());
    EXPECT_EQ(1, tracked::count().live);

    cxx14::unique_ptr<tracked> target(deferred);
    ASSERT_TRUE(target.get() != 0);
    EXPECT_EQ(9, target->value);
    EXPECT_EQ(1, tracked::count().live);
  }
  EXPECT_EQ(0, tracked::count().live);
  EXPECT_EQ(tracked::count().ctor, tracked::count().dtor);
}

TEST(RefMoveOnly, TagBorrowSemanticsForRvalueInvocation)
{
  cxx14::unique_ptr<int> owner(new int(8));
  cxx14::unique_ptr<int>& borrowed = cxx14::move(owner).get();
  EXPECT_TRUE(&borrowed == &owner);
  EXPECT_EQ(8, *borrowed);
  EXPECT_TRUE(owner.get() != 0);

  cxx14::tag<cxx14::unique_ptr<int> > doubled =
      cxx14::move(cxx14::move(owner));
  EXPECT_TRUE(&doubled.get() == &owner);

  cxx14::shared_ptr<int> shared_owner(new int(9));
  cxx14::shared_ptr<int>& borrowed_shared = cxx14::move(shared_owner).get();
  EXPECT_TRUE(&borrowed_shared == &shared_owner);
  EXPECT_EQ(9, *borrowed_shared);

  cxx14::unique_ptr<int> target(cxx14::move(owner));
  EXPECT_TRUE(owner.get() == 0);
  EXPECT_EQ(8, *target);
}

TEST(RefMoveOnly, RvalueOperandComparisons)
{
  cxx14::unique_ptr<int> one(new int(1));
  EXPECT_TRUE(one != 0);
  cxx14::unique_ptr<int> two(new int(2));
  EXPECT_FALSE(two == 0);
  cxx14::shared_ptr<int> three(new int(3));
  EXPECT_TRUE(three != 0);
  cxx14::shared_ptr<int> four(new int(4));
  EXPECT_FALSE(four == 0);

  cxx14::unique_ptr<int> owned(new int(5));
  cxx14::unique_ptr<int> other_owned(new int(5));
  EXPECT_FALSE(owned == other_owned);
  cxx14::shared_ptr<int> shared(new int(6));
  cxx14::shared_ptr<int> other_shared(new int(6));
  EXPECT_FALSE(shared == other_shared);
}

TEST(RefMoveOnly, MoveOnlyCarrierWithStatefulDeleter)
{
  del_stats stats;
  cxx14::unique_ptr<int, int_deleter> source(new int(11), int_deleter(&stats));
  cxx14::unique_ptr<int, int_deleter> target(cxx14::move(source));
  EXPECT_TRUE(source.get() == 0);
  ASSERT_TRUE(target.get() != 0);
  EXPECT_EQ(11, *target);
  EXPECT_EQ(&stats, target.get_deleter().stats);

  cxx14::unique_ptr<int, int_deleter> assigned(new int(12), int_deleter(&stats));
  assigned = cxx14::move(target);
  EXPECT_TRUE(target.get() == 0);
  EXPECT_EQ(11, *assigned);
  EXPECT_EQ(1, stats.calls);
}
