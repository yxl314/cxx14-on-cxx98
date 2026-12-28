// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/smart_ptr/smart_ptr.hpp>

namespace
{

struct base_obj
{
  int base_value;
  base_obj() : base_value(1) { }
  virtual ~base_obj() { }
};

struct derived_obj : base_obj
{
  int derived_value;
  derived_obj() : derived_value(2) { }
};

void take_bool(bool value)
{
  (void)value;
}

}

TEST(SmartPtrExplicit, ExplicitRawPointerAndNullConstruction)
{
  cxx14::unique_ptr<int> unique_int(new int(1));
  ASSERT_TRUE(unique_int.get() != 0);
  EXPECT_EQ(1, *unique_int);

  cxx14::unique_ptr<int> unique_null(0);
  EXPECT_EQ(static_cast<int *>(0), unique_null.get());

  cxx14::unique_ptr<int[]> unique_array(new int[2]());
  unique_array[0] = 4;
  EXPECT_EQ(4, unique_array[0]);
  cxx14::unique_ptr<int[]> unique_array_null(0);
  EXPECT_EQ(static_cast<int *>(0), unique_array_null.get());

  cxx14::shared_ptr<int> shared_int(new int(2));
  ASSERT_TRUE(shared_int.get() != 0);
  EXPECT_EQ(2, *shared_int);

  cxx14::shared_ptr<int> shared_null(0);
  EXPECT_EQ(static_cast<int *>(0), shared_null.get());
  EXPECT_EQ(0L, shared_null.use_count());
  cxx14::shared_ptr<int> shared_copy_init_null = 0;
  EXPECT_EQ(static_cast<int *>(0), shared_copy_init_null.get());
  EXPECT_EQ(0L, shared_copy_init_null.use_count());
}

TEST(SmartPtrExplicit, UniquePtrConvertingMoveAndConst)
{
  cxx14::unique_ptr<derived_obj> derived(new derived_obj);
  cxx14::unique_ptr<base_obj> base(cxx14::move(derived));
  EXPECT_EQ(static_cast<derived_obj *>(0), derived.get());
  ASSERT_TRUE(base.get() != 0);
  EXPECT_EQ(1, base->base_value);

  cxx14::unique_ptr<int> unique_int(new int(5));
  cxx14::unique_ptr<const int> unique_const(cxx14::move(unique_int));
  EXPECT_EQ(static_cast<int *>(0), unique_int.get());
  ASSERT_TRUE(unique_const.get() != 0);
  EXPECT_EQ(5, *unique_const);

  cxx14::unique_ptr<base_obj> moved(cxx14::move(base));
  EXPECT_EQ(static_cast<base_obj *>(0), base.get());
  ASSERT_TRUE(moved.get() != 0);
  cxx14::unique_ptr<base_obj> assigned;
  assigned = cxx14::move(moved);
  EXPECT_EQ(static_cast<base_obj *>(0), moved.get());
  ASSERT_TRUE(assigned.get() != 0);
}

TEST(SmartPtrExplicit, SharedPtrImplicitConstAndVoidConversions)
{
  cxx14::shared_ptr<derived_obj> derived(new derived_obj);
  cxx14::shared_ptr<base_obj> base = derived;
  EXPECT_EQ(2L, derived.use_count());
  ASSERT_TRUE(base.get() != 0);
  EXPECT_EQ(1, base->base_value);

  cxx14::shared_ptr<int> raw(new int(6));
  cxx14::shared_ptr<const int> const_shared = raw;
  EXPECT_EQ(raw.get(), const_shared.get());
  cxx14::shared_ptr<void> void_shared = raw;
  EXPECT_EQ(raw.get(), void_shared.get());
  EXPECT_EQ(3L, void_shared.use_count());

  cxx14::weak_ptr<const int> const_weak = raw;
  EXPECT_EQ(raw.get(), const_weak.lock().get());

  cxx14::shared_ptr<base_obj> moved = cxx14::move(base);
  EXPECT_EQ(static_cast<base_obj *>(0), base.get());
  ASSERT_TRUE(moved.get() != 0);
}

