// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/error/error.hpp>

#include <cstddef>
#include <exception>
#include <sstream>
#include <string>

namespace
{

class const_test_category : public cxx14::error_category
{
 public:
  const_test_category() throw() {}

  virtual const char *name() const throw()
  {
    return "const-test";
  }

  virtual ::std::string message(int value) const
  {
    char buffer[32];
    ::std::size_t length = 0;
    int magnitude = value < 0 ? -value : value;
    char digits[16];
    do
      {
        digits[length++] = static_cast<char>('0' + magnitude % 10);
        magnitude /= 10;
      }
    while (magnitude != 0);
    char *out = buffer;
    if (value < 0)
      *out++ = '-';
    while (length != 0)
      *out++ = digits[--length];
    *out = '\0';
    return ::std::string("const-test:") + buffer;
  }

  virtual cxx14::error_condition default_error_condition(int value) const throw()
  {
    return cxx14::error_condition(value, *this);
  }
};

class plain_runtime_error : public ::std::runtime_error
{
 public:
  explicit plain_runtime_error(const ::std::string &what)
    : ::std::runtime_error(what)
  {
  }
};

}

TEST(ErrorConst, ErrorCodeConstObservers)
{
  const cxx14::error_code code(42, cxx14::generic_category());
  const cxx14::error_code &code_ref = code;

  EXPECT_EQ(42, code.value());
  EXPECT_EQ(42, code_ref.value());
  EXPECT_TRUE(&code.category() == &cxx14::generic_category());
  EXPECT_TRUE(&code_ref.category() == &cxx14::generic_category());
  EXPECT_TRUE(code.message() == code_ref.message());
  EXPECT_EQ(42, code.default_error_condition().value());
  EXPECT_EQ(42, code_ref.default_error_condition().value());

  int (cxx14::error_code::*value_pmf)() const = &cxx14::error_code::value;
  const cxx14::error_category &(cxx14::error_code::*category_pmf)() const =
      &cxx14::error_code::category;
  ::std::string (cxx14::error_code::*message_pmf)() const =
      &cxx14::error_code::message;
  cxx14::error_condition (cxx14::error_code::*cond_pmf)() const =
      &cxx14::error_code::default_error_condition;

  EXPECT_EQ(42, (code.*value_pmf)());
  EXPECT_TRUE(&(code_ref.*category_pmf)() == &cxx14::generic_category());
  EXPECT_TRUE((code_ref.*message_pmf)() == code.message());
  EXPECT_EQ(42, (code.*cond_pmf)().value());
}

TEST(ErrorConst, ErrorConditionConstObservers)
{
  const cxx14::error_condition condition(7, cxx14::generic_category());
  const cxx14::error_condition &condition_ref = condition;

  EXPECT_EQ(7, condition.value());
  EXPECT_EQ(7, condition_ref.value());
  EXPECT_TRUE(&condition.category() == &cxx14::generic_category());
  EXPECT_TRUE(!condition.message().empty());
  EXPECT_TRUE(condition.message() == condition_ref.message());

  int (cxx14::error_condition::*value_pmf)() const =
      &cxx14::error_condition::value;
  ::std::string (cxx14::error_condition::*message_pmf)() const =
      &cxx14::error_condition::message;
  EXPECT_EQ(7, (condition.*value_pmf)());
  EXPECT_TRUE((condition_ref.*message_pmf)() == condition.message());
}

TEST(ErrorConst, ConstComparisonsAndNullComparison)
{
  const cxx14::error_code code(5, cxx14::generic_category());
  const cxx14::error_code same(5, cxx14::generic_category());
  const cxx14::error_code different_value(6, cxx14::generic_category());
  const cxx14::error_code different_category(5, cxx14::system_category());
  const cxx14::error_code zero;

  EXPECT_TRUE(code == same);
  EXPECT_FALSE(code != same);
  EXPECT_FALSE(code == different_value);
  EXPECT_FALSE(code == different_category);
  EXPECT_TRUE(zero == cxx14::error_code());

  const cxx14::error_condition condition(5, cxx14::generic_category());
  const cxx14::error_condition other_condition(6, cxx14::generic_category());
  EXPECT_TRUE(code == condition);
  EXPECT_TRUE(condition == code);
  EXPECT_FALSE(code == other_condition);
  EXPECT_FALSE(other_condition == code);

  const cxx14::error_condition from_errc = cxx14::make_error_condition(
      cxx14::errc::invalid_argument);
  EXPECT_TRUE(from_errc == cxx14::errc::invalid_argument);
}

