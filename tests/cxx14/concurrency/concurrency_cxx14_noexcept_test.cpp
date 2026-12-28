// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/concurrency/concurrency.hpp>

#include <gtest/gtest.h>

#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <future>
#include <memory>
#include <mutex>
#include <shared_mutex>
#include <stdexcept>
#include <system_error>
#include <thread>
#include <type_traits>
#include <utility>

namespace
{

struct Nop
{
  void operator()() const { }
};

struct RelockThrowLock
{
  int locks;
  int unlocks;
  int fail_lock_at;
  int fail_unlock_at;

  RelockThrowLock(int fail_lock, int fail_unlock)
    : locks(0), unlocks(0), fail_lock_at(fail_lock), fail_unlock_at(fail_unlock)
  { }

  void lock()
  {
    ++locks;
    if (fail_lock_at > 0 && locks == fail_lock_at)
      throw std::runtime_error("lock");
  }

  bool try_lock()
  {
    lock();
    return true;
  }

  void unlock()
  {
    ++unlocks;
    if (fail_unlock_at > 0 && unlocks == fail_unlock_at)
      throw std::runtime_error("unlock");
  }
};

}

TEST(ConcurrencyCxx14Noexcept, CvaWaitUnlockThrowPropagates)
{
  cxx14::condition_variable_any cv;
  RelockThrowLock lk(0, 1);
  cxx14::unique_lock<RelockThrowLock> guard(lk, cxx14::defer_lock);
  guard.lock();

  bool caught = false;
  std::string what;
  try
    {
      cv.wait_for(guard, cxx14::chrono::milliseconds(1));
    }
  catch (const std::runtime_error& e)
    {
      caught = true;
      what = e.what();
    }
  EXPECT_TRUE(caught);
  EXPECT_EQ(what, "unlock");
  EXPECT_EQ(lk.locks, 1);
  EXPECT_EQ(lk.unlocks, 1);
}

TEST(ConcurrencyCxx14Noexcept, CvaWaitRelockThrowPropagates)
{
  cxx14::condition_variable_any cv;
  RelockThrowLock lk(2, 0);
  cxx14::unique_lock<RelockThrowLock> guard(lk, cxx14::defer_lock);
  guard.lock();

  bool caught = false;
  std::string what;
  try
    {
      cv.wait_for(guard, cxx14::chrono::milliseconds(1));
    }
  catch (const std::runtime_error& e)
    {
      caught = true;
      what = e.what();
    }
  EXPECT_TRUE(caught);
  EXPECT_EQ(what, "lock");
  EXPECT_EQ(lk.locks, 2);
  EXPECT_EQ(lk.unlocks, 1);
}

TEST(ConcurrencyCxx14Noexcept, CvaWaitForTimeoutRelocksUserLock)
{
  cxx14::condition_variable_any cv;
  RelockThrowLock lk(0, 0);
  cxx14::unique_lock<RelockThrowLock> guard(lk, cxx14::defer_lock);
  guard.lock();

  cxx14::cv_status status = cxx14::cv_status::no_timeout;
  EXPECT_NO_THROW(status = cv.wait_for(guard, cxx14::chrono::milliseconds(1)));
  EXPECT_EQ(cxx14::cv_status::timeout, status);
  EXPECT_TRUE(guard.owns_lock());
  EXPECT_EQ(lk.locks, 2);
  EXPECT_EQ(lk.unlocks, 1);
}

namespace
{

struct ReadyNotifier
{
  cxx14::mutex* m;
  cxx14::condition_variable_any* cv;
  bool* ready;

  void operator()() const
  {
    cxx14::unique_lock<cxx14::mutex> lk(*m);
    *ready = true;
    cv->notify_one();
  }
};

struct CopyThrow
{
  static int copies_before_throw;
  int v;

  explicit CopyThrow(int x = 0) : v(x) { }

