// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// async 单元测试：launch::async / launch::deferred / 组合策略，0~8 元实参，
// move-only 可调用体（tag 载体），结果与异常传播，线程归属（id 对照），
// future_status::deferred，未 get 析构时的线程回收 / deferred 不执行。
//
// 契约行：docs/test-contract/concurrency.md #19。
// "在另一线程执行" 与 "deferred 在调用线程执行" 用 thread::id 对照断言（契约承诺）；
// 不用 sleep 计时。

#include <gtest/gtest.h>

#include <cxx14/concurrency/concurrency.hpp>
#include <cxx14/move/move.hpp>

#include <stdexcept>

#include "unit/concurrency/support_concurrency.hpp"

namespace
{

struct RecordThread
{
  typedef bool result_type;
  cxx14::thread::id *out;
  explicit RecordThread(cxx14::thread::id *__p) : out(__p) { }
  bool operator()() const
  {
    *out = cxx14::this_thread::get_id();
    return true;
  }
};

struct ReturnInt
{
  typedef int result_type;
  int v;
  explicit ReturnInt(int __x) : v(__x) { }
  int operator()() const { return v; }
};

struct AddThree
{
  typedef int result_type;
  int operator()(int __a, int __b, int __c) const { return __a + __b + __c; }
};

struct VoidMark
{
  typedef void result_type;
  bool *flag;
  explicit VoidMark(bool *__p) : flag(__p) { }
  void operator()() const { *flag = true; }
};

struct ThrowAsync
{
  typedef void result_type;
  void operator()() const { throw std::runtime_error("async boom"); }
};

// 0~8 元可调用体：返回实参之和（提供 result_type，async 弱结果类型推导所需）。
struct AddAll
{
  typedef int result_type;
  int operator()() const { return 0; }
  int operator()(int __a) const { return __a; }
  int operator()(int __a, int __b) const { return __a + __b; }
  int operator()(int __a, int __b, int __c) const { return __a + __b + __c; }
  int operator()(int __a, int __b, int __c, int __d) const
  { return __a + __b + __c + __d; }
  int operator()(int __a, int __b, int __c, int __d, int __e) const
  { return __a + __b + __c + __d + __e; }
  int operator()(int __a, int __b, int __c, int __d, int __e, int __f) const
  { return __a + __b + __c + __d + __e + __f; }
  int operator()(int __a, int __b, int __c, int __d, int __e, int __f,
                 int __g) const
  { return __a + __b + __c + __d + __e + __f + __g; }
  int operator()(int __a, int __b, int __c, int __d, int __e, int __f,
                 int __g, int __h) const
  { return __a + __b + __c + __d + __e + __f + __g + __h; }
};

struct ThrowIntAsync
{
  typedef int result_type;
  int operator()() const { throw std::runtime_error("async int boom"); }
};

// deferred 的阻塞执行体：进入后等 release，用于让第二个等待者进入完成路径。
struct BlockingDeferred
{
  typedef int result_type;
  cxx14_test::Latch *entered;
  cxx14_test::Latch *release;
  int operator()() const
  {
    entered->set();
    release->wait();
    return 7;
  }
};

struct DeferredGetter
{
  cxx14::shared_future<int> *sf;
  cxx14_test::Latch *started;
  int *got;

  void operator()() const
  {
    started->set();
    *got = sf->get();
  }
};

struct MemberTarget
{
  int value;
  int data;
  MemberTarget() : value(0), data(7) { }
  void add(int __n) { value += __n; }
};

// move-only 可调用体（0~8 元）：只提供 tag 移动构造，且提供 result_type
// （async 在 C++98 无 decltype，类函数对象的结果类型经弱结果类型推导）。
struct MoveOnlyAsync
{
  int *sink;

  explicit MoveOnlyAsync(int *__s) : sink(__s) { }
  MoveOnlyAsync(const cxx14::tag<MoveOnlyAsync> &__t)
    : sink(__t.get().sink)
  { }

  typedef int result_type;

