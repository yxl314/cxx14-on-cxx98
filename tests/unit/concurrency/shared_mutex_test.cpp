// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/concurrency/concurrency.hpp>

#include <cstddef>

#include "unit/concurrency/support_concurrency.hpp"

namespace
{

using cxx14_test::OtherThreadHolds;

typedef cxx14::shared_timed_mutex shared_mutex_type;
typedef cxx14::shared_lock<shared_mutex_type> shared_lock_type;

class OtherThreadHoldsShared
{
public:
  explicit OtherThreadHoldsShared(shared_mutex_type &__m)
    : _M_mutex(&__m), _M_acquired(), _M_release(), _M_thread(&_S_hold, this)
  {
    _M_acquired.wait();
  }

  ~OtherThreadHoldsShared()
  {
    _M_release.set();
    _M_thread.join();
  }

private:
  OtherThreadHoldsShared(const OtherThreadHoldsShared &);
  OtherThreadHoldsShared &operator=(const OtherThreadHoldsShared &);

  static void _S_hold(OtherThreadHoldsShared *__self)
  {
    __self->_M_mutex->lock_shared();
    __self->_M_acquired.set();
    __self->_M_release.wait();
    __self->_M_mutex->unlock_shared();
  }

  shared_mutex_type *_M_mutex;
  cxx14_test::Latch _M_acquired;
  cxx14_test::Latch _M_release;
  cxx14::thread _M_thread;
};

}

TEST(SharedTimedMutex, ExclusiveLockAndTryLock)
{
  shared_mutex_type m;
  m.lock();
  m.unlock();
  EXPECT_TRUE(m.try_lock());
  m.unlock();
  {
    OtherThreadHolds<shared_mutex_type> holder(m);
    EXPECT_FALSE(m.try_lock());
  }
  EXPECT_TRUE(m.try_lock());
  m.unlock();
}

TEST(SharedTimedMutex, SharedLockAndTryLockShared)
{
  shared_mutex_type m;
  m.lock_shared();
  m.unlock_shared();
  EXPECT_TRUE(m.try_lock_shared());
  m.unlock_shared();
}

TEST(SharedTimedMutex, ConcurrentReadersAreAllowed)
{
  shared_mutex_type m;
  OtherThreadHoldsShared reader(m);
  EXPECT_TRUE(m.try_lock_shared());
  m.unlock_shared();
  EXPECT_FALSE(m.try_lock());
}

TEST(SharedTimedMutex, WriterExcludesReaders)
{
  shared_mutex_type m;
  {
    OtherThreadHolds<shared_mutex_type> writer(m);
    EXPECT_FALSE(m.try_lock_shared());
    EXPECT_FALSE(m.try_lock());
  }
  EXPECT_TRUE(m.try_lock_shared());
  m.unlock_shared();
}

TEST(SharedTimedMutex, ReaderExcludesWriter)
{
  shared_mutex_type m;
  {
    OtherThreadHoldsShared reader(m);
    EXPECT_FALSE(m.try_lock());
    EXPECT_TRUE(m.try_lock_shared());
    m.unlock_shared();
  }
  EXPECT_TRUE(m.try_lock());
  m.unlock();
}

TEST(SharedTimedMutex, TimedExclusiveLockMatrix)
{
  shared_mutex_type m;
  EXPECT_TRUE(m.try_lock_for(cxx14::chrono::milliseconds(1)));
  m.unlock();
  EXPECT_TRUE(m.try_lock_for(cxx14::chrono::milliseconds(0)));
  m.unlock();
  EXPECT_TRUE(m.try_lock_until(cxx14::chrono::steady_clock::now()
                               + cxx14::chrono::milliseconds(1)));
  m.unlock();
  EXPECT_TRUE(m.try_lock_until(cxx14::chrono::system_clock::now()
                               + cxx14::chrono::milliseconds(1)));
  m.unlock();

  {
    OtherThreadHolds<shared_mutex_type> writer(m);
    EXPECT_FALSE(m.try_lock_for(cxx14::chrono::milliseconds(1)));
    EXPECT_FALSE(m.try_lock_for(cxx14::chrono::milliseconds(0)));
    EXPECT_FALSE(m.try_lock_for(cxx14::chrono::milliseconds(-1)));
    EXPECT_FALSE(m.try_lock_until(cxx14::chrono::steady_clock::now()));
    EXPECT_FALSE(m.try_lock_until(cxx14::chrono::system_clock::now()));
  }
}

