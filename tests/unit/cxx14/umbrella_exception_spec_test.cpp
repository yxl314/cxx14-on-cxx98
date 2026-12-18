// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// cxx14 伞头单元测试（十）：异常规范与异常传播契约（1.1.5 第一轮）。
//
// 审计面（docs/验证/1.1.5/umbrella-version.md）：
//   * 平台层 ABI 原语/分发（abi/itanium.hpp 21 处、abi/msvc.hpp 11 处、
//     select/exception_ops.hpp 20 处、support/addressof.hpp 1 处 throw()）按
//     「声明不抛 ⇒ 不抛，否则 terminate」收口；静态异常规范断言
//     （C++14 `noexcept(expr)` 对拍 + C++98 函数指针 throw() 类型检查）在报告
//     §3 探针中给出，本 TU 只锁纯 C++98 可观察行为。
//   * 可观察行为两头：
//     1) 声明 throw() 的公开操作（exception_ptr 构造/拷贝/赋值/swap/比较/
//        类型查询、current_exception、thread 空构造等）正常路径不逃逸异常；
//     2) 未声明 throw() 的可抛操作（rethrow_exception、thread::join、
//        future::get、vector::at、空 function 调用、过期 weak_ptr 构造
//        shared_ptr）真实抛出可捕获的异常，不被误标 throw() 而静默 terminate；
//     3) nested_exception 族跨伞头传播内层异常且保留类型/消息。
//
// 只使用公开接口：伞头 + 标准头；无平台/编译器/标准分支。
#include <gtest/gtest.h>

#include <cxx14/cxx14.hpp>

#include <cerrno>
#include <cstring>
#include <stdexcept>
#include <string>
#include <typeinfo>

namespace
{

// 本 TU 的 4 个 TEST 都以「try/catch 捕获具体类型」或「直接执行」验证：
//   * 若把可抛操作误标 throw()，异常逃逸会 terminate（测试进程非零退出）；
//   * 若把声明 throw() 的操作实现成会抛，同样 terminate；
//   * 若异常类型/错误码与 C++14 语义不符，断言失败并给出可读输出。

} // namespace

// CONTRACT: cxx14:9 —— 只 include 伞头即可使用 exception_ptr 族；正常路径下
// 非抛面（构造/拷贝/赋值/swap/比较/类型查询/current_exception）不逃逸异常。
TEST(UmbrellaExceptionSpec, ExceptionPtrNonThrowingSurfaceRoundTrips)
{
  // 无异常上下文：current_exception 为空且不抛；空 exception_ptr 各查询安全。
  cxx14::exception_ptr empty;
  EXPECT_FALSE(empty);
  EXPECT_TRUE(empty == 0);
  EXPECT_TRUE(empty == cxx14::exception_ptr());
  EXPECT_TRUE(empty.CXX14_EXCEPTION_TYPE_CXA() == 0);
  EXPECT_FALSE(cxx14::current_exception());

  // make_exception_ptr 按值拷贝并捕获；类型查询与重抛类型一致。
  cxx14::exception_ptr failure
    = cxx14::make_exception_ptr(std::runtime_error("umbrella-spec"));
  EXPECT_TRUE(failure);
  EXPECT_TRUE(failure != 0);
  const std::type_info *failure_type = failure.CXX14_EXCEPTION_TYPE_CXA();
  ASSERT_TRUE(failure_type != 0);
  EXPECT_TRUE(*failure_type == typeid(std::runtime_error));

  // 拷贝构造 / 拷贝赋值 / 自赋值：引用计数语义由 error 模块测试详查，
  // 此处锁定这些公开操作在正常路径下不逃逸异常（声明 throw()）。
  cxx14::exception_ptr copy(failure);
  EXPECT_TRUE(copy == failure);
  EXPECT_FALSE(copy != failure);
  cxx14::exception_ptr assigned;
  assigned = failure;
  EXPECT_TRUE(assigned == failure);
  cxx14::exception_ptr &self = assigned;
  assigned = self;
  EXPECT_TRUE(assigned == failure);

  // 成员 swap / ADL 自由 swap：交换身份、不抛。
  cxx14::exception_ptr other
    = cxx14::make_exception_ptr(std::logic_error("other-spec"));
  EXPECT_TRUE(other != failure);
  cxx14::exception_ptr swapped(failure);
  swapped.swap(other);
  EXPECT_TRUE(swapped != failure); // swapped 取走 other 的 logic_error
  EXPECT_TRUE(other == failure);   // other 接管原 failure
  swap(swapped, other);            // ADL 自由 swap 换回
  EXPECT_TRUE(swapped == failure);
  EXPECT_TRUE(other != failure);
  swap(swapped, other);
  EXPECT_TRUE(swapped != failure);
  EXPECT_TRUE(other == failure);

  // tag 移动构造/移动赋值：源搬空、目标接管；之后目标仍可重抛原异常。
  cxx14::exception_ptr source
    = cxx14::make_exception_ptr(std::runtime_error("move-me"));
  cxx14::tag<cxx14::exception_ptr> source_tag(source);
  cxx14::exception_ptr moved(source_tag);
  EXPECT_TRUE(moved);
  EXPECT_FALSE(source);
  cxx14::exception_ptr target;
  target = cxx14::tag<cxx14::exception_ptr>(moved);
  EXPECT_TRUE(target);
  EXPECT_FALSE(moved);
  bool caught_after_move = false;
  try
    {
      cxx14::rethrow_exception(target);
    }
  catch (const std::runtime_error &caught)
    {
      caught_after_move = (std::string(caught.what()) == "move-me");
    }
  catch (...)
    {
    }
  EXPECT_TRUE(caught_after_move);

  // catch 内 current_exception：捕获当前异常且不逃逸；catch 结束后恢复为空。
  cxx14::exception_ptr captured;
  try
    {
      throw std::runtime_error("current-me");
    }
  catch (const std::runtime_error &)
    {
      captured = cxx14::current_exception();
      EXPECT_TRUE(captured);
      const std::type_info *captured_type = captured.CXX14_EXCEPTION_TYPE_CXA();
      ASSERT_TRUE(captured_type != 0);
      EXPECT_TRUE(*captured_type == typeid(std::runtime_error));
    }
  EXPECT_TRUE(captured);
  EXPECT_FALSE(cxx14::current_exception());
}

