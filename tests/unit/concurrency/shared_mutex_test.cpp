// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// shared_timed_mutex / shared_lock 单元测试：读写互斥、读读并发、定时加锁、
// shared_lock 全部构造/成员/移动/交换/误用语义。
//
// 契约行：docs/test-contract/concurrency.md #24 / #25。
// 竞争场景由后台线程确定性持锁（OtherThreadHolds / 自定义读锁持有体）构造；
// 读读并发用“不阻塞的 try_lock_shared”判定，测试不会因实现错误而挂死。

#include <gtest/gtest.h>

#include <cxx14/concurrency/concurrency.hpp>

#include <cstddef>

#include "unit/concurrency/support_concurrency.hpp"

namespace
{

using cxx14_test::OtherThreadHolds;

typedef cxx14::shared_timed_mutex shared_mutex_type;
typedef cxx14::shared_lock<shared_mutex_type> shared_lock_type;

// 后台线程持共享（读）锁，直到析构时放行。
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

} // namespace

// CONTRACT: concurrency:24
// 独占所有权：lock/unlock、try_lock；独占期间其他线程 try_lock 确定性失败。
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

// CONTRACT: concurrency:24
// 共享所有权：lock_shared/unlock_shared、try_lock_shared。
TEST(SharedTimedMutex, SharedLockAndTryLockShared)
{
  shared_mutex_type m;
  m.lock_shared();
  m.unlock_shared();
  EXPECT_TRUE(m.try_lock_shared());
  m.unlock_shared();
}

// CONTRACT: concurrency:24
// 读读并发：一个线程持共享锁时，另一线程仍可取得共享锁（try_lock_shared 成功）。
TEST(SharedTimedMutex, ConcurrentReadersAreAllowed)
{
  shared_mutex_type m;
  OtherThreadHoldsShared reader(m);
  EXPECT_TRUE(m.try_lock_shared());   // 读读不互斥
  m.unlock_shared();
  EXPECT_FALSE(m.try_lock());         // 读锁排除写锁
}

// CONTRACT: concurrency:24
// 写锁排除读者：写锁被其他线程持有时 try_lock_shared / try_lock 都失败。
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

// CONTRACT: concurrency:24
// 读锁排除写者：共享锁被其他线程持有时 try_lock 失败。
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

// CONTRACT: concurrency:24
// 定时独占加锁：无竞争成功；写锁被占时正/零/负相对量都失败；
// try_lock_until 支持任意 Clock（steady/system）。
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

// CONTRACT: concurrency:24
// 定时共享加锁：无竞争成功；写锁被占时失败；读锁被占时同读仍成功。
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

// CONTRACT: concurrency:25
// shared_lock 默认/mutex/defer 构造：默认不关联不持有；mutex 构造取得共享锁；
// defer 只关联不加锁。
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
  defer.lock();                 // deferred 锁上 lock() 取得共享所有权
  EXPECT_TRUE(defer.owns_lock());
  defer.unlock();
  EXPECT_FALSE(defer.owns_lock());

  // 持有共享锁时，其他线程 try_lock（写）失败；try_lock_shared 成功。
  EXPECT_TRUE(m.try_lock_shared());
  m.unlock_shared();
  EXPECT_FALSE(m.try_lock());
}

// CONTRACT: concurrency:25
// shared_lock(try_to_lock)：无竞争成功；独占锁被其他线程持有时失败。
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

// CONTRACT: concurrency:25
// shared_lock(adopt_lock)：假定已持有共享锁，不重复加锁，析构释放。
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

// CONTRACT: concurrency:25
// 定时构造（duration / time_point）：无竞争成功；写锁被占时失败。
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

// CONTRACT: concurrency:25
// try_lock / try_lock_for / try_lock_until 成员：deferred 锁无竞争成功，
// 写锁被占时失败。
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

// CONTRACT: concurrency:25
// CONTRACT: concurrency:26
// tag 移动构造/移动赋值：所有权与 mutex 指针转移；移动赋值释放原共享锁；
// 成员 swap / 自由 swap。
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
  d = cxx14::move(c);      // 移动赋值：先释放 d 原持有的 m2，再接管 m1
  EXPECT_FALSE(c.owns_lock());
  EXPECT_TRUE(d.owns_lock());
  EXPECT_TRUE(d.mutex() == &m1);
  d.unlock();
  EXPECT_TRUE(m2.try_lock());   // m2 已由移动赋值释放
  m2.unlock();

  // 移动到未持有任何锁的目标（分支：目标 owns=false，不需 unlock）。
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

// CONTRACT: concurrency:25
// release()：放弃所有权但不解锁共享锁。
TEST(SharedLock, ReleaseDoesNotUnlock)
{
  shared_mutex_type m;
  shared_lock_type lk(m);
  shared_mutex_type *released = lk.release();
  EXPECT_TRUE(released == &m);
  EXPECT_FALSE(lk.owns_lock());
  EXPECT_TRUE(lk.mutex() == 0);
  EXPECT_FALSE(m.try_lock());   // 共享锁仍被持有：写者被排除
  m.unlock_shared();
  EXPECT_TRUE(m.try_lock());
  m.unlock();
}

// CONTRACT: concurrency:25
// 误用：无关联 mutex 与已持有状态下 lock/try_lock 抛 system_error；
// 未持有时 unlock 抛 resource_deadlock_would_occur；错误码与 errc 等价。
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

// CONTRACT: concurrency:25
// 读读并发：其他线程持共享锁时，shared_lock 仍可取得共享所有权（跨线程，避免同线程
// 递归读锁的实现定义行为）。
TEST(SharedLock, ConcurrentSharedOwnersAreAllowed)
{
  shared_mutex_type m;
  OtherThreadHoldsShared reader(m);
  shared_lock_type lk(m, cxx14::try_to_lock);
  EXPECT_TRUE(lk.owns_lock());
  EXPECT_FALSE(m.try_lock());   // 读锁（两位读者）排除写者
}
