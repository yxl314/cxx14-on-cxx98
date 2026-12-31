// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/variadic/variadic.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>
#include <new>

#include "unit/variadic/support_variadic_types.hpp"
#include "unit/variadic/support_variadic_tag.hpp"

namespace
{

struct AllocFailTarget
{
  static int ctor_calls;

  AllocFailTarget() { ++ctor_calls; }
  explicit AllocFailTarget(int) { ++ctor_calls; }
  AllocFailTarget(int, int, int, int, int, int, int, int) { ++ctor_calls; }

  static void* operator new(std::size_t) { throw std::bad_alloc(); }
  static void operator delete(void*) {}
  static void operator delete(void*, std::size_t) {}
};

int AllocFailTarget::ctor_calls = 0;

struct InPlaceNoAllocTarget
{
  static int alloc_calls;

  InPlaceNoAllocTarget() : value(11) {}
  explicit InPlaceNoAllocTarget(int v) : value(v) {}

  static void* operator new(std::size_t)
  {
    ++alloc_calls;
    throw std::bad_alloc();
  }
  static void operator delete(void*) {}
  static void operator delete(void*, std::size_t) {}

  int value;
};

int InPlaceNoAllocTarget::alloc_calls = 0;

struct TrackedThrower
{
  static int alloc_calls;
  static int free_calls;
  static int ctor_attempts;

  explicit TrackedThrower(int)
  {
    ++ctor_attempts;
    throw 9;
  }

  static void* operator new(std::size_t n)
  {
    ++alloc_calls;
    return ::operator new(n);
  }
  static void operator delete(void* p)
  {
    ++free_calls;
    ::operator delete(p);
  }
  static void operator delete(void* p, std::size_t)
  {
    ++free_calls;
    ::operator delete(p);
  }
};

int TrackedThrower::alloc_calls = 0;
int TrackedThrower::free_calls = 0;
int TrackedThrower::ctor_attempts = 0;

struct ThrowingOnceTarget
{
  static bool should_throw;
  static int ctor_success;

  explicit ThrowingOnceTarget(int v) : value(v)
  {
    if (should_throw)
      throw 21;
    ++ctor_success;
  }

  int value;
};

bool ThrowingOnceTarget::should_throw = true;
int ThrowingOnceTarget::ctor_success = 0;

struct ThrowingOnceTagConsumer
{
  static bool should_throw;

  explicit ThrowingOnceTagConsumer(const cxx14::tag<vtest::Payload>& t)
    : pointer(&t.get())
  {
    if (should_throw)
      throw 33;
    t.get().moved = true;
  }

  vtest::Payload* pointer;
};

bool ThrowingOnceTagConsumer::should_throw = true;

}

TEST(VariadicExceptions, AllocationFailurePropagatesThroughApply)
{
  AllocFailTarget::ctor_calls = 0;

  EXPECT_THROW((cxx14::variadic::construct<AllocFailTarget, cxx14::null_type>::apply()),
               std::bad_alloc);
  EXPECT_THROW(
    (cxx14::variadic::construct<AllocFailTarget, CXX14_TYPELIST_1(int)>::apply(3)),
    std::bad_alloc);
  EXPECT_THROW(
    (cxx14::variadic::construct<AllocFailTarget,
                                CXX14_TYPELIST_8(int, int, int, int, int, int, int,
                                                 int)>::apply(1, 2, 3, 4, 5, 6, 7, 8)),
    std::bad_alloc);

  EXPECT_EQ(0, AllocFailTarget::ctor_calls);
}

TEST(VariadicExceptions, CtorThrowReleasesAllocatedStorage)
{
  TrackedThrower::alloc_calls = 0;
  TrackedThrower::free_calls = 0;
  TrackedThrower::ctor_attempts = 0;

  EXPECT_THROW(
    (cxx14::variadic::construct<TrackedThrower, CXX14_TYPELIST_1(int)>::apply(5)),
    int);
  EXPECT_EQ(1, TrackedThrower::ctor_attempts);
  EXPECT_EQ(1, TrackedThrower::alloc_calls);
  EXPECT_EQ(1, TrackedThrower::free_calls);

  EXPECT_THROW(
    (cxx14::variadic::construct<TrackedThrower, CXX14_TYPELIST_1(int)>::apply(6)),
    int);
  EXPECT_EQ(2, TrackedThrower::alloc_calls);
  EXPECT_EQ(2, TrackedThrower::free_calls);
}

