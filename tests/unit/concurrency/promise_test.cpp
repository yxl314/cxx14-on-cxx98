// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// promise 单元测试（值 / T& / void 三形态）与 future 错误设施：
// get_future、set_value/set_exception、重复/失效错误路径、析构 broken_promise、
// tag 移动/交换、future_error / future_errc / future_category / make_error_code。
//
// 契约行：docs/test-contract/concurrency.md #17 / #20。
// 单线程路径全部同步执行；无 sleep、无调度依赖。

#include <gtest/gtest.h>

#include <cxx14/concurrency/concurrency.hpp>
#include <cxx14/error/error.hpp>

#include <cstring>
#include <stdexcept>
#include <string>

namespace
{

bool code_is(const cxx14::future_error &__e, cxx14::future_errc __errc)
{
  return __e.code() == cxx14::make_error_code(__errc);
}

// 在 set_exception 之前把当前异常保存到 promise 的辅助体。
template <typename _Promise>
void set_current_exception(_Promise &__p)
{
  try
    {
      throw std::runtime_error("promise boom");
    }
  catch (...)
    {
      __p.set_exception(cxx14::current_exception());
    }
}

} // namespace

// CONTRACT: concurrency:17
// 值形态：promise/future 配对，set_value 后 get 得到值。
TEST(Promise, ValueRoundTrip)
{
  cxx14::promise<int> p;
  cxx14::future<int> f = p.get_future();
  EXPECT_TRUE(f.valid());
  p.set_value(13);
  EXPECT_EQ(13, f.get());
}

// CONTRACT: concurrency:17
// get_future 第二次抛 future_error(future_already_retrieved)；已取得的 future 仍可用。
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

// CONTRACT: concurrency:17
// 重复 set_value 抛 promise_already_satisfied；已设置的值保持不变。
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

// CONTRACT: concurrency:17
// 重复 set_exception 抛 promise_already_satisfied；已存异常仍由 get 重抛。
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
  EXPECT_THROW(f.get(), std::runtime_error);
}