  int operator()() { return ++*sink; }
  int operator()(int __a1) { return *sink += __a1; }
  int operator()(int __a1, int __a2) { return *sink += __a1 + __a2; }
  int operator()(int __a1, int __a2, int __a3)
  { return *sink += __a1 + __a2 + __a3; }
  int operator()(int __a1, int __a2, int __a3, int __a4)
  { return *sink += __a1 + __a2 + __a3 + __a4; }
  int operator()(int __a1, int __a2, int __a3, int __a4, int __a5)
  { return *sink += __a1 + __a2 + __a3 + __a4 + __a5; }
  int operator()(int __a1, int __a2, int __a3, int __a4, int __a5, int __a6)
  { return *sink += __a1 + __a2 + __a3 + __a4 + __a5 + __a6; }
  int operator()(int __a1, int __a2, int __a3, int __a4, int __a5, int __a6,
                 int __a7)
  { return *sink += __a1 + __a2 + __a3 + __a4 + __a5 + __a6 + __a7; }
  int operator()(int __a1, int __a2, int __a3, int __a4, int __a5, int __a6,
                 int __a7, int __a8)
  { return *sink += __a1 + __a2 + __a3 + __a4 + __a5 + __a6 + __a7 + __a8; }

private:
  MoveOnlyAsync(const MoveOnlyAsync &);
  MoveOnlyAsync &operator=(const MoveOnlyAsync &);
};

} // namespace

// CONTRACT: concurrency:19
// launch::async：任务在另一个线程执行（线程 id 与调用方不同）。
TEST(Async, LaunchAsyncRunsOnAnotherThread)
{
  cxx14::thread::id worker_id;
  RecordThread body(&worker_id);
  cxx14::future<bool> f = cxx14::async(cxx14::launch::async, body);
  EXPECT_TRUE(f.get());
  EXPECT_FALSE(worker_id == cxx14::this_thread::get_id());
}

// CONTRACT: concurrency:19
// 默认策略：可取得结果。
TEST(Async, DefaultPolicyProducesResult)
{
  cxx14::future<int> f = cxx14::async(ReturnInt(21));
  EXPECT_EQ(21, f.get());
}

// CONTRACT: concurrency:19
// CONTRACT: concurrency:21
// launch::deferred：get 之前不执行；wait_for/wait_until 返回 future_status::deferred；
// get 在调用线程执行并取得结果。
TEST(Async, DeferredDoesNotRunUntilGet)
{
  bool ran = false;
  VoidMark body(&ran);
  cxx14::future<void> f = cxx14::async(cxx14::launch::deferred, body);
  EXPECT_TRUE(f.valid());
  EXPECT_FALSE(ran);
  EXPECT_EQ(cxx14::future_status::deferred,
            f.wait_for(cxx14::chrono::milliseconds(1)));
  EXPECT_EQ(cxx14::future_status::deferred,
            f.wait_until(cxx14::chrono::steady_clock::now()));
  EXPECT_FALSE(ran);
  f.get();
  EXPECT_TRUE(ran);
}

// CONTRACT: concurrency:19
// deferred 的调用线程：任务在 get 的线程（此处为测试线程）执行。
TEST(Async, DeferredRunsOnCallingThread)
{
  cxx14::thread::id worker_id;
  RecordThread body(&worker_id);
  cxx14::future<bool> f = cxx14::async(cxx14::launch::deferred, body);
  EXPECT_EQ(cxx14::future_status::deferred,
            f.wait_for(cxx14::chrono::milliseconds(1)));
  EXPECT_TRUE(f.get());
  EXPECT_TRUE(worker_id == cxx14::this_thread::get_id());
}

// CONTRACT: concurrency:19
// 组合策略 async|deferred：可执行并取得结果。
TEST(Async, CombinedPolicyWorks)
{
  cxx14::future<int> f =
      cxx14::async(cxx14::launch::async | cxx14::launch::deferred,
                   ReturnInt(9));
  EXPECT_EQ(9, f.get());
}

// CONTRACT: concurrency:19
// 实参传递：带策略与默认策略两种形态。
TEST(Async, PassesArguments)
{
  cxx14::future<int> f = cxx14::async(AddThree(), 1, 2, 3);
  EXPECT_EQ(6, f.get());

  cxx14::future<int> f2 = cxx14::async(cxx14::launch::async, AddThree(), 4, 5, 6);
  EXPECT_EQ(15, f2.get());

  cxx14::future<int> f3 = cxx14::async(cxx14::launch::deferred, AddThree(),
                                       1, 2, 4);
  EXPECT_EQ(7, f3.get());
}

