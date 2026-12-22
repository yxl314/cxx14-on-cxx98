// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// cxx14 error 模块公开面 smoke：聚合头自足性 + exception / bad_exception /
// terminate 族别名。
//
// 契约行：docs/test-contract/error.md 的 #1、#2、#3、#33（A 类）。
// 只包含模块聚合头 <cxx14/error/error.hpp>（外加 type_traits 聚合头做类型
// 同一性断言）；不依赖实现差异。

#include <gtest/gtest.h>

#include <cxx14/error/error.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstdlib>
#include <exception>
#include <stdexcept>
#include <string>

namespace
{

typedef ::std::exception host_exception;
typedef ::std::bad_exception host_bad_exception;

// #1：以 cxx14::exception 为基类的用户异常（A 等价：它直接就是宿主 std::exception）。
struct user_exception : public cxx14::exception
{
  virtual const char *what() const throw() { return "user exception"; }
};

int g_terminate_exit_code = 0;

// terminate 处理器不得返回：以确定的退出码结束进程，供 EXPECT_EXIT 观测。
void terminate_handler_exits_with_code()
{
  std::exit(g_terminate_exit_code);
}

void terminate_through_custom_handler()
{
  cxx14::set_terminate(&terminate_handler_exits_with_code);
  cxx14::terminate();
}

} // namespace

// CONTRACT: error:1 —— cxx14::exception 与宿主 std::exception 同一类型（直接 using）
TEST(ErrorSmoke, ExceptionAliasIsHostException)
{
  EXPECT_TRUE((cxx14::is_same<cxx14::exception, host_exception>::value));

  user_exception error;
  cxx14::exception *base = &error;
  EXPECT_STREQ("user exception", base->what());

  try
    {
      throw user_exception();
    }
  catch (const cxx14::exception &caught)
    {
      EXPECT_STREQ("user exception", caught.what());
    }
}

// CONTRACT: error:2 —— cxx14::bad_exception 与宿主 std::bad_exception 同一类型
TEST(ErrorSmoke, BadExceptionAliasIsHostBadException)
{
  EXPECT_TRUE((cxx14::is_same<cxx14::bad_exception, host_bad_exception>::value));

  try
    {
      throw cxx14::bad_exception();
    }
  catch (const cxx14::bad_exception &caught)
    {
      EXPECT_TRUE(caught.what() != 0);
    }
}

// CONTRACT: error:3 —— set_terminate 返回旧处理器，可往返恢复
TEST(ErrorSmoke, SetTerminateRoundTrip)
{
  cxx14::terminate_handler installed = &terminate_handler_exits_with_code;
  cxx14::terminate_handler previous = cxx14::set_terminate(installed);

  // 再次安装同一处理器：返回的旧值就是它自己。
  EXPECT_TRUE(cxx14::set_terminate(installed) == installed);
  // 恢复初始处理器：返回的旧值是刚安装的处理器。
  EXPECT_TRUE(cxx14::set_terminate(previous) == installed);
}

// CONTRACT: error:3 —— terminate 调用当前安装的处理器（用退出码观测）
TEST(ErrorSmoke, TerminateInvokesCurrentHandler)
{
  cxx14::terminate_handler previous = cxx14::set_terminate(&terminate_handler_exits_with_code);
  g_terminate_exit_code = 7;

  EXPECT_EXIT(cxx14::terminate(), ::testing::ExitedWithCode(7), "");

  cxx14::set_terminate(previous);
}

// CONTRACT: error:33 —— 只包含聚合头即可使用全部公开面（异常/错误码/system_error）
TEST(ErrorSmoke, AggregationHeaderWorks)
{
  // exception_ptr / nested_exception 族
  cxx14::exception_ptr pointer = cxx14::make_exception_ptr(3);
  EXPECT_FALSE(!pointer);
  EXPECT_TRUE(cxx14::current_exception() == cxx14::exception_ptr());
  cxx14::nested_exception nested;
  EXPECT_FALSE(nested.nested_ptr());
  try
    {
      cxx14::throw_with_nested(4);
    }
  catch (int value)
    {
      EXPECT_EQ(4, value);
    }
  cxx14::rethrow_if_nested(5); // 非类类型：无效果

  // errc / traits / error_category 单例
  EXPECT_STREQ("generic", cxx14::generic_category().name());
  EXPECT_STREQ("system", cxx14::system_category().name());
  EXPECT_TRUE((cxx14::is_error_condition_enum<cxx14::errc::_enum>::value));
  EXPECT_FALSE((cxx14::is_error_code_enum<cxx14::errc::_enum>::value));

  // error_code / error_condition / 比较 / 顺序
  cxx14::error_code code = cxx14::make_error_code(cxx14::errc::invalid_argument);
  cxx14::error_condition condition = cxx14::make_error_condition(cxx14::errc::invalid_argument);
  EXPECT_TRUE(code == condition);
  EXPECT_EQ(static_cast<int>(cxx14::errc::invalid_argument), code.value());
  EXPECT_TRUE(code != cxx14::error_code());
  EXPECT_FALSE(code < code);

  // system_error / 公开抛出助手
  cxx14::system_error error(code);
  EXPECT_EQ(code.value(), error.code().value());
  try
    {
      cxx14::__throw_out_of_range("smoke");
    }
  catch (const std::out_of_range &)
    { }
  try
    {
      cxx14::__throw_system_error(static_cast<int>(cxx14::errc::invalid_argument));
    }
  catch (const cxx14::system_error &caught)
    {
      EXPECT_EQ(code.value(), caught.code().value());
    }

  // terminate 族类型经聚合头可见
  cxx14::terminate_handler handler = &terminate_through_custom_handler;
  EXPECT_TRUE(handler != 0);
}