// CONTRACT: concurrency:17
// 未 set 的 promise 析构：future::get 抛 broken_promise（值形态）。
TEST(Promise, DestructedBreaksFutureValue)
{
  cxx14::future<int> f;
  {
    cxx14::promise<int> p;
    cxx14::future<int> temp = p.get_future();
    f = cxx14::move(temp); // 1.0.8：拷贝赋值已封印，转移用 tag 赋值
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

// CONTRACT: concurrency:17
// 未 set 的 promise 析构：引用形态同样 broken_promise。
TEST(Promise, DestructedBreaksFutureReference)
{
  cxx14::future<int &> f;
  {
    cxx14::promise<int &> p;
    cxx14::future<int &> temp = p.get_future();
    f = cxx14::move(temp); // 1.0.8：拷贝赋值已封印，转移用 tag 赋值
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

// CONTRACT: concurrency:17
// 未 set 的 promise 析构：void 形态同样 broken_promise。
TEST(Promise, DestructedBreaksFutureVoid)
{
  cxx14::future<void> f;
  {
    cxx14::promise<void> p;
    cxx14::future<void> temp = p.get_future();
    f = cxx14::move(temp); // 1.0.8：拷贝赋值已封印，转移用 tag 赋值
  }
  EXPECT_THROW(f.get(), cxx14::future_error);
  cxx14::future<void> f2;
  {
    cxx14::promise<void> p;
    cxx14::future<void> temp = p.get_future();
    f2 = cxx14::move(temp); // 1.0.8：拷贝赋值已封印，转移用 tag 赋值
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

// CONTRACT: concurrency:17
// set_exception：异常跨线程/跨调用由 future::get 重抛原类型。
TEST(Promise, SetExceptionPropagatesOriginalType)
{
  cxx14::promise<int> p;
  cxx14::future<int> f = p.get_future();
  set_current_exception(p);
  EXPECT_THROW(f.get(), std::runtime_error);
}

// CONTRACT: concurrency:17
// 引用形态：set_value(T&) 后 get 返回同一对象的引用。
TEST(Promise, ReferenceForm)
{
  cxx14::promise<int &> p;
  cxx14::future<int &> f = p.get_future();
  int value = 5;
  p.set_value(value);
  EXPECT_EQ(&value, &f.get());
}

// CONTRACT: concurrency:17
// void 形态：set_value() 后 get 正常返回。
TEST(Promise, VoidForm)
{
  cxx14::promise<void> p;
  cxx14::future<void> f = p.get_future();
  EXPECT_TRUE(f.valid());
  p.set_value();
  EXPECT_NO_THROW(f.get());
  EXPECT_FALSE(f.valid());
}

// CONTRACT: concurrency:17
// CONTRACT: concurrency:26
// tag 移动构造 / 移动赋值 / 成员 swap / 自由 swap（值形态）。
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
  EXPECT_EQ(2, g1.get());   // s1 的共享状态已换给 s2
  EXPECT_EQ(1, g2.get());
}

// CONTRACT: concurrency:17
// CONTRACT: concurrency:26
// 引用/void 形态的 tag 移动与自由 swap。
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

// CONTRACT: concurrency:17
// moved-from promise 析构不崩、不误报：其共享状态已转移，future 仍由新 promise 满足。
TEST(Promise, MovedFromDestructorKeepsStateAlive)
{
  cxx14::future<int> f;
  {
    cxx14::promise<int> p;
    cxx14::future<int> temp = p.get_future();
    f = cxx14::move(temp); // 1.0.8：拷贝赋值已封印，转移用 tag 赋值
    cxx14::promise<int> moved(cxx14::move(p));
    // p（moved-from）先于 moved 析构：不得把仍有效的共享状态标记为 broken。
    (void) p;
    moved.set_value(29);
  }
  EXPECT_EQ(29, f.get());
}

// CONTRACT: concurrency:20
// future_errc 四值互不相同；is_error_code_enum<future_errc> 为 true。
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

// CONTRACT: concurrency:20
// future_category：name=="future"；make_error_code/condition 使用同一类别。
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

// CONTRACT: concurrency:20
// future_category::message：四个错误码的文本与未知码的兜底文本。
TEST(FutureError, CategoryMessages)
{
  const cxx14::error_category &cat = cxx14::future_category();
  EXPECT_EQ(std::string("future already retrieved"),
            cat.message(static_cast<int>(
                cxx14::future_errc::future_already_retrieved)));
  EXPECT_EQ(std::string("promise already satisfied"),
            cat.message(static_cast<int>(
                cxx14::future_errc::promise_already_satisfied)));
  EXPECT_EQ(std::string("no state"),
            cat.message(static_cast<int>(cxx14::future_errc::no_state)));
  EXPECT_EQ(std::string("broken promise"),
            cat.message(static_cast<int>(cxx14::future_errc::broken_promise)));
  EXPECT_EQ(std::string("unknown future error"), cat.message(99));
}

// CONTRACT: concurrency:20
// future_error：what() 前缀必须是 "std::future_error: "；code() 保留错误码。
TEST(FutureError, WhatPrefixAndCode)
{
  const char *prefix = "std::future_error: ";
  cxx14::future_error err(
      cxx14::make_error_code(cxx14::future_errc::broken_promise));
  const char *w = err.what();
  ASSERT_TRUE(w != 0);
  EXPECT_EQ(std::string(prefix), std::string(w, std::strlen(prefix)));
  EXPECT_TRUE(err.code()
              == cxx14::make_error_code(cxx14::future_errc::broken_promise));
}

// CONTRACT: concurrency:20
// future_error 派生自 logic_error，可按 logic_error 捕获。
TEST(FutureError, CaughtAsLogicError)
{
  // throw 在 try 内、catch 内 return 的写法在 MSVC /Od + /W4 下会让 try/catch
  // 之后的 FAIL() 被判为 C4702 不可达代码（/WX 下构建失败）。改用「catch 命中
  // 置位 + try/catch 之后统一断言」形态，断言强度不变。
  bool caught = false;
  try
    {
      throw cxx14::future_error(
          cxx14::make_error_code(cxx14::future_errc::no_state));
    }
  catch (const std::logic_error &e)
    {
      caught = true;
      EXPECT_TRUE(std::string(e.what()).find("std::future_error: ")
                  == 0u);
    }
  EXPECT_TRUE(caught) << "future_error 未按 logic_error 捕获";
}
