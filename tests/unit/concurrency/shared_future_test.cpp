// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/concurrency/concurrency.hpp>
#include <cxx14/error/error.hpp>


namespace
{

bool code_is(const cxx14::future_error &__e, cxx14::future_errc __errc)
{
  return __e.code() == cxx14::make_error_code(__errc);
}

}

TEST(SharedFuture, FromFutureIsCopyableAndGettableManyTimes)
{
  cxx14::promise<int> p;
  cxx14::future<int> f = p.get_future();
  cxx14::shared_future<int> sf(cxx14::move(f));
  EXPECT_FALSE(f.valid());
  EXPECT_TRUE(sf.valid());

  p.set_value(42);
  const int &r1 = sf.get();
  const int &r2 = sf.get();
  EXPECT_EQ(42, r1);
  EXPECT_TRUE(&r1 == &r2);

  cxx14::shared_future<int> copy(sf);
  EXPECT_EQ(42, copy.get());
  copy.wait();
  EXPECT_EQ(cxx14::future_status::ready,
            copy.wait_for(cxx14::chrono::milliseconds(1)));
}

TEST(SharedFuture, DefaultConstructedInvalidSemantics)
{
  cxx14::shared_future<int> sf;
  EXPECT_FALSE(sf.valid());
  EXPECT_THROW(sf.get(), cxx14::future_error);
  EXPECT_THROW(sf.wait(), cxx14::future_error);
  try
    {
      sf.get();
      FAIL() << "无共享状态时 get 必须抛 future_error";
    }
  catch (const cxx14::future_error &e)
    {
      EXPECT_TRUE(code_is(e, cxx14::future_errc::no_state));
    }
}

TEST(SharedFuture, BrokenPromisePropagates)
{
  cxx14::shared_future<int> sf;
  {
    cxx14::promise<int> p;
    cxx14::future<int> f = p.get_future();
    sf = cxx14::shared_future<int>(cxx14::move(f));
  }
  try
    {
      sf.get();
      FAIL() << "promise 未 set 即析构 → get 必须抛 broken_promise";
    }
  catch (const cxx14::future_error &e)
    {
      EXPECT_TRUE(code_is(e, cxx14::future_errc::broken_promise));
    }
}

TEST(SharedFuture, CopySharesState)
{
  cxx14::promise<int> p;
  cxx14::future<int> f = p.get_future();
  cxx14::shared_future<int> a(cxx14::move(f));
  cxx14::shared_future<int> b(a);
  cxx14::shared_future<int> c;
  c = a;
  p.set_value(77);
  EXPECT_EQ(77, a.get());
  EXPECT_EQ(77, b.get());
  EXPECT_EQ(77, c.get());
}

TEST(SharedFuture, ExceptionPropagatesOnEveryGet)
{
  cxx14::promise<int> p;
  cxx14::future<int> f = p.get_future();
  cxx14::shared_future<int> sf(cxx14::move(f));
  try
    {
      throw 1;
    }
  catch (...)
    {
      p.set_exception(cxx14::current_exception());
    }
  EXPECT_THROW(sf.get(), int);
  EXPECT_THROW(sf.get(), int);
}

TEST(SharedFuture, ReferenceForm)
{
  cxx14::promise<int &> p;
  cxx14::future<int &> f = p.get_future();
  cxx14::shared_future<int &> sf(cxx14::move(f));
  int value = 8;
  p.set_value(value);
  EXPECT_EQ(&value, &sf.get());
  EXPECT_EQ(&value, &sf.get());
}

TEST(SharedFuture, VoidForm)
{
  cxx14::promise<void> p;
  cxx14::future<void> f = p.get_future();
  cxx14::shared_future<void> sf(cxx14::move(f));
  p.set_value();
  EXPECT_NO_THROW(sf.get());
  EXPECT_NO_THROW(sf.get());
}

TEST(SharedFuture, TagMoveAndSwapForms)
{
  cxx14::promise<int> p1;
  cxx14::promise<int> p2;
  cxx14::future<int> f1 = p1.get_future();
  cxx14::future<int> f2 = p2.get_future();
  cxx14::shared_future<int> s1(cxx14::move(f1));
  cxx14::shared_future<int> s2(cxx14::move(f2));

  cxx14::shared_future<int> moved(cxx14::move(s1));
  EXPECT_FALSE(s1.valid());
  EXPECT_TRUE(moved.valid());

  cxx14::shared_future<int> assigned;
  assigned = cxx14::move(moved);
  EXPECT_TRUE(assigned.valid());

  s2.swap(assigned);
  cxx14::swap(s2, assigned);
  p1.set_value(31);
  p2.set_value(32);
  EXPECT_EQ(32, s2.get());
  EXPECT_EQ(31, assigned.get());
}

TEST(SharedFuture, WaitFamilyStatuses)
{
  cxx14::promise<void> p;
  cxx14::future<void> f = p.get_future();
  cxx14::shared_future<void> sf(cxx14::move(f));
  EXPECT_EQ(cxx14::future_status::timeout,
            sf.wait_for(cxx14::chrono::milliseconds(0)));
  EXPECT_EQ(cxx14::future_status::timeout,
            sf.wait_until(cxx14::chrono::steady_clock::now()));
  p.set_value();
  sf.wait();
  EXPECT_EQ(cxx14::future_status::ready,
            sf.wait_for(cxx14::chrono::milliseconds(1)));
  EXPECT_EQ(cxx14::future_status::ready,
            sf.wait_until(cxx14::chrono::system_clock::now()));
  EXPECT_NO_THROW(sf.get());
}
