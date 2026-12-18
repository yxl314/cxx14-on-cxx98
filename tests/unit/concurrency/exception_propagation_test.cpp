// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// concurrency 单元测试：异常传播（1.1.5 主题补充，纯 C++98 档）。
//
// 标准依据：C++14 [futures.promise]/[futures.task]/[futures.async]/
// [thread.once]/[thread.lock]/[thread.condition]；参考面 GCC 6.4 头与
// C++14 对拍测试 tests/cxx14/concurrency/concurrency_cxx14_noexcept_test.cpp
// 共用同一组行为断言（C++14 档由该文件以 static_assert + 运行期覆盖）。
//
// 覆盖（全部单线程或确定握手，无 sleep 竞态）：
//   1) condition_variable_any::wait_for 用户锁 unlock()/lock() 抛出时异常向外
//      传播（1.1.5 P0：旧实现 ~_Unlock 在 C++14 档 terminate；C++98 档行为
//      与 C++14 修复后一致，作为跨档回归锁定）；
//   2) condition_variable_any::wait 正常唤醒路径不丢唤醒、返回后仍持用户锁；
//   3) promise::set_value 用户拷贝抛出传播且 promise 可重试；
//   4) packaged_task/async 用户异常经 future::get 重抛；
//   5) call_once 用户异常传播且可重试、成功后不再调用；
//   6) unique_lock 违约操作抛 cxx14::system_error（非 noexcept 面）。

#include <gtest/gtest.h>

#include <cxx14/concurrency/concurrency.hpp>

#include <stdexcept>
#include <string>

namespace
{

// 计数锁：lock()/unlock() 在第 N 次调用时抛出，用于确定性驱动
// condition_variable_any 的“unlock(用户锁) → 内部等待 → lock(用户锁)”路径。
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

// 通知线程：持用户锁置位后 notify_one（与 cva“持内部互斥量再释放用户锁”的
// 次序配合，确定性唤醒，无丢失唤醒窗口、无 sleep 竞态）。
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

// 异常传播用可拷贝类型：set_value 拷贝时按计数抛出。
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
  typedef int result_type; // C++98 档 async/弱结果类型推导所需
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

} // namespace

// 用户锁 unlock() 抛出：进入等待前传播（不 terminate），且未进入重取阶段。
TEST(ConcurrencyExceptionPropagation, CvaWaitUnlockThrowPropagates)
{
  cxx14::condition_variable_any cv;
  RelockThrowLock lk(0, 1);
  cxx14::unique_lock<RelockThrowLock> guard(lk, cxx14::defer_lock);
  guard.lock(); // locks == 1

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
  EXPECT_EQ(std::string("unlock"), what);
  EXPECT_EQ(1, lk.locks);
  EXPECT_EQ(1, lk.unlocks);
}

// 用户锁重取（lock）抛出：等待返回/超时后传播（不 terminate）。
TEST(ConcurrencyExceptionPropagation, CvaWaitRelockThrowPropagates)
{
  cxx14::condition_variable_any cv;
  RelockThrowLock lk(2, 0); // 第 1 次 lock 为初始加锁，第 2 次为重取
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
  EXPECT_EQ(std::string("lock"), what);
  EXPECT_EQ(2, lk.locks);
  EXPECT_EQ(1, lk.unlocks);
}

// 正常路径：超时返回 timeout 时用户锁已被重新持有，无异常/无 terminate。
TEST(ConcurrencyExceptionPropagation, CvaWaitForTimeoutRelocksUserLock)
{
  cxx14::condition_variable_any cv;
  RelockThrowLock lk(0, 0);
  cxx14::unique_lock<RelockThrowLock> guard(lk, cxx14::defer_lock);
  guard.lock();

  cxx14::cv_status status;
  EXPECT_NO_THROW(status = cv.wait_for(guard, cxx14::chrono::milliseconds(1)));
  EXPECT_EQ(cxx14::cv_status::timeout, status);
  EXPECT_TRUE(guard.owns_lock());
  EXPECT_EQ(2, lk.locks);
  EXPECT_EQ(1, lk.unlocks);
}

// 真实唤醒路径：wait 正常返回、谓词成立后用户锁仍持有。
TEST(ConcurrencyExceptionPropagation, CvaWaitPredicateWakesNormally)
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

// promise::set_value 的用户拷贝抛出：异常传播且不置就绪；之后可重试成功。
TEST(ConcurrencyExceptionPropagation, PromiseSetValueCopyThrowPropagatesAndRetries)
{
  cxx14::promise<CopyThrow> p;
  cxx14::future<CopyThrow> f = p.get_future();
  CopyThrow src(7);

  CopyThrow::copies_before_throw = 1;
  EXPECT_THROW(p.set_value(src), std::runtime_error);
  EXPECT_EQ(cxx14::future_status::timeout,
            f.wait_for(cxx14::chrono::milliseconds(0)));

  EXPECT_NO_THROW(p.set_value(src));
  EXPECT_EQ(7, f.get().v);
  CopyThrow::copies_before_throw = 0;
}

// packaged_task：用户异常被存入共享状态（operator() 不重抛），future::get 重抛。
TEST(ConcurrencyExceptionPropagation, PackagedTaskUserThrowRethrownByFutureGet)
{
  ThrowingCallable fn;
  cxx14::packaged_task<int()> task(fn);
  cxx14::future<int> f = task.get_future();
  EXPECT_NO_THROW(task());
  EXPECT_THROW(f.get(), std::runtime_error);
}

// async：async 与 deferred 策略下用户异常均经 future::get 重抛。
TEST(ConcurrencyExceptionPropagation, AsyncUserThrowRethrownByFutureGet)
{
  ThrowingCallable fn;
  cxx14::future<int> fa = cxx14::async(cxx14::launch::async, fn);
  EXPECT_THROW(fa.get(), std::runtime_error);
  cxx14::future<int> fd = cxx14::async(cxx14::launch::deferred, fn);
  EXPECT_THROW(fd.get(), std::runtime_error);
}

// call_once：用户异常传播且状态回滚允许重试；成功后不再调用。
TEST(ConcurrencyExceptionPropagation, CallOnceThrowPropagatesAndRetries)
{
  cxx14::once_flag flag;
  int calls = 0;
  OnceThrow bad;
  bad.calls = &calls;
  EXPECT_THROW(cxx14::call_once(flag, bad), std::runtime_error);
  EXPECT_EQ(1, calls);
  EXPECT_THROW(cxx14::call_once(flag, bad), std::runtime_error);
  EXPECT_EQ(2, calls);

  OnceOk ok;
  ok.calls = &calls;
  EXPECT_NO_THROW(cxx14::call_once(flag, ok));
  EXPECT_EQ(3, calls);
  EXPECT_NO_THROW(cxx14::call_once(flag, ok));
  EXPECT_EQ(3, calls);
}

// unique_lock 违约操作：未持锁 unlock、已持锁 try_lock 抛 cxx14::system_error。
TEST(ConcurrencyExceptionPropagation, UniqueLockContractViolationThrows)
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
      EXPECT_EQ(static_cast<int>(cxx14::errc::operation_not_permitted),
                e.code().value());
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
      EXPECT_EQ(static_cast<int>(cxx14::errc::resource_deadlock_would_occur),
                e.code().value());
    }
  EXPECT_TRUE(caught);
  guard.unlock();
}
