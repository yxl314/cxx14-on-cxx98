// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// cxx14 error 模块 system_error 类与公开抛出助手单元测试。
//
// 契约行：docs/test-contract/error.md 的 #26、#27（A 类，含 #26 的 B 类 what
// 文本边界）。只包含公开聚合头 <cxx14/error/error.hpp>；确定性文本断言使用
// 共享辅助头里的 fixed_category。

#include <gtest/gtest.h>

#include <cxx14/error/error.hpp>

#include <cerrno>
#include <stdexcept>
#include <string>

#include "unit/error/support_error_categories.hpp"

namespace
{

// 宿主 std::string 仅作输入数据/类型；断言经别名书写。
typedef ::std::string host_string;

} // namespace

// CONTRACT: error:26 —— 六个构造函数、code() 访问器、what() 组合规则
TEST(ErrorSystemError, SystemErrorConstructors)
{
  const cxx14::error_code code(5, cxx14_test_error::alternate_category());
  const host_string message = code.message();
  EXPECT_EQ("alternate:5", message);

  // 默认构造：error_code() = 0/system；what() = 该错误码的 message
  cxx14::system_error defaulted;
  EXPECT_EQ(0, defaulted.code().value());
  EXPECT_TRUE(&defaulted.code().category() == &cxx14::system_category());
  EXPECT_EQ(cxx14::error_code().message(), host_string(defaulted.what()));

  // (error_code)
  cxx14::system_error from_code(code);
  EXPECT_TRUE(from_code.code() == code);
  EXPECT_EQ(message, host_string(from_code.what()));

  // (error_code, const string&)
  cxx14::system_error from_code_string(code, host_string("context"));
  EXPECT_TRUE(from_code_string.code() == code);
  EXPECT_EQ("context: " + message, host_string(from_code_string.what()));

  // (error_code, const char*)
  cxx14::system_error from_code_chars(code, "context");
  EXPECT_TRUE(from_code_chars.code() == code);
  EXPECT_EQ("context: " + message, host_string(from_code_chars.what()));

  // (int, const error_category&, const char*)
  cxx14::system_error from_int_chars(6, cxx14_test_error::alternate_category(), "context");
  EXPECT_EQ(6, from_int_chars.code().value());
  EXPECT_TRUE(&from_int_chars.code().category() == &cxx14_test_error::alternate_category());
  EXPECT_EQ("context: alternate:6", host_string(from_int_chars.what()));

  // (int, const error_category&, const string&)
  cxx14::system_error from_int_string(7, cxx14_test_error::alternate_category(),
                                      host_string("context"));
  EXPECT_EQ(7, from_int_string.code().value());
  EXPECT_TRUE(&from_int_string.code().category() == &cxx14_test_error::alternate_category());
  EXPECT_EQ("context: alternate:7", host_string(from_int_string.what()));

  // (int, const error_category&)
  cxx14::system_error from_int(8, cxx14_test_error::alternate_category());
  EXPECT_EQ(8, from_int.code().value());
  EXPECT_EQ("alternate:8", host_string(from_int.what()));
}

// CONTRACT: error:26 —— 可被 std::runtime_error / std::exception 捕获
TEST(ErrorSystemError, SystemErrorCaughtAsRuntimeError)
{
  try
    {
      throw cxx14::system_error(cxx14::error_code(9, cxx14_test_error::alternate_category()));
    }
  catch (const std::runtime_error &caught)
    {
      const cxx14::system_error *downcast = dynamic_cast<const cxx14::system_error *>(&caught);
      ASSERT_TRUE(downcast != 0);
      EXPECT_EQ(9, downcast->code().value());
      EXPECT_EQ(host_string("alternate:9"), host_string(caught.what()));
    }

  try
    {
      throw cxx14::system_error(cxx14::error_code(10, cxx14_test_error::alternate_category()));
    }
  catch (const std::exception &caught)
    {
      EXPECT_TRUE(dynamic_cast<const cxx14::system_error *>(&caught) != 0);
    }
}