// CONTRACT: concurrency:19
// 异常经 future::get 重抛原类型。
TEST(Async, ExceptionPropagatesThroughGet)
{
  cxx14::future<void> f = cxx14::async(cxx14::launch::async, ThrowAsync());
  EXPECT_THROW(f.get(), std::runtime_error);
  cxx14::future<void> f2 = cxx14::async(cxx14::launch::deferred, ThrowAsync());
  EXPECT_THROW(f2.get(), std::runtime_error);
}

// CONTRACT: concurrency:19
// void 结果 + ready 状态。
TEST(Async, VoidResultReadyStatus)
{
  bool ran = false;
  VoidMark body(&ran);
  cxx14::future<void> f = cxx14::async(cxx14::launch::async, body);
  f.wait();
  EXPECT_EQ(cxx14::future_status::ready,
            f.wait_for(cxx14::chrono::milliseconds(10)));
  EXPECT_TRUE(ran);
  EXPECT_NO_THROW(f.get());
}

// CONTRACT: concurrency:19
// 未 get/wait 的 launch::async future 析构：等待线程结束（任务完成才析构）。
TEST(Async, DestroyAsyncFutureWithoutGetJoinsThread)
{
  bool ran = false;
  {
    cxx14::future<void> f = cxx14::async(cxx14::launch::async, VoidMark(&ran));
    EXPECT_TRUE(f.valid());
  }
  EXPECT_TRUE(ran);
}

// CONTRACT: concurrency:19
// 未 get 的 deferred future 析构：任务不执行。
TEST(Async, DestroyDeferredFutureWithoutGetDoesNotRun)
{
  bool ran = false;
  {
    cxx14::future<void> f =
        cxx14::async(cxx14::launch::deferred, VoidMark(&ran));
    EXPECT_FALSE(ran);
  }
  EXPECT_FALSE(ran);
}

// CONTRACT: concurrency:19
// wait() 返回后状态为 ready。
TEST(Async, WaitOnAsyncFuture)
{
  cxx14::future<int> f = cxx14::async(cxx14::launch::async, ReturnInt(3));
  f.wait();
  EXPECT_EQ(cxx14::future_status::ready,
            f.wait_for(cxx14::chrono::milliseconds(0)));
  EXPECT_EQ(3, f.get());
}

// CONTRACT: concurrency:19
// move-only 可调用体的 tag 载体重载（launch::async，0~8 元）。
TEST(Async, LaunchAsyncTagMoveOnlyArityZeroToEight)
{
  int sink = 0;
  {
    MoveOnlyAsync fn(&sink);
    cxx14::future<int> f = cxx14::async(cxx14::launch::async,
                                       cxx14::move(fn));
    EXPECT_EQ(1, f.get());
  }
  {
    MoveOnlyAsync fn(&sink);
    cxx14::future<int> f = cxx14::async(cxx14::launch::async,
                                       cxx14::move(fn), 1);
    EXPECT_EQ(2, f.get());
  }
  {
    MoveOnlyAsync fn(&sink);
    cxx14::future<int> f = cxx14::async(cxx14::launch::async,
                                       cxx14::move(fn), 1, 2);
    EXPECT_EQ(5, f.get());
  }
  {
    MoveOnlyAsync fn(&sink);
    cxx14::future<int> f = cxx14::async(cxx14::launch::async,
                                       cxx14::move(fn), 1, 2, 3);
    EXPECT_EQ(11, f.get());
  }
  {
    MoveOnlyAsync fn(&sink);
    cxx14::future<int> f = cxx14::async(cxx14::launch::async,
                                       cxx14::move(fn), 1, 2, 3, 4);
    EXPECT_EQ(21, f.get());
  }
  {
    MoveOnlyAsync fn(&sink);
    cxx14::future<int> f = cxx14::async(cxx14::launch::async,
                                       cxx14::move(fn), 1, 2, 3, 4, 5);
    EXPECT_EQ(36, f.get());
  }
  {
    MoveOnlyAsync fn(&sink);
    cxx14::future<int> f = cxx14::async(cxx14::launch::async,
                                       cxx14::move(fn), 1, 2, 3, 4, 5, 6);
    EXPECT_EQ(57, f.get());
  }
  {
    MoveOnlyAsync fn(&sink);
    cxx14::future<int> f = cxx14::async(cxx14::launch::async,
                                       cxx14::move(fn), 1, 2, 3, 4, 5, 6, 7);
    EXPECT_EQ(85, f.get());
  }
  {
    MoveOnlyAsync fn(&sink);
    cxx14::future<int> f =
        cxx14::async(cxx14::launch::async, cxx14::move(fn),
                     1, 2, 3, 4, 5, 6, 7, 8);
    EXPECT_EQ(121, f.get());
  }
}

