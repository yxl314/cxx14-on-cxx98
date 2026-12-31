// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/error/error.hpp>

#include <exception>
#include <stdexcept>
#include <string>
#include <typeinfo>

#include "unit/error/support_error_categories.hpp"

namespace
{

class value_category_error : public std::runtime_error
{
 public:
  explicit value_category_error(const char *__what)
    : std::runtime_error(__what)
  {
  }
};

template <typename T>
struct reference_binding_probe
{
  template <typename U>
  static char test_lvalue(U &);

  template <typename U>
  static char (&test_lvalue(...))[2];

  template <typename U>
  static char test_const(U const &);

  template <typename U>
  static char (&test_const(...))[2];

  enum
  {
    lvalue_to_nonconst_ref = (sizeof(test_lvalue<T>(*(T *)0)) == 1 ? 1 : 0),
    rvalue_to_nonconst_ref = (sizeof(test_lvalue<T>(T())) == 1 ? 1 : 0),
    lvalue_to_const_ref = (sizeof(test_const<T>(*(T *)0)) == 1 ? 1 : 0),
    rvalue_to_const_ref = (sizeof(test_const<T>(T())) == 1 ? 1 : 0)
  };
};

typedef reference_binding_probe<cxx14::error_code> error_code_binding;
typedef reference_binding_probe<cxx14::error_condition> error_condition_binding;
typedef reference_binding_probe<cxx14::exception_ptr> exception_ptr_binding;
typedef reference_binding_probe<cxx14::system_error> system_error_binding;

}

TEST(ErrorValueCategory, RvalueErrorCodeObservers)
{
  const cxx14::error_category &category = cxx14_test_error::alternate_category();

  EXPECT_EQ(5, cxx14::error_code(5, category).value());
  EXPECT_TRUE(&cxx14::error_code(5, category).category() == &category);
  EXPECT_EQ("alternate:5", cxx14::error_code(5, category).message());
  EXPECT_EQ(5, cxx14::error_code(5, category).default_error_condition().value());

  EXPECT_TRUE(static_cast<bool>(cxx14::error_code(5, category)));
  EXPECT_FALSE(static_cast<bool>(cxx14::error_code()));
  EXPECT_FALSE(!cxx14::error_code(5, category));
  EXPECT_TRUE(!cxx14::error_code());

  EXPECT_TRUE(cxx14::error_code(5, category) == cxx14::error_code(5, category));
  EXPECT_FALSE(cxx14::error_code(5, category) != cxx14::error_code(5, category));
  EXPECT_FALSE(cxx14::error_code(5, category) == cxx14::error_code(6, category));
  EXPECT_TRUE(cxx14::error_code(5, category) < cxx14::error_code(6, category));

  cxx14::error_code().clear();
  cxx14::error_code(1, category).assign(7, category);
  cxx14::error_code assigned;
  cxx14::error_code(1, category) = assigned;
  EXPECT_EQ(0, assigned.value());
}

TEST(ErrorValueCategory, RvalueErrorConditionObservers)
{
  const cxx14::error_category &category = cxx14_test_error::alternate_category();

  EXPECT_EQ(7, cxx14::error_condition(7, category).value());
  EXPECT_TRUE(&cxx14::error_condition(7, category).category() == &category);
  EXPECT_EQ("alternate:7", cxx14::error_condition(7, category).message());
  EXPECT_TRUE(static_cast<bool>(cxx14::error_condition(7, category)));
  EXPECT_FALSE(static_cast<bool>(cxx14::error_condition()));
  EXPECT_TRUE(!cxx14::error_condition());
  EXPECT_TRUE(cxx14::error_condition(7, category)
              == cxx14::error_condition(7, category));
  EXPECT_TRUE(cxx14::error_condition(7, category)
              != cxx14::error_condition(8, category));

  cxx14::error_condition().clear();
  cxx14::error_condition(1, category).assign(9, category);
}

TEST(ErrorValueCategory, RvalueExceptionPtrSafeBoolAndComparisons)
{
  EXPECT_TRUE(static_cast<bool>(cxx14::make_exception_ptr(11)));
  EXPECT_FALSE(static_cast<bool>(cxx14::exception_ptr()));
  EXPECT_TRUE(!cxx14::exception_ptr());
  EXPECT_FALSE(!cxx14::make_exception_ptr(11));
  EXPECT_TRUE(cxx14::make_exception_ptr(11) != cxx14::exception_ptr());
  EXPECT_TRUE(cxx14::exception_ptr() == cxx14::exception_ptr());
  EXPECT_TRUE(cxx14::exception_ptr() == 0);
  EXPECT_TRUE(0 == cxx14::exception_ptr());
  EXPECT_FALSE(cxx14::exception_ptr() != 0);

  int caught = 0;
  try
    {
      cxx14::rethrow_exception(cxx14::make_exception_ptr(12));
    }
  catch (int value)
    {
      caught = value;
    }
  EXPECT_EQ(12, caught);

  cxx14::exception_ptr copied(cxx14::make_exception_ptr(13));
  EXPECT_TRUE(static_cast<bool>(copied));
  const cxx14::exception_ptr &bound = cxx14::make_exception_ptr(14);
  EXPECT_TRUE(static_cast<bool>(bound));
}

