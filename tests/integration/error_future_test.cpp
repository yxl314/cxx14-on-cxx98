// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 集成测试（三）：error(exception_ptr/nested_exception) + concurrency(thread/
// promise/future) 的跨线程异常传播链。
//
// 依据：README 的两级公开面承诺 + 各模块契约的跨模块可观察语义：
//   * error #11 current_exception、#12 rethrow_exception、#13 make_exception_ptr、
//     #14 nested_exception、#15 throw_with_nested、#16 rethrow_if_nested；
//   * concurrency #1 thread（可调用体 + 实参构造、join）、#15 future(get/wait)、
//     #17 promise(get_future/set_exception)；
//   * 伞头 cxx14 #1：以上模块经 <cxx14/cxx14.hpp> 一次 include 即组合可用。
//
// 纯 C++98、只 include 伞头、无平台/编译器/语言标准分支。

#include <gtest/gtest.h>

#include <cxx14/cxx14.hpp>

#include <stdexcept>

namespace
{

// 工作线程捕获异常后，把 exception_ptr 交给 promise（而不是重新抛出），
// 由主线程经 future::get 观察原动态类型。
void capture_worker_exception(cxx14::promise<int> *promise)
{
  try
    {
      throw std::runtime_error("worker failure");
    }
  catch (...)
    {
      promise->set_exception(cxx14::current_exception());
    }
}

} // namespace

// CONTRACT: cxx14:1
// CONTRACT: error:11 —— current_exception 捕获当前异常
// CONTRACT: concurrency:17 —— promise::get_future / set_exception
// CONTRACT: concurrency:15 —— future::get 原类型重抛
// CONTRACT: concurrency:1 —— thread 构造 + join
TEST(ErrorFutureChain, WorkerExceptionPropagatesThroughFuture)
{
  cxx14::promise<int> promise;
  cxx14::future<int> result = promise.get_future();
  ASSERT_TRUE(result.valid());

  cxx14::thread worker(&capture_worker_exception, &promise);

  bool caught = false;
  try
    {
      result.get();
    }
  catch (const std::runtime_error &error)
    {
      caught = true;
      EXPECT_STREQ("worker failure", error.what());
    }
  EXPECT_TRUE(caught);

  worker.join();
  EXPECT_FALSE(worker.joinable());
  EXPECT_FALSE(result.valid());
}

// CONTRACT: error:13 —— make_exception_ptr 不抛地包装任意异常对象
// CONTRACT: concurrency:17 —— promise::set_exception 接受 exception_ptr
// CONTRACT: concurrency:15 —— future::get 重抛被包装的异常类型
TEST(ErrorFutureChain, MakeExceptionPtrFeedsFutureDirectly)
{
  cxx14::promise<int> promise;
  cxx14::future<int> result = promise.get_future();

  promise.set_exception(cxx14::make_exception_ptr(42));

  bool caught = false;
  try
    {
      result.get();
    }
  catch (int value)
    {
      caught = true;
      EXPECT_EQ(42, value);
    }
  EXPECT_TRUE(caught);
}

// CONTRACT: error:14 —— nested_exception 捕获当前异常
// CONTRACT: error:15 —— throw_with_nested 包装外层异常
// CONTRACT: error:16 —— rethrow_if_nested 重抛内层异常
// CONTRACT: error:12 —— rethrow_exception 经 exception_ptr 重抛原类型
TEST(ErrorFutureChain, NestedExceptionRoundTripsThroughExceptionPtr)
{
  cxx14::exception_ptr stored;
  try
    {
      try
        {
          throw std::runtime_error("inner");
        }
      catch (...)
        {
          cxx14::throw_with_nested(std::logic_error("outer"));
        }
    }
  catch (const std::logic_error &outer)
    {
      EXPECT_STREQ("outer", outer.what());
      stored = cxx14::current_exception();
    }
  ASSERT_TRUE(stored);

  try
    {
      cxx14::rethrow_exception(stored);
    }
  catch (const std::logic_error &outer)
    {
      bool nested_caught = false;
      try
        {
          cxx14::rethrow_if_nested(outer);
        }
      catch (const std::runtime_error &inner)
        {
          nested_caught = true;
          EXPECT_STREQ("inner", inner.what());
        }
      EXPECT_TRUE(nested_caught);
    }
}
