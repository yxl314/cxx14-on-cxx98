// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 集成测试（daily 5）：错误处理链。
//
// 场景：error（error_code / error_condition / error_category / system_error /
// exception_ptr / nested_exception / throw_with_nested / rethrow_if_nested）+
// concurrency（thread / promise / future）。断言跨线程异常传播、重抛、嵌套
// 异常链、错误码类别比较（只断言契约承诺的可观察量：值、类别身份、名称、
// what 组合规则；不比对宿主 strerror 文本）。
//
// 确定性：单次跨线程传播用 join 收敛后读结果；无 sleep、无时序猜测。
//
// 黑盒：只 include 伞头 <cxx14/cxx14.hpp>；纯 C++98；无平台/编译器分支。

#include <gtest/gtest.h>

#include <cxx14/cxx14.hpp>

#include <cstring>
#include <stdexcept>
#include <string>

namespace
{

// 工作线程抛出带错误码的 system_error，经 exception_ptr 交给 promise。
void system_error_into_promise(cxx14::promise<void> *promise)
{
  try
    {
      const cxx14::error_code code =
        cxx14::make_error_code(cxx14::errc::invalid_argument);
      throw cxx14::system_error(code, "worker context");
    }
  catch (...)
    {
      promise->set_exception(cxx14::current_exception());
    }
}

// 工作线程构造两层嵌套异常链（leaf <- middle <- top），交给 promise。
void nested_error_into_promise(cxx14::promise<void> *promise)
{
  try
    {
      try
        {
          try
            {
              throw std::runtime_error("leaf");
            }
          catch (...)
            {
              cxx14::throw_with_nested(std::logic_error("middle"));
            }
        }
      catch (...)
        {
          cxx14::throw_with_nested(std::domain_error("top"));
        }
    }
  catch (...)
    {
      promise->set_exception(cxx14::current_exception());
    }
}

} // namespace

// CONTRACT: cxx14:1 —— 伞头一次 include 组合全部模块
// CONTRACT: error:11 —— current_exception 捕获当前异常
// CONTRACT: error:5 —— exception_ptr 默认/拷贝构造/析构
// CONTRACT: error:7 —— exception_ptr 安全 bool 判空
// CONTRACT: error:13 —— make_exception_ptr 包装异常对象（不抛）
// CONTRACT: error:17 —— errc 枚举常量（与 errno 同值来源）
// CONTRACT: error:20 —— generic_category/system_category 单例与名称
// CONTRACT: error:21 —— make_error_code / make_error_condition（值 = 枚举值）
// CONTRACT: error:22 —— error_code 值/类别/安全 bool/message
// CONTRACT: error:23 —— error_condition 值/类别
// CONTRACT: error:24 —— code <-> condition 等价比较
// CONTRACT: error:26 —— system_error code()/what() 组合规则、可作 runtime_error 捕获
// CONTRACT: concurrency:1 —— thread 构造 + join
// CONTRACT: concurrency:15 —— future::get 重抛存储异常
// CONTRACT: concurrency:17 —— promise::set_exception 携带跨线程异常
TEST(DailyErrorChain, SystemErrorPropagatesAcrossThreadThroughFuture)
{
  cxx14::promise<void> promise;
  cxx14::future<void> result = promise.get_future();

  cxx14::thread worker(&system_error_into_promise, &promise);

  bool caught = false;
  try
    {
      result.get();
    }
  catch (const cxx14::system_error &error)
    {
      caught = true;
      const cxx14::error_code expected =
        cxx14::make_error_code(cxx14::errc::invalid_argument);

      // 错误码可观察量：值 + 类别身份 + 与同类 error_condition 的等价比较。
      EXPECT_EQ(expected.value(), error.code().value());
      EXPECT_EQ(static_cast<int>(cxx14::errc::invalid_argument),
                error.code().value());
      EXPECT_TRUE(error.code().category() == cxx14::generic_category());
      EXPECT_TRUE(error.code() == expected);
      EXPECT_TRUE(error.code()
                  == cxx14::make_error_condition(cxx14::errc::invalid_argument));

      // what() = 上下文 + ": " + 类别 message()（不比对宿主 strerror 文本本身）。
      const std::string what(error.what());
      EXPECT_EQ(0u, what.find("worker context"));
      EXPECT_EQ(std::string("worker context: ") + error.code().message(), what);

      // system_error 可被 std::runtime_error 捕获（同一动态对象）。
      const std::runtime_error &as_runtime_error = error;
      EXPECT_STREQ(error.what(), as_runtime_error.what());
    }
  EXPECT_TRUE(caught);

  // exception_ptr 默认构造为空、可拷贝、安全 bool 可判空。
  const cxx14::exception_ptr empty;
  EXPECT_FALSE(static_cast<bool>(empty));
  const cxx14::exception_ptr wrapped =
    cxx14::make_exception_ptr(std::runtime_error("wrapped"));
  EXPECT_TRUE(static_cast<bool>(wrapped));
  const cxx14::exception_ptr wrapped_copy(wrapped);
  EXPECT_TRUE(static_cast<bool>(wrapped_copy));
  bool wrapped_caught = false;
  try
    {
      cxx14::rethrow_exception(wrapped);
    }
  catch (const std::runtime_error &error)
    {
      wrapped_caught = true;
      EXPECT_STREQ("wrapped", error.what());
    }
  EXPECT_TRUE(wrapped_caught);

  worker.join();
  EXPECT_FALSE(worker.joinable());
  EXPECT_FALSE(result.valid());
}

