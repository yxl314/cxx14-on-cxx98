// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/concurrency/concurrency.hpp>
#include <cxx14/error/error.hpp>

#include <stdexcept>

namespace
{

bool starts_with(const char *s, const char *prefix)
{
  while (*prefix != '\0')
    {
      if (*s != *prefix)
        return false;
      ++s;
      ++prefix;
    }
  return true;
}

bool code_is(const cxx14::future_error &__e, cxx14::future_errc __errc)
{
  return __e.code() == cxx14::make_error_code(__errc);
}

template <typename _Promise>
void set_current_exception(_Promise &__p)
{
  try
    {
      throw 1;
    }
  catch (...)
    {
      __p.set_exception(cxx14::current_exception());
    }
}

}

TEST(Promise, ValueRoundTrip)
{
  cxx14::promise<int> p;
  cxx14::future<int> f = p.get_future();
  EXPECT_TRUE(f.valid());
  p.set_value(13);
  EXPECT_EQ(13, f.get());
}

TEST(Promise, GetFutureTwiceThrows)
{
  cxx14::promise<int> p;
  cxx14::future<int> f = p.get_future();
  try
    {
      cxx14::future<int> again = p.get_future();
      FAIL() << "第二次 get_future 必须抛 future_error";
    }
  catch (const cxx14::future_error &e)
    {
      EXPECT_TRUE(code_is(e, cxx14::future_errc::future_already_retrieved));
    }
  p.set_value(3);
  EXPECT_EQ(3, f.get());
}

TEST(Promise, SetValueTwiceThrows)
{
  cxx14::promise<int> p;
  cxx14::future<int> f = p.get_future();
  p.set_value(1);
  try
    {
      p.set_value(2);
      FAIL() << "第二次 set_value 必须抛 future_error";
    }
  catch (const cxx14::future_error &e)
    {
      EXPECT_TRUE(code_is(e, cxx14::future_errc::promise_already_satisfied));
    }
  EXPECT_EQ(1, f.get());
}

TEST(Promise, SetExceptionTwiceThrows)
{
  cxx14::promise<void> p;
  cxx14::future<void> f = p.get_future();
  set_current_exception(p);
  try
    {
      set_current_exception(p);
      FAIL() << "第二次 set_exception 必须抛 future_error";
    }
  catch (const cxx14::future_error &e)
    {
      EXPECT_TRUE(code_is(e, cxx14::future_errc::promise_already_satisfied));
    }
  EXPECT_THROW(f.get(), int);
}

TEST(Promise, DestructedBreaksFutureValue)
{
  cxx14::future<int> f;
  {
    cxx14::promise<int> p;
    cxx14::future<int> temp = p.get_future();
    f = cxx14::move(temp);
  }
  try
    {
      f.get();
      FAIL() << "promise 未 set_value 即析构 → get 必须抛 broken_promise";
    }
  catch (const cxx14::future_error &e)
    {
      EXPECT_TRUE(code_is(e, cxx14::future_errc::broken_promise));
    }
}

TEST(Promise, DestructedBreaksFutureReference)
{
  cxx14::future<int &> f;
  {
    cxx14::promise<int &> p;
    cxx14::future<int &> temp = p.get_future();
    f = cxx14::move(temp);
  }
  try
    {
      f.get();
      FAIL() << "promise 未 set_value 即析构 → get 必须抛 broken_promise";
    }
  catch (const cxx14::future_error &e)
    {
      EXPECT_TRUE(code_is(e, cxx14::future_errc::broken_promise));
    }
}

TEST(Promise, DestructedBreaksFutureVoid)
{
  cxx14::future<void> f;
  {
    cxx14::promise<void> p;
    cxx14::future<void> temp = p.get_future();
    f = cxx14::move(temp);
  }
  EXPECT_THROW(f.get(), cxx14::future_error);
  cxx14::future<void> f2;
  {
    cxx14::promise<void> p;
    cxx14::future<void> temp = p.get_future();
    f2 = cxx14::move(temp);
  }
  try
    {
      f2.get();
      FAIL() << "promise 未 set_value 即析构 → get 必须抛 broken_promise";
    }
  catch (const cxx14::future_error &e)
    {
      EXPECT_TRUE(code_is(e, cxx14::future_errc::broken_promise));
    }
}

TEST(Promise, SetExceptionPropagatesOriginalType)
{
  cxx14::promise<int> p;
  cxx14::future<int> f = p.get_future();
  set_current_exception(p);
  EXPECT_THROW(f.get(), int);
}

TEST(Promise, ReferenceForm)
{
  cxx14::promise<int &> p;
  cxx14::future<int &> f = p.get_future();
  int value = 5;
  p.set_value(value);
  EXPECT_EQ(&value, &f.get());
}

TEST(Promise, VoidForm)
{
  cxx14::promise<void> p;
  cxx14::future<void> f = p.get_future();
  EXPECT_TRUE(f.valid());
  p.set_value();
  EXPECT_NO_THROW(f.get());
  EXPECT_FALSE(f.valid());
}

