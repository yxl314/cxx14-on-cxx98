// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/error/error.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <exception>
#include <stdexcept>
#include <string>

#include "unit/error/support_error_categories.hpp"

namespace
{

int &derived_dtor_count()
{
  static int count = 0;
  return count;
}

class counting_category : public cxx14::error_category
{
 public:
  counting_category() : _M_name("counting") {}
  virtual ~counting_category() throw() { ++derived_dtor_count(); }

  virtual const char *name() const throw() { return _M_name; }
  virtual std::string message(int __cxx14_value) const
  {
    return std::string("counting:") + char('0' + (__cxx14_value % 10));
  }

 private:
  const char *_M_name;
};

int &nested_dtor_count()
{
  static int count = 0;
  return count;
}

class counting_nested : public cxx14::nested_exception
{
 public:
  counting_nested() {}
  virtual ~counting_nested() throw() { ++nested_dtor_count(); }
};

}

TEST(ErrorSpecialMembers, ErrorCodeConditionTrivialCopy)
{
  EXPECT_TRUE((cxx14::is_trivially_copyable<cxx14::error_code>::value));
  EXPECT_TRUE((cxx14::is_trivially_copyable<cxx14::error_condition>::value));
  EXPECT_TRUE((cxx14::is_trivially_destructible<cxx14::error_code>::value));
  EXPECT_TRUE((cxx14::is_trivially_destructible<cxx14::error_condition>::value));
  EXPECT_TRUE((cxx14::is_trivially_copy_constructible<
               cxx14::error_code>::value));
  EXPECT_TRUE((cxx14::is_trivially_copy_assignable<
               cxx14::error_code>::value));

  cxx14::error_code ec;
  EXPECT_EQ(0, ec.value());
  EXPECT_TRUE(&ec.category() == &cxx14::system_category());
  cxx14::error_condition cond;
  EXPECT_EQ(0, cond.value());
  EXPECT_TRUE(&cond.category() == &cxx14::generic_category());

  const cxx14::error_code source(
      EINVAL, cxx14_test_error::alternate_category());
  cxx14::error_code copy(source);
  EXPECT_EQ(EINVAL, copy.value());
  EXPECT_TRUE(&copy.category() == &cxx14_test_error::alternate_category());

  cxx14::error_code assigned;
  assigned = source;
  EXPECT_EQ(EINVAL, assigned.value());
  EXPECT_TRUE(&assigned.category() ==
              &cxx14_test_error::alternate_category());
  cxx14::error_code &self = assigned;
  assigned = self;
  EXPECT_EQ(EINVAL, assigned.value());

  const cxx14::error_condition condition_source(
      EAGAIN, cxx14_test_error::other_category());
  cxx14::error_condition condition_copy(condition_source);
  cxx14::error_condition condition_assigned;
  condition_assigned = condition_source;
  EXPECT_EQ(EAGAIN, condition_copy.value());
  EXPECT_EQ(EAGAIN, condition_assigned.value());
  EXPECT_TRUE(&condition_assigned.category() ==
              &cxx14_test_error::other_category());

  cxx14::error_condition from_enum;
  from_enum = cxx14::errc::invalid_argument;
  EXPECT_TRUE(from_enum.category() == cxx14::generic_category());
  EXPECT_EQ((int)cxx14::errc::invalid_argument, from_enum.value());
}

TEST(ErrorSpecialMembers, SystemErrorCopyAndVirtualDestructor)
{
  EXPECT_TRUE((cxx14::is_copy_constructible<cxx14::system_error>::value));
  EXPECT_TRUE((cxx14::is_copy_assignable<cxx14::system_error>::value));
  EXPECT_FALSE((cxx14::is_trivially_copyable<cxx14::system_error>::value));

  const cxx14::error_code code(EACCES,
                               cxx14_test_error::alternate_category());
  cxx14::system_error original(code);
  EXPECT_EQ(EACCES, original.code().value());
  EXPECT_TRUE(&original.code().category() ==
              &cxx14_test_error::alternate_category());
  EXPECT_TRUE(original.what() != 0);

  cxx14::system_error copy(original);
  EXPECT_EQ(EACCES, copy.code().value());
  EXPECT_STREQ(original.what(), copy.what());

  cxx14::system_error assigned;
  assigned = original;
  EXPECT_EQ(EACCES, assigned.code().value());
  cxx14::system_error &self = assigned;
  assigned = self;
  EXPECT_EQ(EACCES, assigned.code().value());

  cxx14::system_error implicit = code;
  EXPECT_EQ(EACCES, implicit.code().value());

  cxx14::exception *base = new cxx14::system_error(code);
  delete base;
  cxx14::runtime_error *runtime_base = new cxx14::system_error(code);
  delete runtime_base;
}

TEST(ErrorSpecialMembers, ErrorCategoryAbstractAndVirtualDestructor)
{
  EXPECT_TRUE((cxx14::is_abstract<cxx14::error_category>::value));
  EXPECT_FALSE((cxx14::is_copy_constructible<cxx14::error_category>::value));

  derived_dtor_count() = 0;
  cxx14::error_category *base = new counting_category();
  EXPECT_STREQ("counting", base->name());
  delete base;
  EXPECT_EQ(1, derived_dtor_count());

  counting_category first;
  counting_category second;
  cxx14::error_category &first_base = first;
  cxx14::error_category &first_alias = first;
  cxx14::error_category &second_base = second;
  EXPECT_TRUE(first_base == first_alias);
  EXPECT_FALSE(first_base == second_base);
  EXPECT_TRUE(first_base != second_base);
  EXPECT_FALSE(first_base < first_alias);
  EXPECT_FALSE(second_base < second_base);
}

