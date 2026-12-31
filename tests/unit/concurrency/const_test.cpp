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

struct Noop
{
  typedef void result_type;
  void operator()() const { }
};

bool same_id_hash(const cxx14::thread::id &__x, const cxx14::thread::id &__y)
{
  return cxx14::hash<cxx14::thread::id>()(__x)
         == cxx14::hash<cxx14::thread::id>()(__y);
}

}

TEST(ConstConcurrency, ConstFutureWaitFamily)
{
  cxx14::promise<int> p;
  cxx14::future<int> f = p.get_future();
  p.set_value(42);
  const cxx14::future<int> &cf = f;
  EXPECT_TRUE(cf.valid());
  cf.wait();
  EXPECT_EQ(cxx14::future_status::ready,
            cf.wait_for(cxx14::chrono::milliseconds(0)));
  EXPECT_EQ(cxx14::future_status::ready,
            cf.wait_until(cxx14::chrono::system_clock::now()));
  EXPECT_EQ(42, f.get());
}

TEST(ConstConcurrency, ConstFutureRefAndVoidWaitFamily)
{
  int value = 7;
  cxx14::promise<int &> pr;
  cxx14::future<int &> fr = pr.get_future();
  pr.set_value(value);
  const cxx14::future<int &> &cfr = fr;
  cfr.wait();
  EXPECT_TRUE(cfr.valid());
  EXPECT_EQ(cxx14::future_status::ready,
            cfr.wait_for(cxx14::chrono::milliseconds(0)));
  EXPECT_EQ(&value, &fr.get());

  cxx14::promise<void> pv;
  cxx14::future<void> fv = pv.get_future();
  pv.set_value();
  const cxx14::future<void> &cfv = fv;
  cfv.wait();
  EXPECT_TRUE(cfv.valid());
  EXPECT_EQ(cxx14::future_status::ready,
            cfv.wait_until(cxx14::chrono::system_clock::now()));
}

TEST(ConstConcurrency, ConstSharedFutureGetAndWait)
{
  cxx14::promise<int> p;
  cxx14::future<int> f = p.get_future();
  cxx14::shared_future<int> sf(cxx14::move(f));
  p.set_value(9);
  const cxx14::shared_future<int> &csf = sf;
  EXPECT_TRUE(csf.valid());
  csf.wait();
  EXPECT_EQ(cxx14::future_status::ready,
            csf.wait_for(cxx14::chrono::milliseconds(0)));
  EXPECT_EQ(9, csf.get());
  EXPECT_EQ(9, csf.get());

  int ref_value = 11;
  cxx14::promise<int &> pr;
  cxx14::future<int &> fr = pr.get_future();
  cxx14::shared_future<int &> sfr(cxx14::move(fr));
  pr.set_value(ref_value);
  const cxx14::shared_future<int &> &csfr = sfr;
  csfr.get() = 12;
  EXPECT_EQ(12, ref_value);
}

TEST(ConstConcurrency, ConstThreadAndId)
{
  cxx14::thread t((Noop()));
  const cxx14::thread &ct = t;
  EXPECT_TRUE(ct.joinable());
  const cxx14::thread::id id = ct.get_id();
  EXPECT_NE(cxx14::thread::id(), id);
  t.join();
  EXPECT_FALSE(ct.joinable());
  EXPECT_EQ(cxx14::thread::id(), ct.get_id());

  const cxx14::thread::id a;
  const cxx14::thread::id b;
  EXPECT_TRUE(a == b);
  EXPECT_FALSE(a != b);
  EXPECT_FALSE(a < b);
  EXPECT_TRUE(a <= b);
  EXPECT_FALSE(a > b);
  EXPECT_TRUE(a >= b);
  EXPECT_TRUE(same_id_hash(a, b));
}

