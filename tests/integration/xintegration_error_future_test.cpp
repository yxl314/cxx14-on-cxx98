// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/cxx14.hpp>

#include <stdexcept>
#include <string>

#include "integration/xintegration_error_future_test_shared.hpp"

namespace
{

struct CustomError
{
  int code;

  explicit CustomError(int __code) : code(__code) { }
};

struct SetSystemErrorWorker
{
  cxx14::promise<int> *promise;
  cxx14::error_code code;

  void operator()() const
  {
    promise->set_exception(
      cxx14::make_exception_ptr(cxx14::system_error(code, "worker failed")));
  }
};

struct NestedChainWorker
{
  cxx14::promise<int> *promise;

  void operator()() const
  {
    try
      {
        try
          {
            throw CustomError(7);
          }
        catch (...)
          {
            cxx14::throw_with_nested(
              cxx14::system_error(cxx14::make_error_code(cxx14::errc::io_error),
                                  "outer-layer"));
          }
      }
    catch (...)
      {
        promise->set_exception(cxx14::current_exception());
      }
  }
};

}

TEST(IntegrationErrorFuture, SystemErrorPropagatesAcrossThreadViaPromise)
{
  const cxx14::error_code ec =
    cxx14::make_error_code(cxx14::errc::io_error);
  EXPECT_TRUE(ec);
  EXPECT_TRUE(ec == cxx14::errc::io_error);
  EXPECT_FALSE(ec == cxx14::errc::file_exists);

  cxx14::promise<int> promise;
  cxx14::future<int> future = promise.get_future();

  SetSystemErrorWorker worker;
  worker.promise = &promise;
  worker.code = ec;
  cxx14::thread setter(worker);
  setter.join();

  bool caught = false;
  try
    {
      future.get();
    }
  catch (const cxx14::system_error &error)
    {
      caught = true;
      EXPECT_EQ(ec, error.code());
      EXPECT_TRUE(error.code() == cxx14::errc::io_error);
      EXPECT_TRUE(std::string(error.what()).find("worker failed")
                  != std::string::npos);
    }
  EXPECT_TRUE(caught);

  cxx14::promise<int> second_promise;
  cxx14::future<int> second_future = second_promise.get_future();
  second_promise.set_exception(
    cxx14::make_exception_ptr(
      cxx14::system_error(ec, "base-catch")));

  bool caught_as_runtime_error = false;
  try
    {
      second_future.get();
    }
  catch (const std::runtime_error &error)
    {
      caught_as_runtime_error = true;
      EXPECT_TRUE(std::string(error.what()).find("base-catch")
                  != std::string::npos);
    }
  EXPECT_TRUE(caught_as_runtime_error);
}

TEST(IntegrationErrorFuture, NestedExceptionChainAcrossThreadAndSharedFuture)
{
  cxx14::promise<int> promise;
  cxx14::future<int> future = promise.get_future();

  NestedChainWorker worker;
  worker.promise = &promise;
  cxx14::thread thrower(worker);
  thrower.join();

  bool outer_seen = false;
  bool inner_seen = false;
  try
    {
      future.get();
    }
  catch (const cxx14::system_error &outer)
    {
      outer_seen = true;
      EXPECT_TRUE(std::string(outer.what()).find("outer-layer")
                  != std::string::npos);
      try
        {
          cxx14::rethrow_if_nested(outer);
        }
      catch (const CustomError &inner)
        {
          inner_seen = true;
          EXPECT_EQ(7, inner.code);
        }
    }
  EXPECT_TRUE(outer_seen);
  EXPECT_TRUE(inner_seen);

  bool plain_rethrown = false;
  try
    {
      CustomError plain(5);
      cxx14::rethrow_if_nested(plain);
    }
  catch (...)
    {
      plain_rethrown = true;
    }
  EXPECT_FALSE(plain_rethrown);

  cxx14::promise<int> shared_promise;
  cxx14::shared_future<int> shared =
    shared_promise.get_future().share();
  shared_promise.set_exception(cxx14::make_exception_ptr(CustomError(3)));

  int throws = 0;
  for (int i = 0; i < 2; ++i)
    {
      try
        {
          shared.get();
        }
      catch (const CustomError &error)
        {
          ++throws;
          EXPECT_EQ(3, error.code);
        }
    }
  EXPECT_EQ(2, throws);
}

TEST(IntegrationErrorFuture, ExceptionPtrIdentityAcrossTranslationUnits)
{
  cxx14::exception_ptr empty;
  EXPECT_FALSE(empty);
  EXPECT_TRUE(empty == cxx14::exception_ptr());

  cxx14::exception_ptr captured =
    xintegration_error_future_support::capture_cross_tu_exception(41);
  ASSERT_TRUE(captured != cxx14::exception_ptr());

  cxx14::exception_ptr copy(captured);
  EXPECT_TRUE(copy == captured);
  EXPECT_FALSE(copy != captured);

  bool caught = false;
  int code = -1;
  try
    {
      cxx14::rethrow_exception(copy);
    }
  catch (const xintegration_error_future_support::cross_tu_error &error)
    {
      caught = true;
      code = error.code;
    }
  EXPECT_TRUE(caught);
  EXPECT_EQ(41, code);

  cxx14::exception_ptr made =
    xintegration_error_future_support::make_cross_tu_exception_ptr(42);
  EXPECT_TRUE(made != cxx14::exception_ptr());
  code = -1;
  try
    {
      cxx14::rethrow_exception(made);
    }
  catch (const xintegration_error_future_support::cross_tu_error &error)
    {
      code = error.code;
    }
  EXPECT_EQ(42, code);
}