TEST(ErrorSpecialMembers, ExceptionPtrSpecialMembers)
{
  EXPECT_TRUE((cxx14::is_copy_constructible<cxx14::exception_ptr>::value));
  EXPECT_TRUE((cxx14::is_copy_assignable<cxx14::exception_ptr>::value));
  EXPECT_FALSE((cxx14::is_trivially_copyable<cxx14::exception_ptr>::value));
  EXPECT_FALSE((cxx14::is_trivially_destructible<cxx14::exception_ptr>::value));

  cxx14::exception_ptr empty;
  EXPECT_FALSE(empty);

  cxx14::exception_ptr first = cxx14::make_exception_ptr(7);
  EXPECT_TRUE(first);
  {
    cxx14::exception_ptr copy(first);
    EXPECT_TRUE(copy);
    EXPECT_TRUE(copy == first);
  }
  EXPECT_TRUE(first);

  cxx14::exception_ptr assigned;
  assigned = first;
  EXPECT_TRUE(assigned == first);
  cxx14::exception_ptr &self = assigned;
  assigned = self;
  EXPECT_TRUE(assigned == first);

  cxx14::tag<cxx14::exception_ptr> first_tag(first);
  cxx14::exception_ptr moved(first_tag);
  EXPECT_TRUE(moved);
  EXPECT_FALSE(first);
  bool caught_after_move = false;
  try
    {
      cxx14::rethrow_exception(moved);
    }
  catch (int value)
    {
      caught_after_move = (value == 7);
    }
  catch (...)
    {
    }
  EXPECT_TRUE(caught_after_move);

  cxx14::exception_ptr source = cxx14::make_exception_ptr(9);
  cxx14::exception_ptr target;
  target = cxx14::tag<cxx14::exception_ptr>(source);
  EXPECT_TRUE(target);
  EXPECT_FALSE(source);
}

TEST(ErrorSpecialMembers, ExceptionPtrCopyAssignmentReplacesTarget)
{
  cxx14::exception_ptr first = cxx14::make_exception_ptr(1);
  cxx14::exception_ptr second = cxx14::make_exception_ptr(2.5);
  EXPECT_TRUE(first != second);

  first = second;
  EXPECT_TRUE(first == second);
  EXPECT_TRUE(first);
  EXPECT_TRUE(second);

  bool caught_double = false;
  try
    {
      cxx14::rethrow_exception(first);
    }
  catch (double value)
    {
      caught_double = (value == 2.5);
    }
  catch (...)
    {
    }
  EXPECT_TRUE(caught_double);
}

TEST(ErrorSpecialMembers, NestedExceptionSpecialMembers)
{
  EXPECT_TRUE((cxx14::is_copy_constructible<cxx14::nested_exception>::value));
  EXPECT_TRUE((cxx14::is_copy_assignable<cxx14::nested_exception>::value));
  EXPECT_FALSE((cxx14::is_trivially_copyable<cxx14::nested_exception>::value));
  EXPECT_TRUE((cxx14::is_polymorphic<cxx14::nested_exception>::value));

  cxx14::nested_exception empty;
  EXPECT_FALSE(empty.nested_ptr());

  bool checked_inside_catch = false;
  try
    {
      throw 31;
    }
  catch (int)
    {
      cxx14::nested_exception captured;
      EXPECT_TRUE(captured.nested_ptr());

      cxx14::nested_exception copied(captured);
      EXPECT_TRUE(copied.nested_ptr());
      EXPECT_TRUE(copied.nested_ptr() == captured.nested_ptr());

      cxx14::nested_exception assigned;
      assigned = captured;
      EXPECT_TRUE(assigned.nested_ptr() == captured.nested_ptr());
      cxx14::nested_exception &self = assigned;
      assigned = self;
      EXPECT_TRUE(assigned.nested_ptr() == captured.nested_ptr());
      checked_inside_catch = true;
    }
  EXPECT_TRUE(checked_inside_catch);

  bool checked_wrapped = false;
  try
    {
      cxx14::throw_with_nested(cxx14::runtime_error("outer"));
    }
  catch (const cxx14::nested_exception &wrapped)
    {
      cxx14::nested_exception copy(wrapped);
      EXPECT_TRUE(copy.nested_ptr() == wrapped.nested_ptr());
      cxx14::nested_exception assigned;
      assigned = wrapped;
      EXPECT_TRUE(assigned.nested_ptr() == wrapped.nested_ptr());
      checked_wrapped = true;
    }
  EXPECT_TRUE(checked_wrapped);

  nested_dtor_count() = 0;
  cxx14::nested_exception *base = new counting_nested();
  delete base;
  EXPECT_EQ(1, nested_dtor_count());
}

TEST(ErrorSpecialMembers, TraitMatrix)
{
  cxx14::error_code default_code;
  cxx14::error_condition default_condition;
  cxx14::system_error default_error;
  cxx14::exception_ptr default_ptr;
  cxx14::nested_exception default_nested;
  EXPECT_EQ(0, default_code.value());
  EXPECT_EQ(0, default_condition.value());
  EXPECT_EQ(0, default_error.code().value());
  EXPECT_FALSE(static_cast<bool>(default_ptr));
  EXPECT_FALSE(default_nested.nested_ptr());
  (void)default_condition;

  EXPECT_FALSE((cxx14::is_trivially_default_constructible<
                cxx14::error_code>::value));
  EXPECT_FALSE((cxx14::is_trivially_copyable<cxx14::system_error>::value));

  EXPECT_TRUE((cxx14::is_convertible<cxx14::errc,
                                     cxx14::error_condition>::value));
  EXPECT_FALSE((cxx14::is_convertible<cxx14::errc,
                                      cxx14::error_code>::value));
  EXPECT_TRUE((cxx14::is_convertible<cxx14::error_code,
                                     cxx14::system_error>::value));
}