// CONTRACT: error:26 —— code() 返回成员引用；虚析构经基类指针安全
TEST(ErrorSystemError, SystemErrorCodeAccessorAndVirtualDestructor)
{
  cxx14::system_error error(cxx14::error_code(11, cxx14_test_error::alternate_category()));
  const cxx14::error_code &first = error.code();
  const cxx14::error_code &second = error.code();
  EXPECT_TRUE(&first == &second);
  EXPECT_EQ(11, first.value());
  EXPECT_TRUE(&first.category() == &cxx14_test_error::alternate_category());

  std::runtime_error *base =
    new cxx14::system_error(cxx14::error_code(12, cxx14_test_error::alternate_category()));
  EXPECT_NO_THROW(delete base);
}

// CONTRACT: error:27 —— __throw_runtime_error / __throw_invalid_argument /
//                       __throw_out_of_range / __throw_logic_error 抛出对应标准异常
TEST(ErrorSystemError, ThrowHelpers)
{
  // __throw_* 是 CXX14_NORETURN 助手：严格告警环境 会把「noreturn 调用之后的
  // 语句」判为 C4702 不可达代码（/WX 下即构建失败）。改用「catch 命中置位 +
  // try/catch 之后统一断言」形态：不写不可达语句，断言强度不变（未抛出时
  // EXPECT_TRUE 失败并给出原提示文本；抛错类型不符时异常照旧逃逸出用例）。
  bool threw = false;
  try
    {
      cxx14::__throw_runtime_error("runtime message");
    }
  catch (const std::runtime_error &caught)
    {
      threw = true;
      EXPECT_STREQ("runtime message", caught.what());
    }
  EXPECT_TRUE(threw) << "应当抛出运行时错误异常";

  threw = false;
  try
    {
      cxx14::__throw_invalid_argument("argument message");
    }
  catch (const std::invalid_argument &caught)
    {
      threw = true;
      EXPECT_STREQ("argument message", caught.what());
    }
  EXPECT_TRUE(threw) << "应当抛出非法实参异常";

  threw = false;
  try
    {
      cxx14::__throw_out_of_range("range message");
    }
  catch (const std::out_of_range &caught)
    {
      threw = true;
      EXPECT_STREQ("range message", caught.what());
    }
  EXPECT_TRUE(threw) << "应当抛出越界异常";

  threw = false;
  try
    {
      cxx14::__throw_logic_error("logic message");
    }
  catch (const std::logic_error &caught)
    {
      threw = true;
      EXPECT_STREQ("logic message", caught.what());
    }
  EXPECT_TRUE(threw) << "应当抛出逻辑错误异常";
}

// CONTRACT: error:27 —— __throw_system_error 抛出携带 system_category 的 system_error
TEST(ErrorSystemError, ThrowSystemErrorHelper)
{
  // 同 ThrowHelpers：__throw_system_error 为 noreturn，其后语句在 严格告警环境
  // 下是 C4702 不可达代码。用「catch 分类置位 + 之后统一断言」保留
  // 「未抛出 / 抛错类型 / 正确类型」三种诊断，断言强度不变。
  int caught_kind = 0; // 0=未抛出，1=system_error，2=其它异常
  try
    {
      cxx14::__throw_system_error(EINVAL);
    }
  catch (const cxx14::system_error &caught)
    {
      caught_kind = 1;
      EXPECT_EQ(EINVAL, caught.code().value());
      EXPECT_TRUE(&caught.code().category() == &cxx14::system_category());
      EXPECT_EQ(cxx14::system_category().message(EINVAL), host_string(caught.what()));
    }
  catch (...)
    {
      caught_kind = 2;
    }
  EXPECT_EQ(1, caught_kind) << "抛出的异常必须是 cxx14::system_error";
}
