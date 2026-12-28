// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/concurrency/concurrency.hpp>

#include <gtest/gtest.h>

#include <chrono>
#include <condition_variable>
#include <future>
#include <mutex>
#include <shared_mutex>
#include <thread>
#include <type_traits>
#include <utility>

namespace
{

const cxx14::defer_lock_t  c_defer_default;
const cxx14::try_to_lock_t c_try_default;
const cxx14::adopt_lock_t  c_adopt_default;
const cxx14::defer_lock_t  c_defer_copy(cxx14::defer_lock);
const cxx14::try_to_lock_t c_try_copy(cxx14::try_to_lock);
const cxx14::adopt_lock_t  c_adopt_copy(cxx14::adopt_lock);

const cxx14::cv_status c_cv_default;
const cxx14::cv_status c_cv_nt(cxx14::cv_status::no_timeout);
const cxx14::cv_status c_cv_to(cxx14::cv_status::timeout);
const cxx14::cv_status::_enum c_cv_e_nt = c_cv_nt;
const cxx14::cv_status::_enum c_cv_e_to = c_cv_to;

const cxx14::future_errc c_fe_default;
const cxx14::future_errc c_fe_far(cxx14::future_errc::future_already_retrieved);
const cxx14::future_errc c_fe_pas(cxx14::future_errc::promise_already_satisfied);
const cxx14::future_errc c_fe_ns(cxx14::future_errc::no_state);
const cxx14::future_errc c_fe_bp(cxx14::future_errc::broken_promise);
const cxx14::future_errc::_enum c_fe_e_far = c_fe_far;
const cxx14::future_errc::_enum c_fe_e_bp = c_fe_bp;

const cxx14::future_status c_fs_default;
const cxx14::future_status c_fs_ready(cxx14::future_status::ready);
const cxx14::future_status c_fs_timeout(cxx14::future_status::timeout);
const cxx14::future_status c_fs_deferred(cxx14::future_status::deferred);
const cxx14::future_status::_enum c_fs_e_deferred = c_fs_deferred;

const cxx14::launch c_l_default;
const cxx14::launch c_l_async(cxx14::launch::async);
const cxx14::launch c_l_deferred(cxx14::launch::deferred);
const cxx14::launch c_l_any(cxx14::launch::any);
const cxx14::launch::_enum c_l_e_async = c_l_async;
const cxx14::launch::_enum c_l_e_any = c_l_any;

const cxx14::launch c_l_or = c_l_async | c_l_deferred;
const cxx14::launch c_l_and = c_l_or & c_l_async;
const cxx14::launch c_l_xor = c_l_or ^ c_l_async;
const cxx14::launch c_l_not_async = ~c_l_async;
const cxx14::launch c_l_not_deferred = ~c_l_deferred;
const cxx14::launch c_l_not_any = ~c_l_any;
const cxx14::launch c_l_enum_or = cxx14::launch::async | cxx14::launch::deferred;
const cxx14::launch c_l_enum_xor = cxx14::launch::async ^ cxx14::launch::deferred;
const cxx14::launch c_l_enum_and = cxx14::launch::any & cxx14::launch::async;
const cxx14::launch c_l_enum_not = ~cxx14::launch::async;

const cxx14::launch c_l_mix_or = c_l_any | cxx14::launch::deferred;
const cxx14::launch c_l_mix_and = c_l_any & cxx14::launch::async;
const cxx14::launch c_l_mix_xor = cxx14::launch::deferred ^ c_l_or;
const cxx14::launch c_l_mix_eor = cxx14::launch::any | c_l_any;
const cxx14::launch c_l_mix_eand = cxx14::launch::any & c_l_async;

const cxx14::mutex c_m_default{};
const cxx14::once_flag c_of_default{};

TEST(ConcurrencyConstexpr, ConstexprTagsDriveScopedLocks)
{
  cxx14::mutex m;
  {
    cxx14::unique_lock<cxx14::mutex> lk(m, c_defer_default);
    EXPECT_FALSE(lk.owns_lock());
    lk.lock();
    EXPECT_TRUE(lk.owns_lock());
    lk.unlock();
    EXPECT_FALSE(lk.owns_lock());
  }
  {
    cxx14::unique_lock<cxx14::mutex> lk(m, c_try_default);
    EXPECT_TRUE(lk.owns_lock());
    lk.unlock();
    EXPECT_FALSE(lk.owns_lock());
  }
  m.lock();
  {
    cxx14::unique_lock<cxx14::mutex> lk(m, c_adopt_default);
    EXPECT_TRUE(lk.owns_lock());
  }
  {
    cxx14::unique_lock<cxx14::mutex> lk(m, c_defer_copy);
    EXPECT_FALSE(lk.owns_lock());
  }
  {
    cxx14::unique_lock<cxx14::mutex> lk(m, c_try_copy);
    EXPECT_TRUE(lk.owns_lock());
    lk.unlock();
    EXPECT_FALSE(lk.owns_lock());
  }
  m.lock();
  {
    cxx14::unique_lock<cxx14::mutex> lk(m, c_adopt_copy);
    EXPECT_TRUE(lk.owns_lock());
  }
  EXPECT_TRUE(m.try_lock());
  m.unlock();
}

TEST(ConcurrencyConstexpr, CarrierValuesMatchGcc64Reference)
{
  EXPECT_EQ(static_cast<int>(c_cv_nt), 0);
  EXPECT_EQ(static_cast<int>(c_cv_to), 1);
  EXPECT_EQ(static_cast<int>(c_fe_far), 1);
  EXPECT_EQ(static_cast<int>(c_fe_pas), 2);
  EXPECT_EQ(static_cast<int>(c_fe_ns), 3);
  EXPECT_EQ(static_cast<int>(c_fe_bp), 4);
  EXPECT_EQ(static_cast<int>(c_fs_ready), 0);
  EXPECT_EQ(static_cast<int>(c_fs_timeout), 1);
  EXPECT_EQ(static_cast<int>(c_fs_deferred), 2);
  EXPECT_EQ(static_cast<int>(c_l_async), 1);
  EXPECT_EQ(static_cast<int>(c_l_deferred), 2);
  EXPECT_EQ(static_cast<int>(c_l_any), 3);
  EXPECT_EQ(static_cast<int>(c_l_not_async), -2);
  EXPECT_EQ(static_cast<int>(c_l_not_deferred), -3);
  EXPECT_EQ(static_cast<int>(c_l_not_any), -4);

  cxx14::launch l = c_l_any;
  l &= c_l_async;
  EXPECT_EQ(static_cast<int>(l), 1);
  l |= c_l_deferred;
  EXPECT_EQ(static_cast<int>(l), 3);
  l ^= c_l_deferred;
  EXPECT_EQ(static_cast<int>(l), 1);
}

TEST(ConcurrencyConstexpr, FutureStatusInObservableWait)
{
  cxx14::promise<int> p;
  cxx14::future<int> f = p.get_future();
  EXPECT_TRUE(f.valid());
  EXPECT_EQ(static_cast<int>(f.wait_for(cxx14::chrono::milliseconds(0))),
            static_cast<int>(cxx14::future_status::timeout));
  p.set_value(7);
  EXPECT_EQ(static_cast<int>(f.wait_for(cxx14::chrono::milliseconds(0))),
            static_cast<int>(cxx14::future_status::ready));
  EXPECT_EQ(f.get(), 7);
  EXPECT_FALSE(f.valid());
}

TEST(ConcurrencyConstexpr, FutureErrcValuesInObservableError)
{
  EXPECT_EQ(cxx14::make_error_code(cxx14::future_errc::future_already_retrieved).value(), 1);
  EXPECT_EQ(cxx14::make_error_code(cxx14::future_errc::promise_already_satisfied).value(), 2);
  EXPECT_EQ(cxx14::make_error_code(cxx14::future_errc::no_state).value(), 3);
  EXPECT_EQ(cxx14::make_error_code(cxx14::future_errc::broken_promise).value(), 4);

  cxx14::future<int> f;
  {
    cxx14::promise<int> p;
    cxx14::future<int> tmp = p.get_future();
    f = cxx14::move(tmp);
  }
  try
    {
      (void)f.get();
      FAIL() << "promise 未赋值即析构，future::get() 应抛出 future_error";
    }
  catch (const cxx14::future_error &e)
    {
      EXPECT_EQ(e.code().value(), 4);
      EXPECT_TRUE(e.code() == cxx14::future_errc::broken_promise);
      EXPECT_NE(static_cast<const char *>(0), e.what());
    }
}

struct OnceCounter
{
  int *calls;
  void operator()() const { ++*calls; }
};

TEST(ConcurrencyConstexpr, MutexAndOnceFlagConstexprObjectsUsableAtRuntime)
{
  const void *pm = &c_m_default;
  const void *pf = &c_of_default;
  EXPECT_NE(static_cast<const void *>(0), pm);
  EXPECT_NE(static_cast<const void *>(0), pf);

  cxx14::mutex m;
  m.lock();
  EXPECT_FALSE(m.try_lock());
  m.unlock();
  EXPECT_TRUE(m.try_lock());
  m.unlock();

  cxx14::once_flag flag;
  int calls = 0;
  OnceCounter body;
  body.calls = &calls;
  cxx14::call_once(flag, body);
  cxx14::call_once(flag, body);
  EXPECT_EQ(calls, 1);
}

}
