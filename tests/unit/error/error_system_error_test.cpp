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

// CONTRACT: error:26 —— 六个构造函数、code() 访问器、what() 组合规则
TEST(ErrorSystemError, SystemErrorConstructors)
{
  const cxx14::error_code code(5, cxx14_test_error::alternate_category());
  const std::string message = code.message();
  EXPECT_EQ("alternate:5", message);

  // 默认构造：error_code() = 0/system；what() = 该错误码的 message
  cxx14::system_error defaulted;
  EXPECT_EQ(0, defaulted.code().value());
  EXPECT_TRUE(&defaulted.code().category() == &cxx14::system_category());
  EXPECT_EQ(cxx14::error_code().message(), std::string(defaulted.what()));

  // (error_code)
  cxx14::system_error from_code(code);
  EXPECT_TRUE(from_code.code() == code);
  EXPECT_EQ(message, std::string(from_code.what()));

  // (error_code, const string&)
  cxx14::system_error from_code_string(code, std::string("context"));
  EXPECT_TRUE(from_code_string.code() == code);
  EXPECT_EQ("context: " + message, std::string(from_code_string.what()));

  // (error_code, const char*)
  cxx14::system_error from_code_chars(code, "context");
  EXPECT_TRUE(from_code_chars.code() == code);
  EXPECT_EQ("context: " + message, std::string(from_code_chars.what()));

  // (int, const error_category&, const char*)
  cxx14::system_error from_int_chars(6, cxx14_test_error::alternate_category(), "context");
  EXPECT_EQ(6, from_int_chars.code().value());
  EXPECT_TRUE(&from_int_chars.code().category() == &cxx14_test_error::alternate_category());
  EXPECT_EQ("context: alternate:6", std::string(from_int_chars.what()));

  // (int, const error_category&, const string&)
  cxx14::system_error from_int_string(7, cxx14_test_error::alternate_category(),
                                      std::string("context"));
  EXPECT_EQ(7, from_int_string.code().value());
  EXPECT_TRUE(&from_int_string.code().category() == &cxx14_test_error::alternate_category());
  EXPECT_EQ("context: alternate:7", std::string(from_int_string.what()));

  // (int, const error_category&)
  cxx14::system_error from_int(8, cxx14_test_error::alternate_category());
  EXPECT_EQ(8, from_int.code().value());
  EXPECT_EQ("alternate:8", std::string(from_int.what()));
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
      EXPECT_EQ(std::string("alternate:9"), std::string(caught.what()));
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
  try
    {
      cxx14::__throw_runtime_error("runtime message");
      FAIL() << "应当抛出 std::runtime_error";
    }
  catch (const std::runtime_error &caught)
    {
      EXPECT_STREQ("runtime message", caught.what());
    }

  try
    {
      cxx14::__throw_invalid_argument("argument message");
      FAIL() << "应当抛出 std::invalid_argument";
    }
  catch (const std::invalid_argument &caught)
    {
      EXPECT_STREQ("argument message", caught.what());
    }

  try
    {
      cxx14::__throw_out_of_range("range message");
      FAIL() << "应当抛出 std::out_of_range";
    }
  catch (const std::out_of_range &caught)
    {
      EXPECT_STREQ("range message", caught.what());
    }

  try
    {
      cxx14::__throw_logic_error("logic message");
      FAIL() << "应当抛出 std::logic_error";
    }
  catch (const std::logic_error &caught)
    {
      EXPECT_STREQ("logic message", caught.what());
    }
}

// CONTRACT: error:27 —— __throw_system_error 抛出携带 system_category 的 system_error
TEST(ErrorSystemError, ThrowSystemErrorHelper)
{
  try
    {
      cxx14::__throw_system_error(EINVAL);
      FAIL() << "应当抛出 cxx14::system_error";
    }
  catch (const cxx14::system_error &caught)
    {
      EXPECT_EQ(EINVAL, caught.code().value());
      EXPECT_TRUE(&caught.code().category() == &cxx14::system_category());
      EXPECT_EQ(cxx14::system_category().message(EINVAL), std::string(caught.what()));
    }
  catch (...)
    {
      FAIL() << "抛出的异常必须是 cxx14::system_error";
    }
}
