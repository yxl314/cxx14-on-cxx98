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

struct CallableOne
{
  typedef int result_type;
  int operator()() const { return 1; }
};

struct DeferredFive
{
  typedef int result_type;
  int operator()() const { return 5; }
};

}

TEST(ConcurrencyExplicit, ExplicitSingleArgumentConstructorsAndConversions)
{
  typedef cxx14::mutex mutex_type;
  typedef cxx14::shared_timed_mutex stm_type;

  EXPECT_FALSE((bool)(cxx14::is_convertible<mutex_type &,
                                            cxx14::unique_lock<mutex_type> >::value));
  EXPECT_FALSE((bool)(cxx14::is_convertible<mutex_type &,
                                            cxx14::lock_guard<mutex_type> >::value));
  EXPECT_FALSE((bool)(cxx14::is_convertible<
                          stm_type &,
                          cxx14::shared_lock<stm_type> >::value));

  EXPECT_FALSE((bool)(cxx14::is_convertible<CallableOne, cxx14::thread>::value));
  EXPECT_FALSE((bool)(cxx14::is_convertible<
                          CallableOne, cxx14::packaged_task<int()> >::value));

  EXPECT_FALSE((bool)(cxx14::is_convertible<cxx14::error_code,
                                            cxx14::future_error>::value));
  EXPECT_FALSE((bool)(cxx14::is_convertible<cxx14::future_errc,
                                            cxx14::future_error>::value));

  EXPECT_FALSE((bool)(cxx14::is_convertible<int, cxx14::thread::id>::value));
  EXPECT_FALSE((bool)(cxx14::is_convertible<
                          cxx14::thread::native_handle_type,
                          cxx14::thread::id>::value));

  EXPECT_TRUE((bool)(cxx14::is_convertible<cxx14::shared_future<int> &,
                                           cxx14::shared_future<int> >::value));
  EXPECT_TRUE((bool)(cxx14::is_convertible<const cxx14::shared_future<int> &,
                                           cxx14::shared_future<int> >::value));

  EXPECT_FALSE((bool)(cxx14::is_convertible<cxx14::future<int>,
                                            cxx14::shared_future<int> >::value));
  EXPECT_FALSE((bool)(cxx14::is_convertible<cxx14::future<int> &,
                                            cxx14::shared_future<int> >::value));
}

TEST(ConcurrencyExplicit, SafeBoolContexts)
{
  cxx14::mutex m;
  {
    cxx14::unique_lock<cxx14::mutex> lk(m);
    EXPECT_TRUE(static_cast<bool>(lk));
    bool entered = false;
    if (lk)
      {
        entered = true;
      }
    EXPECT_TRUE(entered);
    EXPECT_FALSE(!lk);
    bool direct(lk);
    EXPECT_TRUE(direct);
    EXPECT_TRUE(lk && lk);
    EXPECT_FALSE(lk && !lk);
    int ternary = lk ? 1 : 0;
    EXPECT_EQ(1, ternary);

    lk.unlock();
    EXPECT_FALSE(static_cast<bool>(lk));
    EXPECT_TRUE(!lk);
    EXPECT_FALSE(lk && lk);
    EXPECT_FALSE(lk || lk);
  }

  {
    cxx14::unique_lock<cxx14::mutex> empty;
    EXPECT_FALSE(static_cast<bool>(empty));
    EXPECT_TRUE(!empty);
  }

  {
    cxx14::mutex m2;
    const cxx14::unique_lock<cxx14::mutex> clk(m2);
    EXPECT_TRUE(static_cast<bool>(clk));
    EXPECT_FALSE(!clk);
  }

  {
    cxx14::shared_timed_mutex stm;
    cxx14::shared_lock<cxx14::shared_timed_mutex> sl(stm);
    EXPECT_TRUE(static_cast<bool>(sl));
    EXPECT_FALSE(!sl);
    bool direct(sl);
    EXPECT_TRUE(direct);
    sl.unlock();
    EXPECT_FALSE(static_cast<bool>(sl));
    EXPECT_TRUE(!sl);
  }

  EXPECT_FALSE((bool)(cxx14::is_convertible<cxx14::unique_lock<cxx14::mutex>,
                                            int>::value));
  EXPECT_FALSE((bool)(cxx14::is_convertible<cxx14::unique_lock<cxx14::mutex>,
                                            void *>::value));
  EXPECT_FALSE((bool)(cxx14::is_convertible<cxx14::unique_lock<cxx14::mutex>,
                                            double>::value));
  EXPECT_FALSE((bool)(cxx14::is_convertible<
                          cxx14::shared_lock<cxx14::shared_timed_mutex>,
                          int>::value));
  EXPECT_TRUE((bool)(cxx14::is_constructible<bool,
                                             cxx14::unique_lock<cxx14::mutex> >::value));
  EXPECT_TRUE((bool)(cxx14::is_constructible<
                         bool, cxx14::shared_lock<cxx14::shared_timed_mutex> >::value));
  EXPECT_TRUE((bool)(cxx14::is_convertible<cxx14::unique_lock<cxx14::mutex>,
                                           bool>::value));
  EXPECT_TRUE((bool)(cxx14::is_convertible<
                         cxx14::shared_lock<cxx14::shared_timed_mutex>,
                         bool>::value));

  EXPECT_FALSE((bool)(cxx14::is_convertible<cxx14::thread, bool>::value));
  EXPECT_FALSE((bool)(cxx14::is_convertible<cxx14::future<int>, bool>::value));
  EXPECT_FALSE((bool)(cxx14::is_convertible<cxx14::shared_future<int>,
                                            bool>::value));
}