TEST(SharedTimedMutex, TimedSharedLockMatrix)
{
  shared_mutex_type m;
  EXPECT_TRUE(m.try_lock_shared_for(cxx14::chrono::milliseconds(1)));
  m.unlock_shared();
  EXPECT_TRUE(m.try_lock_shared_until(cxx14::chrono::steady_clock::now()
                                      + cxx14::chrono::milliseconds(1)));
  m.unlock_shared();

  {
    OtherThreadHolds<shared_mutex_type> writer(m);
    EXPECT_FALSE(m.try_lock_shared_for(cxx14::chrono::milliseconds(1)));
    EXPECT_FALSE(m.try_lock_shared_for(cxx14::chrono::milliseconds(0)));
    EXPECT_FALSE(m.try_lock_shared_until(cxx14::chrono::steady_clock::now()));
    EXPECT_FALSE(m.try_lock_shared_until(cxx14::chrono::system_clock::now()));
  }
  {
    OtherThreadHoldsShared reader(m);
    EXPECT_TRUE(m.try_lock_shared_for(cxx14::chrono::milliseconds(1)));
    m.unlock_shared();
  }
}

TEST(SharedLock, DefaultMutexAndDeferConstructors)
{
  shared_lock_type empty;
  EXPECT_FALSE(empty.owns_lock());
  EXPECT_TRUE(empty.mutex() == 0);
  EXPECT_FALSE(empty);

  shared_mutex_type m;
  shared_lock_type lk(m);
  EXPECT_TRUE(lk.owns_lock());
  EXPECT_TRUE(lk.mutex() == &m);
  EXPECT_TRUE(lk);

  shared_lock_type defer(m, cxx14::defer_lock);
  EXPECT_FALSE(defer.owns_lock());
  EXPECT_TRUE(defer.mutex() == &m);
  defer.lock();
  EXPECT_TRUE(defer.owns_lock());
  defer.unlock();
  EXPECT_FALSE(defer.owns_lock());

  EXPECT_TRUE(m.try_lock_shared());
  m.unlock_shared();
  EXPECT_FALSE(m.try_lock());
}

TEST(SharedLock, TryToLockConstructor)
{
  shared_mutex_type m;
  {
    shared_lock_type lk(m, cxx14::try_to_lock);
    EXPECT_TRUE(lk.owns_lock());
  }
  {
    OtherThreadHolds<shared_mutex_type> writer(m);
    shared_lock_type lk(m, cxx14::try_to_lock);
    EXPECT_FALSE(lk.owns_lock());
  }
}

TEST(SharedLock, AdoptLockConstructor)
{
  shared_mutex_type m;
  m.lock_shared();
  {
    shared_lock_type lk(m, cxx14::adopt_lock);
    EXPECT_TRUE(lk.owns_lock());
    EXPECT_TRUE(lk.mutex() == &m);
  }
  EXPECT_TRUE(m.try_lock_shared());
  m.unlock_shared();
}

TEST(SharedLock, TimedConstructors)
{
  shared_mutex_type m;
  {
    shared_lock_type by_duration(m, cxx14::chrono::milliseconds(1));
    EXPECT_TRUE(by_duration.owns_lock());
  }
  {
    shared_lock_type by_time_point(m, cxx14::chrono::steady_clock::now()
                                      + cxx14::chrono::milliseconds(1));
    EXPECT_TRUE(by_time_point.owns_lock());
  }
  {
    OtherThreadHolds<shared_mutex_type> writer(m);
    shared_lock_type blocked_duration(m, cxx14::chrono::milliseconds(1));
    EXPECT_FALSE(blocked_duration.owns_lock());
    shared_lock_type blocked_until(m, cxx14::chrono::steady_clock::now()
                                      + cxx14::chrono::milliseconds(1));
    EXPECT_FALSE(blocked_until.owns_lock());
  }
}