// CONTRACT: concurrency:19
// move-only 可调用体的 tag 载体重载（launch::deferred，0~8 元）。
TEST(Async, LaunchDeferredTagMoveOnlyArityZeroToEight)
{
  int sink = 0;
  {
    MoveOnlyAsync fn(&sink);
    cxx14::future<int> f = cxx14::async(cxx14::launch::deferred,
                                       cxx14::move(fn));
    EXPECT_EQ(1, f.get());
  }
  {
    MoveOnlyAsync fn(&sink);
    cxx14::future<int> f = cxx14::async(cxx14::launch::deferred,
                                       cxx14::move(fn), 1);
    EXPECT_EQ(2, f.get());
  }
  {
    MoveOnlyAsync fn(&sink);
    cxx14::future<int> f = cxx14::async(cxx14::launch::deferred,
                                       cxx14::move(fn), 1, 2);
    EXPECT_EQ(5, f.get());
  }
  {
    MoveOnlyAsync fn(&sink);
    cxx14::future<int> f = cxx14::async(cxx14::launch::deferred,
                                       cxx14::move(fn), 1, 2, 3);
    EXPECT_EQ(11, f.get());
  }
  {
    MoveOnlyAsync fn(&sink);
    cxx14::future<int> f = cxx14::async(cxx14::launch::deferred,
                                       cxx14::move(fn), 1, 2, 3, 4);
    EXPECT_EQ(21, f.get());
  }
  {
    MoveOnlyAsync fn(&sink);
    cxx14::future<int> f = cxx14::async(cxx14::launch::deferred,
                                       cxx14::move(fn), 1, 2, 3, 4, 5);
    EXPECT_EQ(36, f.get());
  }
  {
    MoveOnlyAsync fn(&sink);
    cxx14::future<int> f = cxx14::async(cxx14::launch::deferred,
                                       cxx14::move(fn), 1, 2, 3, 4, 5, 6);
    EXPECT_EQ(57, f.get());
  }
  {
    MoveOnlyAsync fn(&sink);
    cxx14::future<int> f = cxx14::async(cxx14::launch::deferred,
                                       cxx14::move(fn), 1, 2, 3, 4, 5, 6, 7);
    EXPECT_EQ(85, f.get());
  }
  {
    MoveOnlyAsync fn(&sink);
    cxx14::future<int> f =
        cxx14::async(cxx14::launch::deferred, cxx14::move(fn),
                     1, 2, 3, 4, 5, 6, 7, 8);
    EXPECT_EQ(121, f.get());
  }
}

