// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 集成测试（第二部分）· 跨模块链路 2：error + future/promise + exception_ptr。
//
// 契约来源（docs/test-contract/，只从承诺出发）：
//   error       #4/#5（exception_ptr 不透明指针 / 拷贝语义）、
//               #9（exception_ptr 相等 = 同一异常对象）、
//               #11（current_exception）、#12（rethrow_exception 保留动态类型）、
//               #13（make_exception_ptr）、#14/#15/#16（nested_exception 链）、
//               #22/#24（error_code 与 errc 的等价比较）、
//               #26（system_error 携带 error_code、可被 runtime_error 捕获）；
//   concurrency #1（thread join）、#15（future::get 重抛共享状态异常）、
//               #16（shared_future::get 可多次、每次重抛）、
//               #17（promise::set_exception 跨线程传播原类型）。
//
// 黑盒：只 include 伞头 <cxx14/cxx14.hpp>；纯 C++98；无平台/编译器分支；
// 线程同步只用 join/future::get（阻塞收敛），无 sleep、无时序猜测。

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

// 工作线程：把带 error_code 的 system_error 经 promise 交给主线程重抛。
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

// 工作线程：内层 CustomError -> throw_with_nested 包外层 system_error ->
// 捕获整个嵌套异常并通过 promise 跨线程交付。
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

} // namespace

// CONTRACT: error:26 —— system_error 携带 error_code；what() 含 what 字符串
// CONTRACT: error:24 —— error_code 与 errc 的等价比较
// CONTRACT: error:22 —— error_code 的值/类别/安全 bool
// CONTRACT: concurrency:17 —— promise::set_exception 跨线程传播原异常类型
// CONTRACT: concurrency:15 —— future::get 重抛共享状态中的异常
// CONTRACT: concurrency:1 —— thread join 收敛，无 sleep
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

  // 同一异常经 std::runtime_error 基类捕获（error #26 的公开承诺）。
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

// CONTRACT: error:14 —— nested_exception 捕获 current_exception
// CONTRACT: error:15 —— throw_with_nested 包装类类型（同时派生 T 与 nested_exception）
// CONTRACT: error:16 —— rethrow_if_nested 重抛内层；非嵌套类型无效果
// CONTRACT: error:11 —— current_exception 在 catch 内取得当前异常
// CONTRACT: error:12 —— rethrow_exception 保留动态类型（外层/内层各自命中）
// CONTRACT: concurrency:17 —— promise::set_exception 交付嵌套异常
// CONTRACT: concurrency:16 —— shared_future::get 可多次且每次重抛同一异常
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

  // 非 nested 派生类型：rethrow_if_nested 必须无效果。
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

  // shared_future：同一共享状态的异常每次 get 都重抛（不因第一次 get 失效）。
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

// CONTRACT: error:4 —— exception_ptr 类整体：跨 TU/跨线程持有任意异常
// CONTRACT: error:5 —— 拷贝后指向同一异常对象（引用计数语义）
// CONTRACT: error:9 —— operator== 比较是否指向同一异常对象
// CONTRACT: error:11 —— current_exception 捕获当前异常
// CONTRACT: error:12 —— rethrow_exception 跨 TU 重抛保留动态类型
// CONTRACT: error:13 —— make_exception_ptr 以副本构造（不抛）
TEST(IntegrationErrorFuture, ExceptionPtrIdentityAcrossTranslationUnits)
{
  cxx14::exception_ptr empty;
  EXPECT_FALSE(empty);
  EXPECT_TRUE(empty == cxx14::exception_ptr());

  // 在辅助 TU 捕获 -> 主 TU 判定身份/重抛（跨 TU ABI 与类型身份）。
  cxx14::exception_ptr captured =
    xintegration_error_future_support::capture_cross_tu_exception(41);
  ASSERT_TRUE(captured != cxx14::exception_ptr());

  cxx14::exception_ptr copy(captured);
  EXPECT_TRUE(copy == captured);                 // 同一异常对象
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

  // 辅助 TU 用 make_exception_ptr 构造 -> 主 TU 重抛同一动态类型。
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