TEST(Promise, TagMoveAndSwapForms)
{
  cxx14::promise<int> p;
  cxx14::future<int> f = p.get_future();
  cxx14::promise<int> p2(cxx14::move(p));
  p2.set_value(13);
  EXPECT_EQ(13, f.get());

  cxx14::promise<int> p3;
  cxx14::future<int> f3 = p3.get_future();
  cxx14::promise<int> p4;
  p4 = cxx14::move(p3);
  p4.set_value(17);
  EXPECT_EQ(17, f3.get());

  cxx14::promise<int> s1;
  cxx14::promise<int> s2;
  cxx14::future<int> g1 = s1.get_future();
  cxx14::future<int> g2 = s2.get_future();
  s1.swap(s2);
  s1.set_value(1);
  s2.set_value(2);
  EXPECT_EQ(2, g1.get());
  EXPECT_EQ(1, g2.get());
}

TEST(Promise, ReferenceAndVoidMoveForms)
{
  cxx14::promise<int &> pr;
  cxx14::future<int &> fr = pr.get_future();
  cxx14::promise<int &> pr2(cxx14::move(pr));
  int x = 3;
  pr2.set_value(x);
  EXPECT_EQ(&x, &fr.get());

  cxx14::promise<void> pv;
  cxx14::future<void> fv = pv.get_future();
  cxx14::promise<void> pv2;
  pv2 = cxx14::move(pv);
  pv2.set_value();
  EXPECT_NO_THROW(fv.get());
}

TEST(Promise, MovedFromDestructorKeepsStateAlive)
{
  cxx14::future<int> f;
  {
    cxx14::promise<int> p;
    cxx14::future<int> temp = p.get_future();
    f = cxx14::move(temp);
    cxx14::promise<int> moved(cxx14::move(p));
    (void) p;
    moved.set_value(29);
  }
  EXPECT_EQ(29, f.get());
}

TEST(FutureError, ErrcValuesAndTrait)
{
  const cxx14::future_errc a = cxx14::future_errc::future_already_retrieved;
  const cxx14::future_errc b = cxx14::future_errc::promise_already_satisfied;
  const cxx14::future_errc c = cxx14::future_errc::no_state;
  const cxx14::future_errc d = cxx14::future_errc::broken_promise;
  EXPECT_NE(static_cast<int>(a), static_cast<int>(b));
  EXPECT_NE(static_cast<int>(a), static_cast<int>(c));
  EXPECT_NE(static_cast<int>(a), static_cast<int>(d));
  EXPECT_NE(static_cast<int>(b), static_cast<int>(c));
  EXPECT_NE(static_cast<int>(b), static_cast<int>(d));
  EXPECT_NE(static_cast<int>(c), static_cast<int>(d));

  EXPECT_TRUE((cxx14::is_error_code_enum<cxx14::future_errc>::value));
}

TEST(FutureError, CategoryNameAndErrorCodeFactories)
{
  const cxx14::error_category &cat = cxx14::future_category();
  EXPECT_STREQ("future", cat.name());

  const cxx14::error_code ec =
      cxx14::make_error_code(cxx14::future_errc::no_state);
  EXPECT_TRUE(&ec.category() == &cat);
  EXPECT_EQ(static_cast<int>(cxx14::future_errc::no_state), ec.value());
  EXPECT_FALSE(ec.message().empty());

  const cxx14::error_condition cond =
      cxx14::make_error_condition(cxx14::future_errc::broken_promise);
  EXPECT_TRUE(&cond.category() == &cat);
  EXPECT_EQ(static_cast<int>(cxx14::future_errc::broken_promise), cond.value());
}

TEST(FutureError, CategoryMessages)
{
  const cxx14::error_category &cat = cxx14::future_category();
  EXPECT_STREQ("future already retrieved", cat.message(static_cast<int>(
                cxx14::future_errc::future_already_retrieved)).c_str());
  EXPECT_STREQ("promise already satisfied", cat.message(static_cast<int>(
                cxx14::future_errc::promise_already_satisfied)).c_str());
  EXPECT_STREQ("no state", cat.message(static_cast<int>(cxx14::future_errc::no_state)).c_str());
  EXPECT_STREQ("broken promise", cat.message(static_cast<int>(cxx14::future_errc::broken_promise)).c_str());
  EXPECT_STREQ("unknown future error", cat.message(99).c_str());
}

TEST(FutureError, WhatPrefixAndCode)
{
  const char *prefix = "std::future_error: ";
  cxx14::future_error err(
      cxx14::make_error_code(cxx14::future_errc::broken_promise));
  const char *w = err.what();
  ASSERT_TRUE(w != 0);
  EXPECT_TRUE(starts_with(w, prefix));
  EXPECT_TRUE(err.code()
              == cxx14::make_error_code(cxx14::future_errc::broken_promise));
}

TEST(FutureError, CaughtAsLogicError)
{
  bool caught = false;
  try
    {
      throw cxx14::future_error(
          cxx14::make_error_code(cxx14::future_errc::no_state));
    }
  catch (const std::logic_error &e)
    {
      caught = true;
      EXPECT_TRUE(starts_with(e.what(), "std::future_error: "));
    }
  EXPECT_TRUE(caught) << "future_error 未按 logic_error 捕获";
}