TEST(ErrorConst, SafeBoolConstContexts)
{
  const cxx14::error_code zero;
  const cxx14::error_code nonzero(1, cxx14::generic_category());

  EXPECT_FALSE(static_cast<bool>(zero));
  EXPECT_TRUE(static_cast<bool>(nonzero));
  EXPECT_TRUE(!zero);
  EXPECT_FALSE(!nonzero);
  EXPECT_FALSE(static_cast<bool>(zero && nonzero));
  EXPECT_TRUE(static_cast<bool>(zero || nonzero));
  EXPECT_EQ(1, nonzero ? 1 : 0);
  EXPECT_EQ(0, zero ? 1 : 0);

  int loop_count = 0;
  for (; nonzero && loop_count < 3; ++loop_count)
    {
    }
  EXPECT_EQ(3, loop_count);

  cxx14::error_code::_Bool_type member = nonzero;
  EXPECT_TRUE(member != 0);
  (nonzero.*member)();
  const cxx14::error_code::_Bool_type zero_member = zero;
  EXPECT_TRUE(zero_member == 0);

  bool implicit_nonzero = nonzero;
  bool implicit_zero = zero;
  EXPECT_TRUE(implicit_nonzero);
  EXPECT_FALSE(implicit_zero);

  EXPECT_FALSE((cxx14::is_convertible<const cxx14::error_code, int>::value));
  EXPECT_TRUE((cxx14::is_convertible<const cxx14::error_code, bool>::value));

  const cxx14::error_condition condition_nonzero(1, cxx14::generic_category());
  const cxx14::error_condition condition_zero;
  EXPECT_TRUE(static_cast<bool>(condition_nonzero));
  EXPECT_FALSE(static_cast<bool>(condition_zero));
  EXPECT_FALSE((cxx14::is_convertible<const cxx14::error_condition, int>::value));
}

TEST(ErrorConst, ExceptionPtrConstSafeBool)
{
  const cxx14::exception_ptr empty;
  EXPECT_FALSE(static_cast<bool>(empty));
  EXPECT_TRUE(!empty);
  EXPECT_TRUE(empty == cxx14::exception_ptr());
  EXPECT_FALSE(empty != cxx14::exception_ptr());
  EXPECT_TRUE(empty == 0);
  EXPECT_TRUE(0 == empty);
  EXPECT_FALSE(empty != 0);
  EXPECT_FALSE(0 != empty);

  cxx14::exception_ptr mutable_ptr = cxx14::make_exception_ptr(41);
  const cxx14::exception_ptr captured = mutable_ptr;
  EXPECT_TRUE(static_cast<bool>(captured));
  EXPECT_FALSE(!captured);
  EXPECT_TRUE(captured == mutable_ptr);
  EXPECT_TRUE(captured != empty);
  EXPECT_TRUE(captured != 0);
  EXPECT_TRUE(0 != captured);

  cxx14::exception_ptr::__safe_bool member = captured;
  EXPECT_TRUE(member != 0);
  cxx14::exception_ptr::__safe_bool null_member = empty;
  EXPECT_TRUE(null_member == 0);

  bool implicit_captured = captured;
  EXPECT_TRUE(implicit_captured);
  EXPECT_TRUE((cxx14::is_convertible<const cxx14::exception_ptr, bool>::value));
  EXPECT_FALSE((cxx14::is_convertible<const cxx14::exception_ptr, int>::value));
}

TEST(ErrorConst, SystemErrorConstApi)
{
  const cxx14::error_code code(2, cxx14::generic_category());
  const cxx14::system_error error(code);

  EXPECT_TRUE(error.code() == code);
  EXPECT_TRUE(&error.code() == &error.code());
  EXPECT_TRUE(error.what() != 0);

  const cxx14::exception &base = error;
  EXPECT_TRUE(base.what() != 0);

  const cxx14::system_error copied(error);
  EXPECT_TRUE(copied.code() == code);
  EXPECT_TRUE(copied.what() != 0);

  const cxx14::error_code &code_ref = error.code();
  EXPECT_EQ(2, code_ref.value());
}

