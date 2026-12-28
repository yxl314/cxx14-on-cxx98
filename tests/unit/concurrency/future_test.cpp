// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/concurrency/concurrency.hpp>
#include <cxx14/error/error.hpp>
#include <cxx14/type_traits/type_traits.hpp>


#include "unit/concurrency/support_concurrency.hpp"

namespace
{

bool code_is(const cxx14::future_error &__e, cxx14::future_errc __errc)
{
  return __e.code() == cxx14::make_error_code(__errc);
}

struct ThrowOnCopy
{
  int v;
  ThrowOnCopy() : v(0) { }
  explicit ThrowOnCopy(int __x) : v(__x) { }
  ThrowOnCopy(const ThrowOnCopy &) { throw 99; }
};

struct SetIntLater
{
  cxx14::promise<int> *p;
  int value;
  cxx14_test::Latch *go;
  void operator()() const
  {
    go->wait();
    p->set_value(value);
  }
};

}

TEST(Future, ValueRoundTripAndInvalidAfterGet)
{
  cxx14::promise<int> p;
  cxx14::future<int> f = p.get_future();
  EXPECT_TRUE(f.valid());
  p.set_value(42);
  f.wait();
  EXPECT_EQ(42, f.get());
  EXPECT_FALSE(f.valid());
}

TEST(Future, DefaultConstructedOperationsThrowNoState)
{
  cxx14::future<int> f;
  EXPECT_FALSE(f.valid());
  EXPECT_THROW(f.wait(), cxx14::future_error);
  EXPECT_THROW(f.get(), cxx14::future_error);
  EXPECT_THROW(f.wait_for(cxx14::chrono::milliseconds(1)),
               cxx14::future_error);
  EXPECT_THROW(f.wait_until(cxx14::chrono::steady_clock::now()),
               cxx14::future_error);
  try
    {
      f.get();
      FAIL() << "无共享状态时 get 必须抛 future_error";
    }
  catch (const cxx14::future_error &e)
    {
      EXPECT_TRUE(code_is(e, cxx14::future_errc::no_state));
    }
}

TEST(Future, SecondGetThrowsNoState)
{
  cxx14::promise<int> p;
  cxx14::future<int> f = p.get_future();
  p.set_value(1);
  EXPECT_EQ(1, f.get());
  try
    {
      f.get();
      FAIL() << "第二次 get 必须抛 future_error";
    }
  catch (const cxx14::future_error &e)
    {
      EXPECT_TRUE(code_is(e, cxx14::future_errc::no_state));
    }
}

TEST(Future, WaitForStatusTimeoutThenReady)
{
  cxx14::promise<int> p;
  cxx14::future<int> f = p.get_future();
  EXPECT_EQ(cxx14::future_status::timeout,
            f.wait_for(cxx14::chrono::milliseconds(0)));
  p.set_value(7);
  EXPECT_EQ(cxx14::future_status::ready,
            f.wait_for(cxx14::chrono::milliseconds(1)));
  EXPECT_EQ(7, f.get());
}

TEST(Future, WaitUntilStatusTimeoutThenReady)
{
  cxx14::promise<int> p;
  cxx14::future<int> f = p.get_future();
  EXPECT_EQ(cxx14::future_status::timeout,
            f.wait_until(cxx14::chrono::steady_clock::now()));
  EXPECT_EQ(cxx14::future_status::timeout,
            f.wait_until(cxx14::chrono::system_clock::now()));
  p.set_value(8);
  EXPECT_EQ(cxx14::future_status::ready,
            f.wait_until(cxx14::chrono::steady_clock::now()));
  EXPECT_EQ(cxx14::future_status::ready,
            f.wait_until(cxx14::chrono::system_clock::now()));
  EXPECT_EQ(8, f.get());
}

struct CompleteLater
{
  cxx14::promise<int> *p;
  cxx14_test::Latch *go;
  void operator()() const
  {
    go->wait();
    for (volatile int i = 0; i < 30000; ++i) { }
    p->set_value(7);
  }
};

TEST(Future, WaitCompletesWhileWaiting)
{
  for (int round = 0; round < 200; ++round)
    {
      cxx14::promise<int> p;
      cxx14::future<int> f = p.get_future();
      cxx14_test::Latch go;
      CompleteLater setter = { &p, &go };
      cxx14::thread t(setter);
      go.set();
      EXPECT_EQ(cxx14::future_status::ready,
                f.wait_for(cxx14::chrono::seconds(30)));
      EXPECT_EQ(7, f.get());
      t.join();
    }
  for (int round = 0; round < 100; ++round)
    {
      cxx14::promise<int> p;
      cxx14::future<int> f = p.get_future();
      cxx14_test::Latch go;
      CompleteLater setter = { &p, &go };
      cxx14::thread t(setter);
      go.set();
      EXPECT_EQ(cxx14::future_status::ready,
                f.wait_until(cxx14::chrono::steady_clock::now()
                             + cxx14::chrono::seconds(30)));
      EXPECT_EQ(7, f.get());
      t.join();
    }
}

TEST(Future, WaitReturnsAfterAnotherThreadSetsValue)
{
  cxx14::promise<int> p;
  cxx14::future<int> f = p.get_future();
  cxx14_test::Latch go;
  SetIntLater setter = { &p, 11, &go };
  cxx14::thread t(setter);
  go.set();
  f.wait();
  EXPECT_EQ(11, f.get());
  t.join();
}

TEST(Future, GetRethrowsStoredException)
{
  cxx14::promise<int> p;
  cxx14::future<int> f = p.get_future();
  try
    {
      throw 1;
    }
  catch (...)
    {
      p.set_exception(cxx14::current_exception());
    }
  EXPECT_THROW(f.get(), int);
  EXPECT_FALSE(f.valid());
}