TEST(VariadicExceptions, InPlaceDoesNotAllocate)
{
  InPlaceNoAllocTarget::alloc_calls = 0;

  vtest::storage<InPlaceNoAllocTarget> s0;
  InPlaceNoAllocTarget* p0 =
    cxx14::variadic::construct<InPlaceNoAllocTarget, cxx14::null_type>::in_place(
      s0.address());
  EXPECT_EQ(s0.address(), static_cast<void*>(p0));
  EXPECT_EQ(11, p0->value);
  p0->~InPlaceNoAllocTarget();

  vtest::storage<InPlaceNoAllocTarget> s1;
  InPlaceNoAllocTarget* p1 =
    cxx14::variadic::construct<InPlaceNoAllocTarget,
                               CXX14_TYPELIST_1(int)>::in_place(s1.address(), 37);
  EXPECT_EQ(s1.address(), static_cast<void*>(p1));
  EXPECT_EQ(37, p1->value);
  p1->~InPlaceNoAllocTarget();

  EXPECT_EQ(0, InPlaceNoAllocTarget::alloc_calls);
}

TEST(VariadicExceptions, InPlaceThrowLeavesStorageReusable)
{
  ThrowingOnceTarget::should_throw = true;
  ThrowingOnceTarget::ctor_success = 0;

  vtest::storage<ThrowingOnceTarget> s;
  EXPECT_THROW(
    (cxx14::variadic::construct<ThrowingOnceTarget,
                                CXX14_TYPELIST_1(int)>::in_place(s.address(), 5)),
    int);
  EXPECT_EQ(0, ThrowingOnceTarget::ctor_success);

  ThrowingOnceTarget::should_throw = false;
  ThrowingOnceTarget* p =
    cxx14::variadic::construct<ThrowingOnceTarget,
                               CXX14_TYPELIST_1(int)>::in_place(s.address(), 37);
  EXPECT_EQ(s.address(), static_cast<void*>(p));
  EXPECT_EQ(1, ThrowingOnceTarget::ctor_success);
  EXPECT_EQ(37, p->value);
  p->~ThrowingOnceTarget();
  ThrowingOnceTarget* q =
    cxx14::variadic::construct<ThrowingOnceTarget,
                               CXX14_TYPELIST_1(int)>::in_place(s.address(), 41);
  EXPECT_EQ(s.address(), static_cast<void*>(q));
  EXPECT_EQ(2, ThrowingOnceTarget::ctor_success);
  EXPECT_EQ(41, q->value);
  q->~ThrowingOnceTarget();
}

TEST(VariadicExceptions, TagInPlaceThrowPropagatesAndStorageReusable)
{
  typedef cxx14::typelist<cxx14::tag<vtest::Payload> > tag_list;
  typedef cxx14::variadic::construct<ThrowingOnceTagConsumer, tag_list>
    construct_tag;

  vtest::Payload payload;
  payload.value = 5;
  payload.moved = false;
  ThrowingOnceTagConsumer::should_throw = true;

  vtest::storage<ThrowingOnceTagConsumer> s;
  EXPECT_THROW((construct_tag::in_place(s.address(), cxx14::move(payload))), int);
  EXPECT_FALSE(payload.moved);

  ThrowingOnceTagConsumer::should_throw = false;
  ThrowingOnceTagConsumer* consumer =
    construct_tag::in_place(s.address(), cxx14::move(payload));
  EXPECT_EQ(s.address(), static_cast<void*>(consumer));
  EXPECT_EQ(&payload, consumer->pointer);
  EXPECT_TRUE(payload.moved);
  EXPECT_EQ(0, vtest::payload_copy_count());
  consumer->~ThrowingOnceTagConsumer();
}