TEST(ConcurrencyExplicit, LaunchBitwiseOperatorsComplete)
{
  cxx14::launch a = cxx14::launch::async | cxx14::launch::deferred;
  EXPECT_EQ(3, static_cast<int>(a));
  cxx14::launch b = cxx14::launch::async & cxx14::launch::deferred;
  EXPECT_EQ(0, static_cast<int>(b));
  cxx14::launch c = cxx14::launch::async ^ cxx14::launch::async;
  EXPECT_EQ(0, static_cast<int>(c));
  cxx14::launch d = cxx14::launch::async ^ cxx14::launch::deferred;
  EXPECT_EQ(3, static_cast<int>(d));
  cxx14::launch e = ~cxx14::launch::async;
  EXPECT_EQ(~1, static_cast<int>(e));

  cxx14::launch w = cxx14::launch::async;
  const cxx14::launch cw = cxx14::launch::deferred;
  EXPECT_EQ(3, static_cast<int>(w | cw));
  EXPECT_EQ(3, static_cast<int>(cw | w));
  EXPECT_EQ(0, static_cast<int>(w & cw));
  EXPECT_EQ(0, static_cast<int>(cw & w));
  EXPECT_EQ(3, static_cast<int>(w ^ cw));
  EXPECT_EQ(3, static_cast<int>(cw ^ w));
  EXPECT_EQ(3, static_cast<int>(w | cxx14::launch::deferred));
  EXPECT_EQ(3, static_cast<int>(cxx14::launch::deferred | w));
  EXPECT_EQ(0, static_cast<int>(w & cxx14::launch::deferred));
  EXPECT_EQ(0, static_cast<int>(cxx14::launch::deferred & w));
  EXPECT_EQ(3, static_cast<int>(w ^ cxx14::launch::deferred));
  EXPECT_EQ(3, static_cast<int>(cxx14::launch::deferred ^ w));
  EXPECT_EQ(3, static_cast<int>(cw ^ cxx14::launch::async));
  EXPECT_EQ(3, static_cast<int>(cxx14::launch::async ^ cw));
  EXPECT_EQ(0, static_cast<int>(cw & cxx14::launch::async));
  EXPECT_EQ(3, static_cast<int>(cw | cxx14::launch::async));
  EXPECT_EQ(~1, static_cast<int>(~w));
  EXPECT_EQ(~2, static_cast<int>(~cw));

  cxx14::launch acc = cxx14::launch::async;
  acc |= cxx14::launch::deferred;
  EXPECT_EQ(3, static_cast<int>(acc));
  acc &= cxx14::launch::async;
  EXPECT_EQ(1, static_cast<int>(acc));
  acc ^= cxx14::launch::async;
  EXPECT_EQ(0, static_cast<int>(acc));
  EXPECT_TRUE(cxx14::launch::async != cxx14::launch::deferred);
  EXPECT_TRUE(cxx14::launch::async == cxx14::launch::async);

  cxx14::future<int> f1 = cxx14::async(cxx14::launch(cxx14::launch::deferred),
                                       DeferredFive());
  EXPECT_EQ(5, f1.get());
  const cxx14::launch pl = cxx14::launch::deferred;
  cxx14::future<int> f2 = cxx14::async(pl, DeferredFive());
  EXPECT_EQ(5, f2.get());
  cxx14::future<int> f3 = cxx14::async(
      cxx14::launch::async | cxx14::launch::deferred, DeferredFive());
  EXPECT_EQ(5, f3.get());
}