TEST(ErrorConst, ConstErrorCategoryVirtuals)
{
  const const_test_category category;
  const cxx14::error_category &category_ref = category;

  EXPECT_STREQ("const-test", category_ref.name());
  EXPECT_TRUE(category_ref.message(3) == "const-test:3");
  EXPECT_TRUE(category_ref.message(-4) == "const-test:-4");
  EXPECT_EQ(3, category_ref.default_error_condition(3).value());
  EXPECT_TRUE(&category_ref.default_error_condition(3).category() == &category);

  const cxx14::error_code code(3, category_ref);
  const cxx14::error_condition condition(3, category_ref);
  EXPECT_TRUE(category_ref.equivalent(3, condition));
  EXPECT_TRUE(category_ref.equivalent(code, 3));
  EXPECT_FALSE(category_ref.equivalent(4, condition));
  EXPECT_FALSE(category_ref.equivalent(code, 4));

  EXPECT_TRUE(category_ref == category);
  EXPECT_FALSE(category_ref != category);
  EXPECT_FALSE(category < category);

  EXPECT_TRUE(code.message() == "const-test:3");
  EXPECT_TRUE(code.default_error_condition().category() == category);
}

TEST(ErrorConst, NestedExceptionConstApi)
{
  const cxx14::nested_exception empty_nested;
  EXPECT_FALSE(static_cast<bool>(empty_nested.nested_ptr()));
  const cxx14::nested_exception copied_nested(empty_nested);
  EXPECT_FALSE(static_cast<bool>(copied_nested.nested_ptr()));

  bool nested_seen = false;
  try
    {
      try
        {
          throw plain_runtime_error("first");
        }
      catch (const plain_runtime_error &first)
        {
          try
            {
              cxx14::throw_with_nested(first);
            }
          catch (const plain_runtime_error &second)
            {
              const plain_runtime_error &second_const = second;
              const cxx14::nested_exception *nested_base =
                  dynamic_cast<const cxx14::nested_exception *>(
                      &second_const);
              EXPECT_TRUE(nested_base != 0);
              if (nested_base != 0)
                {
                  EXPECT_TRUE(static_cast<bool>(nested_base->nested_ptr()));
                }
              try
                {
                  cxx14::rethrow_if_nested(second_const);
                }
              catch (const plain_runtime_error &third)
                {
                  nested_seen = true;
                  EXPECT_TRUE(third.what() != 0);
                }
            }
        }
    }
  catch (...)
    {
      ADD_FAILURE() << "unexpected outer catch";
    }
  EXPECT_TRUE(nested_seen);

  bool const_lvalue_thrown = false;
  try
    {
      throw plain_runtime_error("inner");
    }
  catch (const plain_runtime_error &handled)
    {
      const plain_runtime_error local("local");
      try
        {
          cxx14::throw_with_nested(local);
        }
      catch (const plain_runtime_error &nested)
        {
          const_lvalue_thrown = true;
          EXPECT_TRUE(nested.what() != 0);
        }
      (void)handled;
    }
  EXPECT_TRUE(const_lvalue_thrown);
}

TEST(ErrorConst, ConstObjectStreamOutputAndCvIdentity)
{
  const cxx14::error_code code(9, cxx14::generic_category());
  ::std::ostringstream stream;
  stream << code;
  EXPECT_FALSE(stream.str().empty());

  EXPECT_TRUE((cxx14::is_same<
               cxx14::remove_cv<const cxx14::error_code>::type,
               cxx14::error_code>::value));
  EXPECT_TRUE((cxx14::is_same<
               cxx14::remove_cv<const cxx14::error_condition>::type,
               cxx14::error_condition>::value));
  EXPECT_TRUE((cxx14::is_same<
               cxx14::remove_cv<const cxx14::exception_ptr>::type,
               cxx14::exception_ptr>::value));
  EXPECT_TRUE((cxx14::is_const<const cxx14::error_code>::value));
  EXPECT_FALSE((cxx14::is_volatile<const cxx14::error_code>::value));
  EXPECT_TRUE((cxx14::is_const<const cxx14::exception_ptr>::value));
}