  CopyThrow(const CopyThrow& other) : v(other.v)
  {
    if (copies_before_throw > 0)
      {
        --copies_before_throw;
        throw std::runtime_error("copy");
      }
  }
};

int CopyThrow::copies_before_throw = 0;

struct ThrowingCallable
{
  typedef int result_type;
  int operator()() const { throw std::runtime_error("user"); }
};

struct OnceThrow
{
  int* calls;
  void operator()() const
  {
    ++*calls;
    throw std::runtime_error("once");
  }
};

struct OnceOk
{
  int* calls;
  void operator()() const { ++*calls; }
};

}

TEST(ConcurrencyCxx14Noexcept, CvaWaitPredicateWakesNormally)
{
  cxx14::mutex m;
  cxx14::condition_variable_any cv;
  bool ready = false;
  ReadyNotifier notifier;
  notifier.m = &m;
  notifier.cv = &cv;
  notifier.ready = &ready;

  cxx14::unique_lock<cxx14::mutex> lk(m);
  cxx14::thread helper(notifier);
  while (!ready)
    cv.wait(lk);
  helper.join();

  EXPECT_TRUE(ready);
  EXPECT_TRUE(lk.owns_lock());
}

TEST(ConcurrencyCxx14Noexcept, PromiseSetValueCopyThrowPropagatesAndRetries)
{
  cxx14::promise<CopyThrow> p;
  cxx14::future<CopyThrow> f = p.get_future();
  CopyThrow src(7);

  CopyThrow::copies_before_throw = 1;
  EXPECT_THROW(p.set_value(src), std::runtime_error);
  EXPECT_EQ(cxx14::future_status::timeout,
            f.wait_for(cxx14::chrono::milliseconds(0)));

  EXPECT_NO_THROW(p.set_value(src));
  EXPECT_EQ(f.get().v, 7);
  CopyThrow::copies_before_throw = 0;
}

TEST(ConcurrencyCxx14Noexcept, PackagedTaskUserThrowRethrownByFutureGet)
{
  ThrowingCallable fn;
  cxx14::packaged_task<int()> task(fn);
  cxx14::future<int> f = task.get_future();
  EXPECT_NO_THROW(task());
  EXPECT_THROW(f.get(), std::runtime_error);
}

TEST(ConcurrencyCxx14Noexcept, AsyncUserThrowRethrownByFutureGet)
{
  ThrowingCallable fn;
  cxx14::future<int> fa = cxx14::async(cxx14::launch::async, fn);
  EXPECT_THROW(fa.get(), std::runtime_error);
  cxx14::future<int> fd = cxx14::async(cxx14::launch::deferred, fn);
  EXPECT_THROW(fd.get(), std::runtime_error);
}

TEST(ConcurrencyCxx14Noexcept, CallOnceThrowPropagatesAndRetries)
{
  cxx14::once_flag flag;
  int calls = 0;
  OnceThrow bad;
  bad.calls = &calls;
  EXPECT_THROW(cxx14::call_once(flag, bad), std::runtime_error);
  EXPECT_EQ(calls, 1);
  EXPECT_THROW(cxx14::call_once(flag, bad), std::runtime_error);
  EXPECT_EQ(calls, 2);

  OnceOk ok;
  ok.calls = &calls;
  EXPECT_NO_THROW(cxx14::call_once(flag, ok));
  EXPECT_EQ(calls, 3);
  EXPECT_NO_THROW(cxx14::call_once(flag, ok));
  EXPECT_EQ(calls, 3);
}

TEST(ConcurrencyCxx14Noexcept, UniqueLockContractViolationThrowsSystemError)
{
  cxx14::mutex m;
  cxx14::unique_lock<cxx14::mutex> guard(m, cxx14::defer_lock);

  bool caught = false;
  try
    {
      guard.unlock();
    }
  catch (const cxx14::system_error& e)
    {
      caught = true;
      EXPECT_EQ(e.code().value(),
                static_cast<int>(cxx14::errc::operation_not_permitted));
    }
  EXPECT_TRUE(caught);

  guard.lock();
  caught = false;
  try
    {
      guard.try_lock();
    }
  catch (const cxx14::system_error& e)
    {
      caught = true;
      EXPECT_EQ(e.code().value(),
                static_cast<int>(cxx14::errc::resource_deadlock_would_occur));
    }
  EXPECT_TRUE(caught);
  guard.unlock();
}
