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

cxx14::future<int> make_future(cxx14::promise<int> &__p)
{
  return __p.get_future();
}

}

TEST(ConcurrencyRef, FuturePrvalueInitializationAndConstReads)
{
  cxx14::promise<int> p1;
  cxx14::future<int> a = p1.get_future();
  EXPECT_TRUE(a.valid());

  cxx14::promise<int> p2;
  cxx14::future<int> b(p2.get_future());
  EXPECT_TRUE(b.valid());

  cxx14::promise<int> p3;
  cxx14::future<int> c = make_future(p3);
  EXPECT_TRUE(c.valid());

  p3.set_value(42);
  const cxx14::future<int> &cc = c;
  cc.wait();
  EXPECT_EQ(cxx14::future_status::ready,
            cc.wait_for(cxx14::chrono::milliseconds(0)));
  EXPECT_EQ(42, c.get());
}

TEST(ConcurrencyRef, FutureConstBoundaryTraits)
{
  typedef cxx14::future<int> fut;

  EXPECT_TRUE((bool)(cxx14::is_constructible<fut,
                                   const cxx14::tag<fut> &>::value));
}

TEST(ConcurrencyRef, FutureLvalueCopyIsSealed)
{
  cxx14::promise<int> p;
  cxx14::future<int> f = p.get_future();
  cxx14::future<int> g(cxx14::move(f));
  EXPECT_FALSE(f.valid());
  EXPECT_TRUE(g.valid());
  EXPECT_THROW(f.wait(), cxx14::future_error);
  p.set_value(9);
  EXPECT_EQ(9, g.get());
}

TEST(ConcurrencyRef, SharedFutureCopyAndConstBoundary)
{
  typedef cxx14::shared_future<int> sfut;
  EXPECT_TRUE((bool)(cxx14::is_constructible<sfut, const sfut &>::value));
  EXPECT_TRUE((bool)(cxx14::is_copy_constructible<sfut>::value));
  EXPECT_TRUE((bool)(cxx14::is_copy_assignable<sfut>::value));

  cxx14::promise<int> p;
  cxx14::future<int> f = p.get_future();
  cxx14::shared_future<int> sf(cxx14::move(f));
  p.set_value(7);
  const cxx14::shared_future<int> &csf = sf;
  EXPECT_EQ(7, csf.get());
  EXPECT_EQ(7, csf.get());
  cxx14::shared_future<int> copy(csf);
  EXPECT_EQ(7, copy.get());
}

TEST(ConcurrencyRef, MoveOnlyTypesConstBoundaryAndCarrierForms)
{

  cxx14::thread t1((Three()));
  cxx14::thread t2(cxx14::move(t1));
  EXPECT_FALSE(t1.joinable());
  EXPECT_TRUE(t2.joinable());
  cxx14::thread t3;
  t3 = cxx14::move(t2);
  EXPECT_FALSE(t2.joinable());
  t3.join();

  cxx14::promise<int> p;
  cxx14::promise<int> p2(cxx14::move(p));
  cxx14::future<int> pf = p2.get_future();
  p2.set_value(11);
  EXPECT_EQ(11, pf.get());

  cxx14::packaged_task<int()> pt((Three()));
  cxx14::packaged_task<int()> pt2(cxx14::move(pt));
  cxx14::future<int> ptf = pt2.get_future();
  pt2();
  EXPECT_EQ(3, ptf.get());

  cxx14::mutex m;
  cxx14::unique_lock<cxx14::mutex> lk(m, cxx14::defer_lock);
  cxx14::unique_lock<cxx14::mutex> lk2(cxx14::move(lk));
  EXPECT_FALSE(lk.owns_lock());
  EXPECT_FALSE(lk2.owns_lock());
  lk2.lock();
  lk2.unlock();
}

TEST(ConcurrencyRef, ConstRvalueAndTemporaryMemberCalls)
{
  cxx14::promise<int> p;
  cxx14::future<int> f = p.get_future();
  p.set_value(1);
  const cxx14::future<int> cf(cxx14::move(f));
  EXPECT_TRUE(cxx14::move(cf).valid());
  cxx14::move(cf).wait();

  cxx14::promise<int> q;
  cxx14::future<int> sf_src = q.get_future();
  cxx14::shared_future<int> sf(cxx14::move(sf_src));
  q.set_value(2);
  const cxx14::shared_future<int> &csf = sf;
  EXPECT_EQ(2, cxx14::move(csf).get());

  cxx14::promise<int> r;
  EXPECT_EQ(cxx14::future_status::timeout,
            r.get_future().wait_for(cxx14::chrono::milliseconds(0)));
}