TEST(ConstConcurrency, ConstLocks)
{
  cxx14::mutex m;
  {
    cxx14::unique_lock<cxx14::mutex> lk(m);
    const cxx14::unique_lock<cxx14::mutex> &clk = lk;
    EXPECT_TRUE(clk.owns_lock());
    EXPECT_TRUE(static_cast<bool>(clk));
    EXPECT_EQ(&m, clk.mutex());
  }

  cxx14::shared_timed_mutex sm;
  {
    cxx14::shared_lock<cxx14::shared_timed_mutex> lk(sm);
    const cxx14::shared_lock<cxx14::shared_timed_mutex> &clk = lk;
    EXPECT_TRUE(clk.owns_lock());
    EXPECT_TRUE(static_cast<bool>(clk));
    EXPECT_EQ(&sm, clk.mutex());
  }
}

TEST(ConstConcurrency, ConstPackagedTaskValid)
{
  cxx14::packaged_task<int()> pt((Three()));
  const cxx14::packaged_task<int()> &cpt = pt;
  EXPECT_TRUE(cpt.valid());
  cxx14::future<int> f = pt.get_future();
  pt();
  EXPECT_EQ(3, f.get());
}

TEST(ConstConcurrency, ConstFutureErrorAccessors)
{
  cxx14::future<int> bf;
  {
    cxx14::promise<int> q;
    cxx14::future<int> tmp = q.get_future();
    bf = cxx14::move(tmp);
  }
  try
    {
      bf.get();
      FAIL() << "expected future_error";
    }
  catch (const cxx14::future_error &e)
    {
      const cxx14::future_error &ce = e;
      EXPECT_TRUE(ce.code() == cxx14::future_errc::broken_promise);
      EXPECT_NE(static_cast<const char *>(0), ce.what());
    }
}

TEST(ConstConcurrency, ConstEnumWrappers)
{
  const cxx14::future_status ready = cxx14::future_status::ready;
  const cxx14::future_status timeout = cxx14::future_status::timeout;
  const cxx14::future_status deferred = cxx14::future_status::deferred;
  EXPECT_NE(ready, timeout);
  EXPECT_NE(timeout, deferred);
  EXPECT_NE(ready, deferred);

  bool saw_ready = false;
  switch (ready)
    {
    case cxx14::future_status::ready:
      saw_ready = true;
      break;
    default:
      break;
    }
  EXPECT_TRUE(saw_ready);

  const cxx14::cv_status no_timeout = cxx14::cv_status::no_timeout;
  const cxx14::cv_status to = cxx14::cv_status::timeout;
  EXPECT_NE(no_timeout, to);

  const cxx14::launch both = cxx14::launch::async | cxx14::launch::deferred;
  EXPECT_EQ(both, cxx14::launch::async | cxx14::launch::deferred);
  const cxx14::launch async_only = cxx14::launch::async;
  EXPECT_EQ(cxx14::launch::async, async_only & cxx14::launch::async);

  const cxx14::future_errc err = cxx14::future_errc::no_state;
  EXPECT_EQ(err, cxx14::future_errc::no_state);
}

TEST(ConstConcurrency, ConstFutureTransferIsRejected)
{

  cxx14::promise<int> p;
  cxx14::future<int> f = p.get_future();
  const cxx14::future<int> cf(cxx14::move(f));
  p.set_value(19);
  cf.wait();
  EXPECT_TRUE(cf.valid());

  cxx14::promise<int> q;
  cxx14::future<int> qf = q.get_future();
  cxx14::future<int> qg(cxx14::move(qf));
  EXPECT_FALSE(qf.valid());
  q.set_value(2);
  EXPECT_EQ(2, qg.get());
}

TEST(ConstConcurrency, TransferredFutureThrowsNoState)
{
  cxx14::promise<int> p;
  cxx14::future<int> f = p.get_future();
  cxx14::future<int> g(cxx14::move(f));
  EXPECT_FALSE(f.valid());
  EXPECT_TRUE(g.valid());
  EXPECT_THROW(f.wait(), cxx14::future_error);
  EXPECT_THROW(f.wait_for(cxx14::chrono::milliseconds(0)),
               cxx14::future_error);
  p.set_value(1);
  EXPECT_EQ(1, g.get());
}