TEST(SmartPtrExplicit, WeakPtrFromSharedRvalueDoesNotConsumeSource)
{
  cxx14::shared_ptr<int> source(new int(10));
  cxx14::weak_ptr<int> from_copy_init = cxx14::move(source);
  EXPECT_EQ(1L, source.use_count());
  EXPECT_FALSE(from_copy_init.expired());
  {
    cxx14::shared_ptr<int> locked = from_copy_init.lock();
    ASSERT_TRUE(locked.get() != 0);
    EXPECT_EQ(10, *locked);
    EXPECT_EQ(2L, source.use_count());
  }
  EXPECT_EQ(1L, source.use_count());

  cxx14::shared_ptr<int> direct_source(new int(11));
  cxx14::weak_ptr<int> from_direct_init(cxx14::move(direct_source));
  EXPECT_EQ(1L, direct_source.use_count());
  EXPECT_EQ(11, *from_direct_init.lock());

  cxx14::weak_ptr<int> from_assignment;
  from_assignment = cxx14::move(direct_source);
  EXPECT_EQ(1L, direct_source.use_count());
  EXPECT_EQ(direct_source.get(), from_assignment.lock().get());

  cxx14::shared_ptr<derived_obj> derived(new derived_obj);
  cxx14::weak_ptr<base_obj> weak_base = cxx14::move(derived);
  EXPECT_EQ(1L, derived.use_count());
  ASSERT_TRUE(weak_base.lock().get() != 0);
  EXPECT_EQ(1, weak_base.lock()->base_value);
  cxx14::weak_ptr<base_obj> weak_base_assigned;
  weak_base_assigned = cxx14::move(derived);
  EXPECT_EQ(1L, derived.use_count());
  EXPECT_EQ(static_cast<base_obj *>(derived.get()), weak_base_assigned.lock().get());

  cxx14::shared_ptr<int> gone(new int(12));
  cxx14::weak_ptr<int> weak_gone = cxx14::move(gone);
  EXPECT_EQ(1L, gone.use_count());
  gone.reset();
  EXPECT_TRUE(weak_gone.expired());
  EXPECT_EQ(0L, weak_gone.use_count());
}

TEST(SmartPtrExplicit, SharedPtrFromWeakRvalueKeepsWeakUnchanged)
{
  cxx14::shared_ptr<int> owner(new int(20));
  cxx14::weak_ptr<int> weak(owner);
  cxx14::shared_ptr<int> locked(cxx14::move(weak));
  ASSERT_TRUE(locked.get() != 0);
  EXPECT_EQ(20, *locked);
  EXPECT_EQ(2L, owner.use_count());
  EXPECT_EQ(owner.get(), weak.lock().get());
  EXPECT_EQ(2L, owner.use_count());

  cxx14::shared_ptr<derived_obj> derived(new derived_obj);
  cxx14::weak_ptr<derived_obj> weak_derived(derived);
  cxx14::shared_ptr<base_obj> base(cxx14::move(weak_derived));
  ASSERT_TRUE(base.get() != 0);
  EXPECT_EQ(1, base->base_value);
  EXPECT_EQ(2L, derived.use_count());
  EXPECT_EQ(derived.get(), weak_derived.lock().get());

  cxx14::shared_ptr<int> mutable_owner(new int(21));
  cxx14::weak_ptr<int> mutable_weak(mutable_owner);
  cxx14::shared_ptr<const int> const_locked(cxx14::move(mutable_weak));
  ASSERT_TRUE(const_locked.get() != 0);
  EXPECT_EQ(21, *const_locked);

  cxx14::shared_ptr<int> gone(new int(22));
  cxx14::weak_ptr<int> weak_gone(gone);
  gone.reset();
  bool threw = false;
  try
    {
      cxx14::shared_ptr<int> bad(cxx14::move(weak_gone));
      (void)bad;
    }
  catch (const cxx14::bad_weak_ptr &)
    {
      threw = true;
    }
  EXPECT_TRUE(threw);
  EXPECT_TRUE(weak_gone.expired());
}

TEST(SmartPtrExplicit, SafeBoolContextsAndDocumentedCopyInitBoundary)
{
  cxx14::unique_ptr<int> unique_present(new int(1));
  cxx14::unique_ptr<int> unique_empty;
  cxx14::shared_ptr<int> shared_present(new int(2));
  cxx14::shared_ptr<int> shared_empty;

  EXPECT_TRUE(static_cast<bool>(unique_present));
  EXPECT_FALSE(static_cast<bool>(unique_empty));
  EXPECT_TRUE(static_cast<bool>(shared_present));
  EXPECT_FALSE(static_cast<bool>(shared_empty));

  bool direct_unique(unique_present);
  bool direct_shared(shared_present);
  EXPECT_TRUE(direct_unique);
  EXPECT_TRUE(direct_shared);

  const bool logical_context = unique_present && !unique_empty;
  EXPECT_TRUE(logical_context);
  EXPECT_EQ(1, unique_present ? 1 : 0);
  EXPECT_EQ(0, unique_empty ? 1 : 0);
  EXPECT_TRUE(!!shared_present);
  EXPECT_FALSE(!!shared_empty);

  bool copy_init_unique = unique_present;
  bool copy_init_shared = shared_present;
  EXPECT_TRUE(copy_init_unique);
  EXPECT_TRUE(copy_init_shared);
  take_bool(unique_present);
}