TEST(ConcurrencyExplicit, MoveOnlyCarrierAndImplicitBoundaries)
{
  cxx14::promise<int> p;
  cxx14::future<int> f = p.get_future();
  cxx14::future<int> g(cxx14::move(f));
  EXPECT_FALSE(f.valid());
  EXPECT_TRUE(g.valid());
  p.set_value(11);
  EXPECT_EQ(11, g.get());

  cxx14::promise<int> q;
  cxx14::future<int> qf = q.get_future();
  cxx14::shared_future<int> sf = cxx14::move(qf);
  cxx14::shared_future<int> sf2 = sf;
  q.set_value(12);
  EXPECT_EQ(12, sf.get());
  EXPECT_EQ(12, sf2.get());

  cxx14::unique_lock<cxx14::mutex> lk_empty;
  cxx14::unique_lock<cxx14::mutex> lk2(cxx14::move(lk_empty));
  EXPECT_FALSE(static_cast<bool>(lk2));

  cxx14::promise<int> p2(cxx14::move(p));
  (void)p2;

  cxx14::packaged_task<int()> pt;
  cxx14::packaged_task<int()> pt2(cxx14::move(pt));
  EXPECT_FALSE(pt2.valid());

  EXPECT_TRUE((bool)(cxx14::is_constructible<
                         cxx14::future<int>, const cxx14::tag<cxx14::future<int> > &>::value));
  EXPECT_TRUE((bool)(cxx14::is_constructible<
                         cxx14::promise<int>, const cxx14::tag<cxx14::promise<int> > &>::value));
  EXPECT_TRUE((bool)(cxx14::is_constructible<
                         cxx14::packaged_task<int()>,
                         const cxx14::tag<cxx14::packaged_task<int()> > &>::value));
  EXPECT_TRUE((bool)(cxx14::is_constructible<
                         cxx14::unique_lock<cxx14::mutex>,
                         const cxx14::tag<cxx14::unique_lock<cxx14::mutex> > &>::value));
}

TEST(ConcurrencyExplicit, ScopedEnumWrapperBoundaries)
{
  EXPECT_FALSE((bool)(cxx14::is_convertible<int, cxx14::launch>::value));
  EXPECT_FALSE((bool)(cxx14::is_convertible<int, cxx14::cv_status>::value));
  EXPECT_FALSE((bool)(cxx14::is_convertible<int, cxx14::future_status>::value));
  EXPECT_FALSE((bool)(cxx14::is_convertible<int, cxx14::future_errc>::value));
  EXPECT_TRUE((bool)(cxx14::is_convertible<cxx14::launch, int>::value));
  EXPECT_TRUE((bool)(cxx14::is_convertible<cxx14::launch, bool>::value));
  EXPECT_TRUE((bool)(cxx14::is_convertible<cxx14::cv_status, int>::value));
  EXPECT_TRUE((bool)(cxx14::is_convertible<cxx14::future_status, int>::value));
  EXPECT_TRUE((bool)(cxx14::is_convertible<cxx14::future_errc, int>::value));
  EXPECT_TRUE((bool)(cxx14::is_convertible<cxx14::launch::_enum,
                                           cxx14::launch>::value));
  EXPECT_TRUE((bool)(cxx14::is_convertible<cxx14::cv_status::_enum,
                                           cxx14::cv_status>::value));

  cxx14::cv_status cs = cxx14::cv_status::timeout;
  int seen = 0;
  switch (cs)
    {
    case cxx14::cv_status::timeout:
      seen = 1;
      break;
    default:
      break;
    }
  EXPECT_EQ(1, seen);
  EXPECT_TRUE(cs == cxx14::cv_status::timeout);
  EXPECT_TRUE(cxx14::cv_status::timeout == cs);
  EXPECT_TRUE(cs != cxx14::cv_status::no_timeout);

  cxx14::future_status fs = cxx14::future_status::ready;
  EXPECT_TRUE(fs == cxx14::future_status::ready);
  fs = cxx14::future_status::deferred;
  EXPECT_TRUE(fs == cxx14::future_status::deferred);

  cxx14::error_code ec = cxx14::future_errc::no_state;
  EXPECT_TRUE(ec == cxx14::make_error_code(cxx14::future_errc::no_state));
  EXPECT_TRUE(ec == cxx14::future_errc::no_state);
}