TEST(Future, ReferenceForm)
{
  cxx14::promise<int &> p;
  cxx14::future<int &> f = p.get_future();
  int value = 5;
  p.set_value(value);
  int &got = f.get();
  EXPECT_EQ(&value, &got);
  EXPECT_FALSE(f.valid());
}

TEST(Future, VoidForm)
{
  cxx14::promise<void> p;
  cxx14::future<void> f = p.get_future();
  EXPECT_TRUE(f.valid());
  p.set_value();
  f.get();
  EXPECT_FALSE(f.valid());
}

TEST(Future, ShareTransfersState)
{
  cxx14::promise<int> p;
  cxx14::future<int> f = p.get_future();
  cxx14::shared_future<int> sf = f.share();
  EXPECT_FALSE(f.valid());
  EXPECT_TRUE(sf.valid());
  p.set_value(5);
  EXPECT_EQ(5, sf.get());
  EXPECT_EQ(5, sf.get());
}

TEST(Future, TagMoveSwapForms)
{
  cxx14::promise<int> p;
  cxx14::future<int> f = p.get_future();
  cxx14::future<int> f2(cxx14::move(f));
  EXPECT_FALSE(f.valid());
  EXPECT_TRUE(f2.valid());

  cxx14::future<int> f3;
  f3 = cxx14::move(f2);
  EXPECT_FALSE(f2.valid());
  EXPECT_TRUE(f3.valid());

  p.set_value(9);
  EXPECT_EQ(9, f3.get());

  cxx14::promise<int> p1;
  cxx14::promise<int> p2;
  cxx14::future<int> a = p1.get_future();
  cxx14::future<int> b = p2.get_future();
  a.swap(b);
  cxx14::swap(a, b);
  p1.set_value(11);
  p2.set_value(22);
  EXPECT_EQ(11, a.get());
  EXPECT_EQ(22, b.get());
}

TEST(Future, CopyTransfersStateForCxx98Return)
{
  cxx14::promise<int> p;
  cxx14::future<int> f = p.get_future();
  EXPECT_TRUE(f.valid());

  cxx14::future<int> g(cxx14::move(f));
  EXPECT_FALSE(f.valid());
  EXPECT_TRUE(g.valid());
  p.set_value(19);
  EXPECT_EQ(19, g.get());

  cxx14::promise<int> p2;
  cxx14::future<int> f2 = p2.get_future();
  cxx14::future<int> g2;
  g2 = cxx14::move(f2);
  EXPECT_FALSE(f2.valid());
  EXPECT_TRUE(g2.valid());
  p2.set_value(23);
  EXPECT_EQ(23, g2.get());
}

TEST(Future, ThrowingResultCopyKeepsStateUnready)
{
  cxx14::future<ThrowOnCopy> f;
  {
    cxx14::promise<ThrowOnCopy> p;
    cxx14::future<ThrowOnCopy> temp = p.get_future();
    f = cxx14::move(temp);
    ThrowOnCopy value(5);
    EXPECT_THROW(p.set_value(value), int);
  }
  try
    {
      f.get();
      FAIL() << "状态未就绪且 promise 已析构 → get 必须抛 broken_promise";
    }
  catch (const cxx14::future_error &e)
    {
      EXPECT_TRUE(code_is(e, cxx14::future_errc::broken_promise));
    }
}

TEST(FutureStatus, EnumeratorsDistinct)
{
  const cxx14::future_status ready = cxx14::future_status::ready;
  const cxx14::future_status timeout = cxx14::future_status::timeout;
  const cxx14::future_status deferred = cxx14::future_status::deferred;
  EXPECT_NE(static_cast<int>(ready), static_cast<int>(timeout));
  EXPECT_NE(static_cast<int>(ready), static_cast<int>(deferred));
  EXPECT_NE(static_cast<int>(timeout), static_cast<int>(deferred));
}

TEST(LaunchPolicy, BitwiseComposition)
{
  const cxx14::launch both = cxx14::launch::async | cxx14::launch::deferred;
  EXPECT_NE(static_cast<int>(both), static_cast<int>(cxx14::launch::async));
  EXPECT_NE(static_cast<int>(both), static_cast<int>(cxx14::launch::deferred));

  const cxx14::launch a = cxx14::launch::async;
  const cxx14::launch d = cxx14::launch::deferred;
  EXPECT_EQ(0, static_cast<int>(a & d));
  EXPECT_EQ(static_cast<int>(a), static_cast<int>(a & a));
  EXPECT_EQ(0, static_cast<int>(a ^ a));
  EXPECT_EQ(static_cast<int>(both), static_cast<int>(a | d));
}

TEST(FutureStatus, ScopedEnumSimulationBoundary)
{
  EXPECT_EQ(0, static_cast<int>(cxx14::future_status::ready));
  EXPECT_EQ(1, static_cast<int>(cxx14::future_status::timeout));
  EXPECT_EQ(2, static_cast<int>(cxx14::future_status::deferred));

  EXPECT_EQ(1, static_cast<int>(cxx14::launch::async));
  EXPECT_EQ(2, static_cast<int>(cxx14::launch::deferred));
  EXPECT_EQ(3, static_cast<int>(cxx14::launch::any));

  cxx14::future_status status = cxx14::future_status::timeout;
  cxx14::launch policy = cxx14::launch::deferred;
  EXPECT_EQ(1, static_cast<int>(status));
  EXPECT_EQ(2, static_cast<int>(policy));

  const cxx14::launch combined =
      cxx14::launch::async | cxx14::launch::deferred;
  EXPECT_EQ(3, static_cast<int>(combined));
}