// CONTRACT: concurrency:19
// move-only 可调用体的 tag 载体重载（默认策略，0~8 元）。
TEST(Async, DefaultPolicyTagMoveOnlyArityZeroToEight)
{
  int sink = 0;
  {
    MoveOnlyAsync fn(&sink);
    cxx14::future<int> f = cxx14::async(cxx14::move(fn));
    EXPECT_EQ(1, f.get());
  }
  {
    MoveOnlyAsync fn(&sink);
    cxx14::future<int> f = cxx14::async(cxx14::move(fn), 1);
    EXPECT_EQ(2, f.get());
  }
  {
    MoveOnlyAsync fn(&sink);
    cxx14::future<int> f = cxx14::async(cxx14::move(fn), 1, 2);
    EXPECT_EQ(5, f.get());
  }
  {
    MoveOnlyAsync fn(&sink);
    cxx14::future<int> f = cxx14::async(cxx14::move(fn), 1, 2, 3);
    EXPECT_EQ(11, f.get());
  }
  {
    MoveOnlyAsync fn(&sink);
    cxx14::future<int> f = cxx14::async(cxx14::move(fn), 1, 2, 3, 4);
    EXPECT_EQ(21, f.get());
  }
  {
    MoveOnlyAsync fn(&sink);
    cxx14::future<int> f = cxx14::async(cxx14::move(fn), 1, 2, 3, 4, 5);
    EXPECT_EQ(36, f.get());
  }
  {
    MoveOnlyAsync fn(&sink);
    cxx14::future<int> f = cxx14::async(cxx14::move(fn), 1, 2, 3, 4, 5, 6);
    EXPECT_EQ(57, f.get());
  }
  {
    MoveOnlyAsync fn(&sink);
    cxx14::future<int> f = cxx14::async(cxx14::move(fn), 1, 2, 3, 4, 5, 6, 7);
    EXPECT_EQ(85, f.get());
  }
  {
    MoveOnlyAsync fn(&sink);
    cxx14::future<int> f =
        cxx14::async(cxx14::move(fn), 1, 2, 3, 4, 5, 6, 7, 8);
    EXPECT_EQ(121, f.get());
  }
}

// CONTRACT: concurrency:19
// 显式策略重载的 0~8 元实参矩阵（launch 枚举值直接作为策略实参）。
TEST(Async, LaunchEnumPolicyZeroToEightArguments)
{
  cxx14::future<int> f0 = cxx14::async(cxx14::launch::async, AddAll());
  EXPECT_EQ(0, f0.get());
  cxx14::future<int> f1 = cxx14::async(cxx14::launch::async, AddAll(), 1);
  EXPECT_EQ(1, f1.get());
  cxx14::future<int> f2 = cxx14::async(cxx14::launch::async, AddAll(), 1, 2);
  EXPECT_EQ(3, f2.get());
  cxx14::future<int> f3 = cxx14::async(cxx14::launch::async, AddAll(), 1, 2, 3);
  EXPECT_EQ(6, f3.get());
  cxx14::future<int> f4 =
      cxx14::async(cxx14::launch::async, AddAll(), 1, 2, 3, 4);
  EXPECT_EQ(10, f4.get());
  cxx14::future<int> f5 =
      cxx14::async(cxx14::launch::async, AddAll(), 1, 2, 3, 4, 5);
  EXPECT_EQ(15, f5.get());
  cxx14::future<int> f6 =
      cxx14::async(cxx14::launch::async, AddAll(), 1, 2, 3, 4, 5, 6);
  EXPECT_EQ(21, f6.get());
  cxx14::future<int> f7 =
      cxx14::async(cxx14::launch::async, AddAll(), 1, 2, 3, 4, 5, 6, 7);
  EXPECT_EQ(28, f7.get());
  cxx14::future<int> f8 =
      cxx14::async(cxx14::launch::async, AddAll(), 1, 2, 3, 4, 5, 6, 7, 8);
  EXPECT_EQ(36, f8.get());
}

// CONTRACT: concurrency:19
// deferred 策略的 1/2 元实参（非 tag）：显式 deferred 跳过 async 分支。
TEST(Async, DeferredPolicyWithOneAndTwoArguments)
{
  cxx14::future<int> f1 =
      cxx14::async(cxx14::launch::deferred, AddAll(), 5);
  EXPECT_EQ(cxx14::future_status::deferred,
            f1.wait_for(cxx14::chrono::milliseconds(1)));
  EXPECT_EQ(5, f1.get());

  cxx14::future<int> f2 =
      cxx14::async(cxx14::launch::deferred, AddAll(), 5, 6);
  EXPECT_EQ(cxx14::future_status::deferred,
            f2.wait_for(cxx14::chrono::milliseconds(1)));
  EXPECT_EQ(11, f2.get());

  cxx14::future<int> f3 = cxx14::async(AddAll(), 5);
  EXPECT_EQ(5, f3.get());
  cxx14::future<int> f4 = cxx14::async(AddAll(), 5, 6);
  EXPECT_EQ(11, f4.get());
}