TEST(SharedLock, TryLockMembers)
{
  shared_mutex_type m;
  shared_lock_type lk(m, cxx14::defer_lock);
  EXPECT_TRUE(lk.try_lock());
  EXPECT_TRUE(lk.owns_lock());
  lk.unlock();
  EXPECT_TRUE(lk.try_lock_for(cxx14::chrono::milliseconds(1)));
  lk.unlock();
  EXPECT_TRUE(lk.try_lock_until(cxx14::chrono::system_clock::now()
                                + cxx14::chrono::milliseconds(1)));
  lk.unlock();
  {
    OtherThreadHolds<shared_mutex_type> writer(m);
    EXPECT_FALSE(lk.try_lock());
    EXPECT_FALSE(lk.try_lock_for(cxx14::chrono::milliseconds(1)));
    EXPECT_FALSE(lk.try_lock_until(cxx14::chrono::steady_clock::now()));
    EXPECT_FALSE(lk.owns_lock());
  }
}

TEST(SharedLock, TagMoveAndSwapForms)
{
  shared_mutex_type m1;
  shared_mutex_type m2;
  shared_lock_type a(m1);
  shared_lock_type b(cxx14::move(a));
  EXPECT_FALSE(a.owns_lock());
  EXPECT_TRUE(a.mutex() == 0);
  EXPECT_TRUE(b.owns_lock());
  EXPECT_TRUE(b.mutex() == &m1);
  b.unlock();

  shared_lock_type c(m1);
  shared_lock_type d(m2);
  d = cxx14::move(c);
  EXPECT_FALSE(c.owns_lock());
  EXPECT_TRUE(d.owns_lock());
  EXPECT_TRUE(d.mutex() == &m1);
  d.unlock();
  EXPECT_TRUE(m2.try_lock());
  m2.unlock();

  shared_lock_type target;
  shared_lock_type source(m2);
  target = cxx14::move(source);
  EXPECT_FALSE(source.owns_lock());
  EXPECT_TRUE(target.owns_lock());
  EXPECT_TRUE(target.mutex() == &m2);
  target.unlock();

  shared_lock_type e(m1);
  shared_lock_type f(m2);
  e.swap(f);
  EXPECT_TRUE(e.mutex() == &m2);
  EXPECT_TRUE(f.mutex() == &m1);
  cxx14::swap(e, f);
  EXPECT_TRUE(e.mutex() == &m1);
  e.unlock();
  f.unlock();
}

TEST(SharedLock, ReleaseDoesNotUnlock)
{
  shared_mutex_type m;
  shared_lock_type lk(m);
  shared_mutex_type *released = lk.release();
  EXPECT_TRUE(released == &m);
  EXPECT_FALSE(lk.owns_lock());
  EXPECT_TRUE(lk.mutex() == 0);
  EXPECT_FALSE(m.try_lock());
  m.unlock_shared();
  EXPECT_TRUE(m.try_lock());
  m.unlock();
}

TEST(SharedLock, MisuseThrowsSystemError)
{
  shared_lock_type empty;
  EXPECT_THROW(empty.lock(), cxx14::system_error);
  EXPECT_THROW(empty.try_lock(), cxx14::system_error);
  EXPECT_THROW(empty.try_lock_for(cxx14::chrono::milliseconds(0)),
               cxx14::system_error);
  EXPECT_THROW(empty.try_lock_until(cxx14::chrono::steady_clock::now()),
               cxx14::system_error);
  EXPECT_THROW(empty.unlock(), cxx14::system_error);

  shared_mutex_type m;
  shared_lock_type lk(m);
  EXPECT_THROW(lk.lock(), cxx14::system_error);
  EXPECT_THROW(lk.try_lock(), cxx14::system_error);

  shared_lock_type deferred(m, cxx14::defer_lock);
  EXPECT_THROW(deferred.unlock(), cxx14::system_error);

  try
    {
      lk.lock();
      FAIL() << "已持有时 lock() 必须抛 system_error";
    }
  catch (const cxx14::system_error &e)
    {
      EXPECT_TRUE(e.code() == cxx14::errc::resource_deadlock_would_occur);
    }
  try
    {
      empty.lock();
      FAIL() << "无关联 mutex 时 lock() 必须抛 system_error";
    }
  catch (const cxx14::system_error &e)
    {
      EXPECT_TRUE(e.code() == cxx14::errc::operation_not_permitted);
    }
}

TEST(SharedLock, ConcurrentSharedOwnersAreAllowed)
{
  shared_mutex_type m;
  OtherThreadHoldsShared reader(m);
  shared_lock_type lk(m, cxx14::try_to_lock);
  EXPECT_TRUE(lk.owns_lock());
  EXPECT_FALSE(m.try_lock());
}
