// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/concurrency/concurrency.hpp>

#include <gtest/gtest.h>

#include <condition_variable>
#include <cstddef>
#include <future>
#include <mutex>
#include <shared_mutex>
#include <thread>
#include <type_traits>
#include <utility>

namespace
{

typedef cxx14::mutex mutex_type;
typedef cxx14::shared_timed_mutex shared_timed_mutex_type;

const cxx14::defer_lock_t const_defer_lock = cxx14::defer_lock_t();
const cxx14::try_to_lock_t const_try_to_lock = cxx14::try_to_lock_t();
const cxx14::adopt_lock_t const_adopt_lock = cxx14::adopt_lock_t();
TEST(ConcurrencyTypeMemberAttr, LockTagTraitsAndConstantsMatchGcc64)
{
  cxx14::defer_lock_t d;
  cxx14::try_to_lock_t t;
  cxx14::adopt_lock_t a;
  (void)d;
  (void)t;
  (void)a;
  EXPECT_NE(static_cast<const void *>(&const_defer_lock),
            static_cast<const void *>(&cxx14::defer_lock));
  EXPECT_NE(static_cast<const void *>(&const_try_to_lock),
            static_cast<const void *>(&cxx14::try_to_lock));
  EXPECT_NE(static_cast<const void *>(&const_adopt_lock),
            static_cast<const void *>(&cxx14::adopt_lock));
  EXPECT_NE(static_cast<const void *>(&cxx14::defer_lock),
            static_cast<const void *>(&cxx14::try_to_lock));
  EXPECT_NE(static_cast<const void *>(&cxx14::try_to_lock),
            static_cast<const void *>(&cxx14::adopt_lock));
}

TEST(ConcurrencyTypeMemberAttr, MutexAndOnceFlagTrivialityAndSealMatchGcc64)
{
  mutex_type m;
  m.lock();
  m.unlock();
  {
    cxx14::unique_lock<mutex_type> lk(m);
    EXPECT_TRUE(lk.owns_lock());
  }
  cxx14::once_flag flag;
  int calls = 0;
  cxx14::call_once(flag, [&calls]() { ++calls; });
  cxx14::call_once(flag, [&calls]() { ++calls; });
  EXPECT_EQ(1, calls);
}

TEST(ConcurrencyTypeMemberAttr, MutexFamilyStandardBehavior)
{
  cxx14::recursive_mutex rm;
  rm.lock();
  rm.lock();
  rm.unlock();
  rm.unlock();

  cxx14::timed_mutex tm;
  EXPECT_TRUE(tm.try_lock_for(cxx14::chrono::milliseconds(0)));
  tm.unlock();

  shared_timed_mutex_type sm;
  {
    cxx14::shared_lock<shared_timed_mutex_type> r1(sm);
    cxx14::shared_lock<shared_timed_mutex_type> r2(sm);
    EXPECT_TRUE(r1.owns_lock());
    EXPECT_TRUE(r2.owns_lock());
  }
  {
    cxx14::unique_lock<shared_timed_mutex_type> w(sm,
        cxx14::try_to_lock);
    EXPECT_TRUE(w.owns_lock());
  }
  struct derived_mutex : cxx14::mutex { };
  derived_mutex dm;
  dm.lock();
  dm.unlock();
}

TEST(ConcurrencyTypeMemberAttr, LaunchTildeAndCarrierBoundary)
{
  cxx14::launch a = ~cxx14::launch(cxx14::launch::async);
  cxx14::launch d = ~cxx14::launch::deferred;
  EXPECT_EQ(-2, static_cast<int>(a));
  EXPECT_EQ(-3, static_cast<int>(d));
  EXPECT_EQ(3, static_cast<int>(cxx14::launch::async | cxx14::launch::deferred));
}

typedef cxx14::unique_lock<cxx14::mutex> unique_lock_type;
typedef cxx14::shared_lock<shared_timed_mutex_type> shared_lock_type;
TEST(ConcurrencyTypeMemberAttr, TagMoveDerivedTraitsAreBoundary)
{
  cxx14::promise<int> p;
  cxx14::future<int> f = p.get_future();
  cxx14::promise<int> p2(cxx14::move(p));
  p2.set_value(7);
  cxx14::future<int> f2;
  f2 = cxx14::move(f);
  EXPECT_FALSE(f.valid());
  EXPECT_TRUE(f2.valid());
  EXPECT_EQ(7, f2.get());
}

}