// CONTRACT: concurrency:19
// deferred 策略的 4~8 元实参（显式 deferred -> 延迟状态构造路径）。
TEST(Async, DeferredPolicyWithFourToEightArguments)
{
  cxx14::future<int> f4 =
      cxx14::async(cxx14::launch::deferred, AddAll(), 1, 2, 3, 4);
  EXPECT_EQ(cxx14::future_status::deferred,
            f4.wait_for(cxx14::chrono::milliseconds(0)));
  EXPECT_EQ(10, f4.get());

  cxx14::future<int> f5 =
      cxx14::async(cxx14::launch::deferred, AddAll(), 1, 2, 3, 4, 5);
  EXPECT_EQ(15, f5.get());

  cxx14::future<int> f6 =
      cxx14::async(cxx14::launch::deferred, AddAll(), 1, 2, 3, 4, 5, 6);
  EXPECT_EQ(21, f6.get());

  cxx14::future<int> f7 =
      cxx14::async(cxx14::launch::deferred, AddAll(), 1, 2, 3, 4, 5, 6, 7);
  EXPECT_EQ(28, f7.get());

  cxx14::future<int> f8 =
      cxx14::async(cxx14::launch::deferred, AddAll(), 1, 2, 3, 4, 5, 6, 7, 8);
  EXPECT_EQ(36, f8.get());
}

// CONTRACT: concurrency:16
// CONTRACT: concurrency:19
// 多个 shared_future 副本并发 get deferred 任务：只有一个线程执行任务，其余线程
// 等待完成；两者都得到结果（并发完成路径）。断言与调度无关。
TEST(Async, ConcurrentGetsOnDeferredSharedFuture)
{
  for (int round = 0; round < 30; ++round)
    {
      cxx14_test::Latch entered;
      cxx14_test::Latch release;
      BlockingDeferred body;
      body.entered = &entered;
      body.release = &release;
      cxx14::future<int> f =
          cxx14::async(cxx14::launch::deferred, body);
      cxx14::shared_future<int> sf = f.share();

      cxx14_test::Latch started1;
      cxx14_test::Latch started2;
      int got1 = 0;
      int got2 = 0;
      DeferredGetter g1 = { &sf, &started1, &got1 };
      DeferredGetter g2 = { &sf, &started2, &got2 };

      cxx14::thread t1(g1);
      started1.wait();
      cxx14::thread t2(g2);
      started2.wait();
      entered.wait();       // 已有线程在执行 deferred 任务（完成中）
      for (int spin = 0; spin < 1000; ++spin)
        cxx14::this_thread::yield();
      release.set();        // 放行任务：其余等待者在 once 上被唤醒
      t1.join();
      t2.join();
      EXPECT_EQ(7, got1);
      EXPECT_EQ(7, got2);
    }
}

// CONTRACT: concurrency:19
// 非 void 结果形态的异常传播（async 的 _Task_setter catch 分支）。
TEST(Async, NonVoidExceptionPropagatesThroughGet)
{
  cxx14::future<int> f =
      cxx14::async(cxx14::launch::async, ThrowIntAsync());
  EXPECT_THROW(f.get(), std::runtime_error);
  cxx14::future<int> f2 =
      cxx14::async(cxx14::launch::deferred, ThrowIntAsync());
  EXPECT_THROW(f2.get(), std::runtime_error);
}

// CONTRACT: concurrency:19
// 成员函数指针 / 成员数据指针作为 async 可调用体（INVOKE 分派）。
TEST(Async, MemberPointerCallables)
{
  MemberTarget target;
  cxx14::future<void> f = cxx14::async(&MemberTarget::add, &target, 6);
  f.get();
  EXPECT_EQ(6, target.value);

  MemberTarget target2;
  target2.data = 7;
  cxx14::future<int &> fr =
      cxx14::async(cxx14::launch::async, &MemberTarget::data, &target2);
  int &r = fr.get();
  EXPECT_EQ(&target2.data, &r);
  r = 9;
  EXPECT_EQ(9, target2.data);
}
