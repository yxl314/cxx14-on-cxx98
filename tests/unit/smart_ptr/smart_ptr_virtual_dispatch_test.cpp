// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/smart_ptr/smart_ptr.hpp>

#include <cstddef>
#include <exception>

#include <gtest/gtest.h>

namespace
{

int g_base_alive = 0;
int g_derived_alive = 0;
int g_derived_dtors = 0;

void ResetPolyCounters()
{
  g_base_alive = 0;
  g_derived_alive = 0;
  g_derived_dtors = 0;
}

bool SameText(char const* lhs, char const* rhs)
{
  if (lhs == 0 || rhs == 0)
    return false;
  while (*lhs != '\0' && *lhs == *rhs)
    {
      ++lhs;
      ++rhs;
    }
  return *lhs == *rhs;
}

struct PolyBase
{
  int id;
  explicit PolyBase(int v = 0) : id(v) { ++g_base_alive; }
  virtual ~PolyBase() { --g_base_alive; }
  virtual int kind() const { return 1; }
  int base_value() const { return id; }
};

struct PolyDerived : public PolyBase
{
  int extra;
  explicit PolyDerived(int v, int e = 0) : PolyBase(v), extra(e) { ++g_derived_alive; }
  ~PolyDerived()
  {
    --g_derived_alive;
    ++g_derived_dtors;
  }
  int kind() const { return 2; }
  int derived_value() const { return extra; }
};

struct MoreDerived : public PolyDerived
{
  explicit MoreDerived(int v) : PolyDerived(v, 1) { }
  int kind() const { return 3; }
};

struct TrackedBadWeak : public cxx14::bad_weak_ptr
{
  static int alive;
  static int dtor_calls;
  TrackedBadWeak() { ++alive; }
  ~TrackedBadWeak() throw()
  {
    --alive;
    ++dtor_calls;
  }
  char const* what() const throw() { return "tracked_bad_weak"; }
};

int TrackedBadWeak::alive = 0;
int TrackedBadWeak::dtor_calls = 0;

struct EsftOwner : public cxx14::enable_shared_from_this<EsftOwner>
{
  int value;
  explicit EsftOwner(int v) : value(v) { }
};

TEST(SmartPtrVirtualDispatch, SharedPtrPolymorphicDeleteAndDispatch)
{
  ResetPolyCounters();
  {
    cxx14::shared_ptr<PolyBase> p(new PolyDerived(5, 50));
    ASSERT_TRUE(p.get() != 0);
    EXPECT_EQ(2, p->kind());
    EXPECT_EQ(5, p->base_value());
    EXPECT_EQ(5, p->id);
    EXPECT_EQ(1, g_base_alive);
    EXPECT_EQ(1, g_derived_alive);
    EXPECT_EQ(0, g_derived_dtors);
  }
  EXPECT_EQ(0, g_base_alive);
  EXPECT_EQ(0, g_derived_alive);
  EXPECT_EQ(1, g_derived_dtors);

  ResetPolyCounters();
  {
    cxx14::shared_ptr<PolyDerived> d =
        cxx14::allocate_shared<PolyDerived>(cxx14::allocator<PolyDerived>(), 7, 70);
    cxx14::shared_ptr<PolyBase> p(d);
    ASSERT_TRUE(p.get() != 0);
    EXPECT_EQ(2, p->kind());
    EXPECT_EQ(7, p->base_value());
    EXPECT_EQ(2L, p.use_count());
  }
  EXPECT_EQ(0, g_base_alive);
  EXPECT_EQ(0, g_derived_alive);
  EXPECT_EQ(1, g_derived_dtors);

  ResetPolyCounters();
  {
    cxx14::shared_ptr<PolyDerived> d = cxx14::make_shared<PolyDerived>(13, 130);
    cxx14::shared_ptr<PolyBase> p(d);
    EXPECT_EQ(2, p->kind());
    EXPECT_EQ(13, p->base_value());
    EXPECT_EQ(2L, p.use_count());
  }
  EXPECT_EQ(0, g_base_alive);
  EXPECT_EQ(0, g_derived_alive);
  EXPECT_EQ(1, g_derived_dtors);

  ResetPolyCounters();
  {
    cxx14::shared_ptr<PolyBase> p(new MoreDerived(2));
    EXPECT_EQ(3, p->kind());
    EXPECT_EQ(2, p->base_value());
  }
  EXPECT_EQ(0, g_base_alive);
  EXPECT_EQ(0, g_derived_alive);
  EXPECT_EQ(1, g_derived_dtors);
}

TEST(SmartPtrVirtualDispatch, UniquePtrPolymorphicDeleteAndConvertingMove)
{
  ResetPolyCounters();
  {
    cxx14::unique_ptr<PolyBase> p(new PolyDerived(9, 90));
    ASSERT_TRUE(p.get() != 0);
    EXPECT_EQ(2, p->kind());
    EXPECT_EQ(9, p->base_value());
    EXPECT_EQ(1, g_base_alive);
    EXPECT_EQ(1, g_derived_alive);
    EXPECT_EQ(0, g_derived_dtors);
  }
  EXPECT_EQ(0, g_base_alive);
  EXPECT_EQ(0, g_derived_alive);
  EXPECT_EQ(1, g_derived_dtors);

  ResetPolyCounters();
  {
    cxx14::unique_ptr<PolyDerived> d(new PolyDerived(11, 110));
    cxx14::unique_ptr<PolyBase> p(cxx14::move(d));
    EXPECT_TRUE(d.get() == 0);
    ASSERT_TRUE(p.get() != 0);
    EXPECT_EQ(2, p->kind());
    EXPECT_EQ(11, p->base_value());
  }
  EXPECT_EQ(0, g_base_alive);
  EXPECT_EQ(0, g_derived_alive);
  EXPECT_EQ(1, g_derived_dtors);

  ResetPolyCounters();
  {
    cxx14::unique_ptr<PolyBase> p(new PolyDerived(15, 150));
    cxx14::unique_ptr<PolyBase> q(new PolyDerived(16, 160));
    p.reset();
    EXPECT_EQ(1, g_base_alive);
    EXPECT_EQ(1, g_derived_alive);
    EXPECT_EQ(1, g_derived_dtors);
    PolyBase* raw = q.release();
    ASSERT_TRUE(raw != 0);
    EXPECT_EQ(2, raw->kind());
    delete raw;
  }
  EXPECT_EQ(0, g_base_alive);
  EXPECT_EQ(0, g_derived_alive);
  EXPECT_EQ(2, g_derived_dtors);
}

TEST(SmartPtrVirtualDispatch, BadWeakPtrVirtualDestructorThroughBasePointer)
{
  TrackedBadWeak::alive = 0;
  TrackedBadWeak::dtor_calls = 0;

  cxx14::bad_weak_ptr* base = new TrackedBadWeak();
  EXPECT_EQ(1, TrackedBadWeak::alive);
  EXPECT_EQ(0, TrackedBadWeak::dtor_calls);
  delete base;
  EXPECT_EQ(0, TrackedBadWeak::alive);
  EXPECT_EQ(1, TrackedBadWeak::dtor_calls);

  TrackedBadWeak derived;
  cxx14::bad_weak_ptr& as_base = derived;
  char const* overlapped = as_base.what();
  ASSERT_TRUE(overlapped != 0);
  EXPECT_NE('\0', *overlapped);
  EXPECT_TRUE(SameText(overlapped, "tracked_bad_weak"));

  const std::exception& as_std_exception = derived;
  char const* via_std = as_std_exception.what();
  ASSERT_TRUE(via_std != 0);
  EXPECT_NE('\0', *via_std);

  bool caught = false;
  try
    {
      throw derived;
    }
  catch (const std::exception& exception)
    {
      caught = true;
      char const* caught_what = exception.what();
      ASSERT_TRUE(caught_what != 0);
      EXPECT_TRUE(SameText(caught_what, "tracked_bad_weak"));
    }
  EXPECT_TRUE(caught);

  cxx14::bad_weak_ptr sliced(derived);
  char const* sliced_what = sliced.what();
  ASSERT_TRUE(sliced_what != 0);
  EXPECT_NE('\0', *sliced_what);
}

TEST(SmartPtrVirtualDispatch, BadWeakPtrWhatDispatchesThroughMemberPointer)
{
  typedef char const* (cxx14::bad_weak_ptr::*WhatPtr)() const;
  WhatPtr base_ptr = &cxx14::bad_weak_ptr::what;

  cxx14::bad_weak_ptr base;
  TrackedBadWeak derived;

  char const* base_what = (base.*base_ptr)();
  ASSERT_TRUE(base_what != 0);
  EXPECT_NE('\0', *base_what);
  EXPECT_FALSE(SameText(base_what, "tracked_bad_weak"));

  char const* derived_via_base = (derived.*base_ptr)();
  ASSERT_TRUE(derived_via_base != 0);
  EXPECT_TRUE(SameText(derived_via_base, "tracked_bad_weak"));

  char const* derived_direct = (derived.*&TrackedBadWeak::what)();
  ASSERT_TRUE(derived_direct != 0);
  EXPECT_TRUE(SameText(derived_direct, "tracked_bad_weak"));

  cxx14::bad_weak_ptr& ref = derived;
  char const* via_ref = (ref.*base_ptr)();
  ASSERT_TRUE(via_ref != 0);
  EXPECT_TRUE(SameText(via_ref, "tracked_bad_weak"));
}

TEST(SmartPtrVirtualDispatch, ExpiredWeakAndUnownedFromThisThrowBadWeakPtr)
{
  cxx14::shared_ptr<PolyBase> owner(new PolyDerived(3, 30));
  cxx14::weak_ptr<PolyBase> weak(owner);
  owner.reset();
  EXPECT_TRUE(weak.expired());

  bool caught_bad_weak = false;
  try
    {
      cxx14::shared_ptr<PolyBase> expired(weak);
      (void)expired;
    }
  catch (const cxx14::bad_weak_ptr& exception)
    {
      caught_bad_weak = true;
      ASSERT_TRUE(exception.what() != 0);
      EXPECT_NE('\0', *exception.what());
    }
  EXPECT_TRUE(caught_bad_weak);

  bool caught_as_std = false;
  try
    {
      cxx14::shared_ptr<PolyBase> expired(weak);
      (void)expired;
    }
  catch (const std::exception& exception)
    {
      caught_as_std = true;
      ASSERT_TRUE(exception.what() != 0);
    }
  EXPECT_TRUE(caught_as_std);

  EsftOwner unowned(8);
  bool caught_from_this = false;
  try
    {
      cxx14::shared_ptr<EsftOwner> self = unowned.shared_from_this();
      (void)self;
    }
  catch (const cxx14::bad_weak_ptr&)
    {
      caught_from_this = true;
    }
  EXPECT_TRUE(caught_from_this);

  cxx14::shared_ptr<EsftOwner> owned(new EsftOwner(9));
  cxx14::shared_ptr<EsftOwner> self = owned->shared_from_this();
  EXPECT_EQ(owned.get(), self.get());
  EXPECT_EQ(2L, owned.use_count());
  EXPECT_EQ(9, self->value);
}

}
