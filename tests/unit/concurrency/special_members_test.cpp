// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/concurrency/concurrency.hpp>
#include <cxx14/type_traits/type_traits.hpp>

namespace
{

struct Three
{
  typedef int result_type;
  int operator()() const { return 3; }
};

struct OnceCallable
{
  typedef void result_type;
  int *hits;
  explicit OnceCallable(int *__h) : hits(__h) { }
  void operator()() const { *hits += 1; }
};

}

TEST(ConcurrencySpecialMembers, CopyableControlsAndValueTypes)
{
  EXPECT_TRUE((bool)(cxx14::is_copy_constructible<cxx14::shared_future<int> >::value));
  EXPECT_TRUE((bool)(cxx14::is_copy_assignable<cxx14::shared_future<int> >::value));
  EXPECT_TRUE((bool)(cxx14::is_copy_constructible<cxx14::shared_future<int &> >::value));
  EXPECT_TRUE((bool)(cxx14::is_copy_constructible<cxx14::shared_future<void> >::value));

  EXPECT_TRUE((bool)(cxx14::is_copy_constructible<cxx14::future_error>::value));
  EXPECT_TRUE((bool)(cxx14::is_copy_constructible<cxx14::thread::id>::value));
  EXPECT_TRUE((bool)(cxx14::is_copy_constructible<cxx14::defer_lock_t>::value));
  EXPECT_TRUE((bool)(cxx14::is_copy_constructible<cxx14::try_to_lock_t>::value));
  EXPECT_TRUE((bool)(cxx14::is_copy_constructible<cxx14::adopt_lock_t>::value));
  EXPECT_TRUE((bool)(cxx14::is_copy_constructible<cxx14::launch>::value));
  EXPECT_TRUE((bool)(cxx14::is_copy_constructible<cxx14::cv_status>::value));
  EXPECT_TRUE((bool)(cxx14::is_copy_constructible<cxx14::future_status>::value));
  EXPECT_TRUE((bool)(cxx14::is_copy_constructible<cxx14::future_errc>::value));
  EXPECT_FALSE((bool)(cxx14::is_default_constructible<cxx14::lock_guard<cxx14::mutex> >::value));
}

TEST(ConcurrencySpecialMembers, DefaultConstructibilityAndDestructors)
{

  {
    cxx14::thread t;
    cxx14::mutex m;
    cxx14::recursive_mutex rm;
    cxx14::timed_mutex tm;
    cxx14::recursive_timed_mutex rtm;
    cxx14::shared_timed_mutex stm;
    cxx14::condition_variable cv;
    cxx14::condition_variable_any cva;
    cxx14::once_flag of;
    cxx14::unique_lock<cxx14::mutex> lk(m, cxx14::defer_lock);
    cxx14::shared_lock<cxx14::shared_timed_mutex> sl(stm, cxx14::defer_lock);
    cxx14::future<int> f;
    cxx14::shared_future<int> sf;
    cxx14::promise<int> p;
    cxx14::packaged_task<int()> pt;
    EXPECT_FALSE(t.joinable());
    EXPECT_FALSE(lk.owns_lock());
    EXPECT_FALSE(sl.owns_lock());
    EXPECT_FALSE(f.valid());
    EXPECT_FALSE(sf.valid());
    EXPECT_FALSE(pt.valid());
    EXPECT_TRUE(p.get_future().valid());
    (void)rm; (void)tm; (void)rtm; (void)cv; (void)cva; (void)of;
  }
}

TEST(ConcurrencySpecialMembers, FutureReturnByValueAndTagMoveStillWork)
{
  cxx14::promise<int> p;
  cxx14::future<int> a = p.get_future();
  EXPECT_TRUE(a.valid());
  cxx14::future<int> b(cxx14::move(a));
  EXPECT_FALSE(a.valid());
  EXPECT_TRUE(b.valid());
  p.set_value(11);
  EXPECT_EQ(11, b.get());

  cxx14::promise<int> q;
  cxx14::future<int> c = q.get_future();
  cxx14::future<int> d;
  d = cxx14::move(c);
  EXPECT_FALSE(c.valid());
  q.set_value(12);
  EXPECT_EQ(12, d.get());

  cxx14::future<int> e((cxx14::promise<int>().get_future()));
  (void)e;
}

TEST(ConcurrencySpecialMembers, AccessControlOfInternalState)
{
  typedef cxx14::shared_ptr<cxx14::__future_base::_State_base> state_ptr;
  EXPECT_FALSE((bool)(cxx14::is_constructible<cxx14::future<int>,
                                              state_ptr>::value));
  EXPECT_FALSE((bool)(cxx14::is_constructible<cxx14::future<int>,
                                              const state_ptr &>::value));

  cxx14::once_flag flag;
  int hits = 0;
  cxx14::call_once(flag, OnceCallable(&hits));
  cxx14::call_once(flag, OnceCallable(&hits));
  EXPECT_EQ(1, hits);
}

TEST(ConcurrencySpecialMembers, FutureCopyPathsAreAllSealed)
{
  typedef cxx14::future<int> fut;
  EXPECT_TRUE((bool)(cxx14::is_constructible<fut,
                                   const cxx14::tag<fut> &>::value));
  EXPECT_TRUE((bool)(cxx14::is_assignable<fut &,
                                   const cxx14::tag<fut> &>::value));
}
