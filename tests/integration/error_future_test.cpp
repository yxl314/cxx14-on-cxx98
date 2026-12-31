// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/cxx14.hpp>

#include <stdexcept>

namespace
{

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

}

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