// CONTRACT: cxx14:1 —— 伞头组合异常与并发
// CONTRACT: error:4 —— exception_ptr 类整体（可拷贝/存储）
// CONTRACT: error:5 —— exception_ptr 默认构造 / 拷贝 / 析构
// CONTRACT: error:11 —— current_exception
// CONTRACT: error:12 —— rethrow_exception 重抛原动态类型
// CONTRACT: error:14 —— nested_exception 类（throw_with_nested 的载体基础）
// CONTRACT: error:15 —— throw_with_nested 包装外层异常
// CONTRACT: error:16 —— rethrow_if_nested 重抛内层异常
// CONTRACT: concurrency:15 —— future::get 重抛完整异常对象
// CONTRACT: concurrency:17 —— promise::set_exception
TEST(DailyErrorChain, NestedExceptionChainCrossesThreadAndUnwinds)
{
  cxx14::promise<void> promise;
  cxx14::future<void> result = promise.get_future();
  cxx14::thread worker(&nested_error_into_promise, &promise);

  bool top_caught = false;
  bool middle_caught = false;
  bool leaf_caught = false;

  try
    {
      result.get();
    }
  catch (const std::domain_error &top)
    {
      top_caught = true;
      EXPECT_STREQ("top", top.what());
      try
        {
          cxx14::rethrow_if_nested(top);
        }
      catch (const std::logic_error &middle)
        {
          middle_caught = true;
          EXPECT_STREQ("middle", middle.what());
          try
            {
              cxx14::rethrow_if_nested(middle);
            }
          catch (const std::runtime_error &leaf)
            {
              leaf_caught = true;
              EXPECT_STREQ("leaf", leaf.what());
            }
        }
    }
  EXPECT_TRUE(top_caught);
  EXPECT_TRUE(middle_caught);
  EXPECT_TRUE(leaf_caught);

  worker.join();
}

// CONTRACT: cxx14:1 —— 伞头组合 error 模块
// CONTRACT: error:17 —— errc 常量可用作条件
// CONTRACT: error:18 —— is_error_code_enum / is_error_condition_enum 特化方向
// CONTRACT: error:19 —— error_category 默认实现与地址比较
// CONTRACT: error:20 —— 分类单例名称 "generic"/"system"
// CONTRACT: error:21 —— make_error_code / make_error_condition
// CONTRACT: error:22 —— 默认 error_code = 0/system；clear() 归零
// CONTRACT: error:23 —— 默认 error_condition = 0/generic
// CONTRACT: error:24 —— 非成员比较（code↔code、code↔condition、condition↔condition）
TEST(DailyErrorChain, ErrorCodeCategoriesAndComparisons)
{
  // 默认构造错误码 = 0/system；默认条件 = 0/generic。
  cxx14::error_code default_code;
  EXPECT_EQ(0, default_code.value());
  EXPECT_TRUE(default_code.category() == cxx14::system_category());
  EXPECT_FALSE(static_cast<bool>(default_code));

  cxx14::error_condition default_condition;
  EXPECT_EQ(0, default_condition.value());
  EXPECT_TRUE(default_condition.category() == cxx14::generic_category());
  EXPECT_FALSE(static_cast<bool>(default_condition));

  // 分类单例：同一地址、名称固定。
  EXPECT_TRUE(&cxx14::generic_category() == &cxx14::generic_category());
  EXPECT_TRUE(&cxx14::system_category() == &cxx14::system_category());
  EXPECT_STREQ("generic", cxx14::generic_category().name());
  EXPECT_STREQ("system", cxx14::system_category().name());
  EXPECT_FALSE(cxx14::generic_category() == cxx14::system_category());

  // errc -> code/condition：值与枚举常量一致、类别为 generic。
  const cxx14::error_code code =
    cxx14::make_error_code(cxx14::errc::io_error);
  const cxx14::error_condition condition =
    cxx14::make_error_condition(cxx14::errc::io_error);
  EXPECT_EQ(static_cast<int>(cxx14::errc::io_error), code.value());
  EXPECT_TRUE(code.category() == cxx14::generic_category());
  EXPECT_TRUE(static_cast<bool>(code));
  EXPECT_FALSE(code.message().empty());

  // code <-> condition 等价：同枚举常量、不同枚举常量。
  EXPECT_TRUE(code == condition);
  EXPECT_FALSE(code != condition);
  EXPECT_TRUE(code == cxx14::make_error_code(cxx14::errc::io_error));
  EXPECT_FALSE(code == cxx14::make_error_code(cxx14::errc::invalid_argument));
  EXPECT_TRUE(code != cxx14::make_error_condition(cxx14::errc::invalid_argument));
  EXPECT_TRUE(condition == cxx14::make_error_condition(cxx14::errc::io_error));
  EXPECT_TRUE(condition
              == cxx14::error_condition(static_cast<int>(cxx14::errc::io_error),
                                        cxx14::generic_category()));

  // clear()：归零并回到默认类别（system）。
  cxx14::error_code cleared(code);
  EXPECT_TRUE(cleared == code);
  cleared.clear();
  EXPECT_EQ(0, cleared.value());
  EXPECT_TRUE(cleared.category() == cxx14::system_category());
  EXPECT_FALSE(static_cast<bool>(cleared));

  // trait 方向：errc 只作 error_condition 枚举；普通 int 两者皆否。
  EXPECT_FALSE((cxx14::is_error_code_enum<cxx14::errc::_enum>::value));
  EXPECT_TRUE((cxx14::is_error_condition_enum<cxx14::errc::_enum>::value));
  EXPECT_FALSE((cxx14::is_error_code_enum<int>::value));
  EXPECT_FALSE((cxx14::is_error_condition_enum<int>::value));
}