TEST(ErrorValueCategory, RvalueSystemErrorObservers)
{
  const cxx14::error_category &category = cxx14_test_error::alternate_category();

  const cxx14::error_code code =
      cxx14::system_error(cxx14::error_code(3, category)).code();
  EXPECT_EQ(3, code.value());
  EXPECT_TRUE(&code.category() == &category);

  const std::string what =
      cxx14::system_error(cxx14::error_code(3, category)).what();
  EXPECT_FALSE(what.empty());
  EXPECT_LT(what.find("alternate:3"), what.size());

  const cxx14::exception &base =
      cxx14::system_error(cxx14::error_code(4, category));
  EXPECT_TRUE(base.what() != 0);
}

TEST(ErrorValueCategory, RefBindingBoundaries)
{
  EXPECT_TRUE((bool)(error_code_binding::lvalue_to_nonconst_ref));
  EXPECT_FALSE((bool)(error_code_binding::rvalue_to_nonconst_ref));
  EXPECT_TRUE((bool)(error_code_binding::rvalue_to_const_ref));

  EXPECT_TRUE((bool)(error_condition_binding::lvalue_to_nonconst_ref));
  EXPECT_FALSE((bool)(error_condition_binding::rvalue_to_nonconst_ref));
  EXPECT_TRUE((bool)(error_condition_binding::rvalue_to_const_ref));

  EXPECT_TRUE((bool)(exception_ptr_binding::lvalue_to_nonconst_ref));
  EXPECT_FALSE((bool)(exception_ptr_binding::rvalue_to_nonconst_ref));
  EXPECT_TRUE((bool)(exception_ptr_binding::rvalue_to_const_ref));

  EXPECT_TRUE((bool)(system_error_binding::lvalue_to_nonconst_ref));
  EXPECT_FALSE((bool)(system_error_binding::rvalue_to_nonconst_ref));
  EXPECT_TRUE((bool)(system_error_binding::rvalue_to_const_ref));

  const cxx14::error_category &category = cxx14_test_error::alternate_category();
  EXPECT_TRUE(category.equivalent(5, cxx14::error_condition(5, category)));
  EXPECT_TRUE(category.equivalent(cxx14::error_code(5, category), 5));
}

TEST(ErrorValueCategory, ThrowWithNestedRvalueParity)
{
  bool lvalue_wrapped = false;
  try
    {
      try
        {
          throw value_category_error("outer-lvalue");
        }
      catch (const value_category_error &outer)
        {
          const value_category_error wrapped_value("inner-lvalue");
          try
            {
              cxx14::throw_with_nested(wrapped_value);
            }
          catch (const value_category_error &inner)
            {
              lvalue_wrapped = true;
              const cxx14::nested_exception *nested =
                  dynamic_cast<const cxx14::nested_exception *>(&inner);
              EXPECT_TRUE(nested != 0);
              if (nested != 0)
                {
                  EXPECT_TRUE(static_cast<bool>(nested->nested_ptr()));
                }
            }
          (void)outer;
        }
    }
  catch (...)
    {
      ADD_FAILURE() << "unexpected outer catch (lvalue)";
    }
  EXPECT_TRUE(lvalue_wrapped);

  bool rvalue_wrapped = false;
  try
    {
      try
        {
          throw value_category_error("outer-rvalue");
        }
      catch (const value_category_error &outer)
        {
          try
            {
              cxx14::throw_with_nested(value_category_error("inner-rvalue"));
            }
          catch (const value_category_error &inner)
            {
              rvalue_wrapped = true;
              const cxx14::nested_exception *nested =
                  dynamic_cast<const cxx14::nested_exception *>(&inner);
              EXPECT_TRUE(nested != 0);
              if (nested != 0)
                {
                  EXPECT_TRUE(static_cast<bool>(nested->nested_ptr()));
                }
            }
          (void)outer;
        }
    }
  catch (...)
    {
      ADD_FAILURE() << "unexpected outer catch (rvalue)";
    }
  EXPECT_TRUE(rvalue_wrapped);

  cxx14::rethrow_if_nested(value_category_error("plain-rvalue"));
  cxx14::rethrow_if_nested(cxx14::make_error_code(cxx14::errc::invalid_argument));
  SUCCEED();
}

TEST(ErrorValueCategory, MakeExceptionPtrRvalueAndLvalue)
{
  int caught_rvalue = 0;
  try
    {
      cxx14::rethrow_exception(cxx14::make_exception_ptr(21));
    }
  catch (int value)
    {
      caught_rvalue = value;
    }
  EXPECT_EQ(21, caught_rvalue);

  std::string caught_text;
  try
    {
      cxx14::rethrow_exception(
          cxx14::make_exception_ptr(value_category_error("rvalue-object")));
    }
  catch (const value_category_error &error)
    {
      caught_text = error.what();
    }
  EXPECT_EQ("rvalue-object", caught_text);

  value_category_error lvalue("lvalue-object");
  try
    {
      cxx14::rethrow_exception(cxx14::make_exception_ptr(lvalue));
    }
  catch (const value_category_error &error)
    {
      caught_text = error.what();
    }
  EXPECT_EQ("lvalue-object", caught_text);
}