TEST(SmartPtrExplicit, UniquePtrMoveOnlyFormsAndCopyInitBoundary)
{
  cxx14::unique_ptr<int> source(new int(40));
  cxx14::unique_ptr<int> moved(cxx14::move(source));
  EXPECT_EQ(static_cast<int *>(0), source.get());
  ASSERT_TRUE(moved.get() != 0);
  EXPECT_EQ(40, *moved);

  cxx14::unique_ptr<int> from_factory(cxx14::make_unique<int>(41));
  ASSERT_TRUE(from_factory.get() != 0);
  EXPECT_EQ(41, *from_factory);

  cxx14::unique_ptr<int> assigned;
  assigned = cxx14::make_unique<int>(42);
  ASSERT_TRUE(assigned.get() != 0);
  EXPECT_EQ(42, *assigned);

  cxx14::unique_ptr<derived_obj> derived(new derived_obj);
  cxx14::unique_ptr<base_obj> base(cxx14::move(derived));
  EXPECT_EQ(static_cast<derived_obj *>(0), derived.get());
  ASSERT_TRUE(base.get() != 0);
  EXPECT_EQ(1, base->base_value);
}

TEST(SmartPtrExplicit, SmartPtrConversionInterop)
{
  cxx14::shared_ptr<base_obj> from_factory = cxx14::make_unique<derived_obj>();
  ASSERT_TRUE(from_factory.get() != 0);
  EXPECT_EQ(1L, from_factory.use_count());
  EXPECT_EQ(1, from_factory->base_value);

  cxx14::unique_ptr<derived_obj> unique(new derived_obj);
  cxx14::shared_ptr<base_obj> from_unique = cxx14::move(unique);
  EXPECT_EQ(static_cast<derived_obj *>(0), unique.get());
  ASSERT_TRUE(from_unique.get() != 0);

  cxx14::shared_ptr<int> assigned;
  assigned = cxx14::make_unique<int>(50);
  ASSERT_TRUE(assigned.get() != 0);
  EXPECT_EQ(50, *assigned);

  cxx14::shared_ptr<int> shared_factory_owner = cxx14::make_shared<int>(51);
  cxx14::weak_ptr<int> from_shared_factory(shared_factory_owner);
  EXPECT_EQ(51, *from_shared_factory.lock());
  EXPECT_EQ(1L, shared_factory_owner.use_count());

  cxx14::shared_ptr<base_obj> weak_owner = cxx14::make_shared<derived_obj>();
  cxx14::weak_ptr<base_obj> weak_from_factory(weak_owner);
  cxx14::shared_ptr<base_obj> weak_locked = weak_from_factory.lock();
  EXPECT_EQ(weak_owner.get(), weak_locked.get());
  EXPECT_EQ(2L, weak_owner.use_count());

  cxx14::shared_ptr<int> owner(new int(52));
  cxx14::weak_ptr<int> weak(owner);
  cxx14::shared_ptr<int> direct(weak);
  ASSERT_TRUE(direct.get() != 0);
  EXPECT_EQ(52, *direct);
  EXPECT_EQ(2L, owner.use_count());
}

TEST(SmartPtrExplicit, DefaultDeleteImplicitConversionAndCall)
{
  cxx14::default_delete<base_obj> base_deleter =
      cxx14::default_delete<derived_obj>();
  base_obj *base_pointer = new derived_obj;
  base_deleter(base_pointer);

  cxx14::default_delete<int> int_deleter;
  int *int_pointer = new int(3);
  int_deleter(int_pointer);

  cxx14::default_delete<int> int_deleter_copy(int_deleter);
  int_deleter_copy = int_deleter;

  cxx14::unique_ptr<base_obj> owned(new derived_obj);
  ASSERT_TRUE(owned.get() != 0);
  EXPECT_EQ(1, owned->base_value);
}

TEST(SmartPtrExplicit, PointerCastFamilyExplicit)
{
  cxx14::shared_ptr<derived_obj> derived(new derived_obj);
  cxx14::shared_ptr<base_obj> base = cxx14::static_pointer_cast<base_obj>(derived);
  EXPECT_EQ(2L, derived.use_count());
  ASSERT_TRUE(base.get() != 0);

  cxx14::shared_ptr<base_obj> owner(new derived_obj);
  cxx14::shared_ptr<derived_obj> back =
      cxx14::dynamic_pointer_cast<derived_obj>(owner);
  ASSERT_TRUE(back.get() != 0);
  EXPECT_EQ(2L, owner.use_count());

  cxx14::shared_ptr<const int> const_shared(new int(30));
  cxx14::shared_ptr<int> mutable_shared =
      cxx14::const_pointer_cast<int>(const_shared);
  ASSERT_TRUE(mutable_shared.get() != 0);
  EXPECT_EQ(30, *mutable_shared);
  EXPECT_EQ(2L, const_shared.use_count());
}