// CONTRACT: cxx14:9 —— 未声明 throw() 的可抛操作必须真实抛出可捕获异常
// （类型/错误码可观察），不得被误标 throw() 而静默 terminate 或静默成功。
TEST(UmbrellaExceptionSpec, ThrowingOperationsPropagateAsDeclared)
{
  // rethrow_exception：按存储异常的类型与消息重抛（签名无 throw()）。
  cxx14::exception_ptr failure
    = cxx14::make_exception_ptr(std::runtime_error("rethrow-me"));
  bool rethrown = false;
  try
    {
      cxx14::rethrow_exception(failure);
    }
  catch (const std::runtime_error &caught)
    {
      rethrown = (std::string(caught.what()) == "rethrow-me");
    }
  catch (...)
    {
    }
  EXPECT_TRUE(rethrown);

  // thread::join：空线程不可 join → 抛 system_error(EINVAL) 而非 terminate。
  cxx14::thread t;
  EXPECT_FALSE(t.joinable());
  bool join_threw = false;
  try
    {
      t.join();
    }
  catch (const cxx14::system_error &caught)
    {
      join_threw = (caught.code().value() == EINVAL);
      EXPECT_TRUE(std::strlen(caught.what()) > 0);
    }
  catch (...)
    {
    }
  EXPECT_TRUE(join_threw);
  EXPECT_FALSE(t.joinable());

  // future::get：无共享状态 → 抛 future_error(no_state) 而非静默返回。
  cxx14::future<int> f;
  EXPECT_FALSE(f.valid());
  bool future_threw = false;
  try
    {
      (void)f.get();
    }
  catch (const cxx14::future_error &caught)
    {
      future_threw
        = (caught.code() == cxx14::make_error_code(cxx14::future_errc::no_state));
      EXPECT_TRUE(std::strlen(caught.what()) > 0);
    }
  catch (...)
    {
    }
  EXPECT_TRUE(future_threw);
  EXPECT_FALSE(f.valid());
}

// CONTRACT: cxx14:1 —— nested_exception 族经伞头聚合导出；throw_with_nested /
// rethrow_if_nested / rethrow_nested 跨伞头传播内层异常且保留类型与消息。
TEST(UmbrellaExceptionSpec, NestedExceptionPreservesInnerException)
{
  bool outer_caught = false;
  bool nested_ptr_present = false;
  bool inner_via_rethrow_if_nested = false;
  bool inner_via_rethrow_nested = false;

  try
    {
      try
        {
          throw std::runtime_error("inner-umbrella");
        }
      catch (...)
        {
          cxx14::throw_with_nested(std::runtime_error("outer-umbrella"));
        }
    }
  catch (const std::runtime_error &outer)
    {
      outer_caught = (std::string(outer.what()) == "outer-umbrella");
      const cxx14::nested_exception *nested
        = dynamic_cast<const cxx14::nested_exception *>(&outer);
      if (nested != 0)
        {
          nested_ptr_present = (nested->nested_ptr() != 0);
          try
            {
              cxx14::rethrow_if_nested(outer);
            }
          catch (const std::runtime_error &inner)
            {
              inner_via_rethrow_if_nested
                = (std::string(inner.what()) == "inner-umbrella");
            }
          catch (...)
            {
            }
          try
            {
              nested->rethrow_nested();
            }
          catch (const std::runtime_error &inner)
            {
              inner_via_rethrow_nested
                = (std::string(inner.what()) == "inner-umbrella");
            }
          catch (...)
            {
            }
        }
    }
  catch (...)
    {
    }

  EXPECT_TRUE(outer_caught);
  EXPECT_TRUE(nested_ptr_present);
  EXPECT_TRUE(inner_via_rethrow_if_nested);
  EXPECT_TRUE(inner_via_rethrow_nested);
}

// CONTRACT: cxx14:1 —— 经伞头聚合导出的容器/函数/智能指针保留各自可抛契约：
// vector::at 越界、空 function 调用、过期 weak_ptr 构造 shared_ptr 均抛出
// 对应异常类型；非抛路径正常返回。
TEST(UmbrellaExceptionSpec, AggregatedModulesKeepThrowContract)
{
  cxx14::vector<int> values;
  values.push_back(7);
  EXPECT_EQ(7, values.at(0));
  bool out_of_range_threw = false;
  try
    {
      (void)values.at(2);
    }
  catch (const cxx14::out_of_range &)
    {
      out_of_range_threw = true;
    }
  catch (...)
    {
    }
  EXPECT_TRUE(out_of_range_threw);

  cxx14::function<void()> empty_function;
  bool bad_function_threw = false;
  try
    {
      empty_function();
    }
  catch (const cxx14::bad_function_call &)
    {
      bad_function_threw = true;
    }
  catch (...)
    {
    }
  EXPECT_TRUE(bad_function_threw);

  cxx14::weak_ptr<int> expired;
  bool bad_weak_threw = false;
  try
    {
      cxx14::shared_ptr<int> locked(expired);
      (void)locked;
    }
  catch (const cxx14::bad_weak_ptr &)
    {
      bad_weak_threw = true;
    }
  catch (...)
    {
    }
  EXPECT_TRUE(bad_weak_threw);
}
