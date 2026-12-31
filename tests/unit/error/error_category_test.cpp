// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/error/error.hpp>

#include <cerrno>
#include <sstream>
#include <string>

#include "unit/error/support_error_categories.hpp"

namespace
{

class overriding_category : public cxx14::error_category
{
 public:
  virtual const char *name() const throw() { return "overriding"; }

  virtual std::string message(int) const { return std::string("overriding message"); }

  virtual cxx14::error_condition default_error_condition(int __cxx14_value) const throw()
  { return cxx14::error_condition(__cxx14_value + 1000, cxx14::generic_category()); }

  virtual bool equivalent(int __cxx14_value, const cxx14::error_condition &__condition) const throw()
  { return __condition.value() == __cxx14_value + 2000; }

  virtual bool equivalent(const cxx14::error_code &__code, int __cxx14_value) const throw()
  { return __code.value() == __cxx14_value + 3000; }
};

struct tracked_category : public cxx14::error_category
{
  bool *destroyed;

  explicit tracked_category(bool *__flag) : destroyed(__flag) { }

  virtual const char *name() const throw() { return "tracked"; }
  virtual std::string message(int) const { return std::string("tracked"); }

  ~tracked_category() throw() { *destroyed = true; }
};

}

TEST(ErrorCategory, CategoryIdentityAndComparison)
{
  const cxx14::error_category &first = cxx14_test_error::alternate_category();
  const cxx14::error_category &first_again = cxx14_test_error::alternate_category();
  const cxx14::error_category &second = cxx14_test_error::other_category();

  EXPECT_TRUE(&first == &first_again);
  EXPECT_TRUE(first == first_again);
  EXPECT_FALSE(first != first_again);
  EXPECT_TRUE(&first != &second);
  EXPECT_TRUE(first != second);
  EXPECT_FALSE(first == second);

  const bool first_before_second = first < second;
  EXPECT_FALSE(first < first);
  EXPECT_FALSE(first_again < first);
  EXPECT_EQ(first_before_second, !(second < first));
}

TEST(ErrorCategory, CategoryBaseVirtualDefaults)
{
  const cxx14::error_category &category = cxx14_test_error::alternate_category();

  cxx14::error_condition defaulted = category.default_error_condition(7);
  EXPECT_EQ(7, defaulted.value());
  EXPECT_TRUE(&defaulted.category() == &category);

  EXPECT_TRUE(category.equivalent(7, defaulted));
  EXPECT_FALSE(category.equivalent(7, cxx14::error_condition(7, cxx14::generic_category())));

  EXPECT_TRUE(category.equivalent(cxx14::error_code(7, category), 7));
  EXPECT_FALSE(category.equivalent(cxx14::error_code(8, category), 7));
  EXPECT_FALSE(category.equivalent(cxx14::error_code(7, cxx14::generic_category()), 7));
}

TEST(ErrorCategory, CategoryOverridesDispatched)
{
  overriding_category overriding;
  const cxx14::error_category &base = overriding;

  EXPECT_STREQ("overriding", base.name());
  EXPECT_EQ("overriding message", base.message(3));

  const cxx14::error_condition defaulted = base.default_error_condition(5);
  EXPECT_EQ(1005, defaulted.value());
  EXPECT_TRUE(&defaulted.category() == &cxx14::generic_category());

  EXPECT_TRUE(base.equivalent(5, cxx14::error_condition(2005, cxx14::generic_category())));
  EXPECT_FALSE(base.equivalent(5, cxx14::error_condition(5, cxx14::generic_category())));
  EXPECT_TRUE(base.equivalent(cxx14::error_code(3005, cxx14::generic_category()), 5));
  EXPECT_FALSE(base.equivalent(cxx14::error_code(5, cxx14::generic_category()), 5));
}

TEST(ErrorCategory, VirtualDestructorRunsForDerived)
{
  bool destroyed = false;
  {
    cxx14::error_category *base = new tracked_category(&destroyed);
    delete base;
  }
  EXPECT_TRUE(destroyed);
}

TEST(ErrorCategory, GenericAndSystemCategorySingletons)
{
  const cxx14::error_category &generic = cxx14::generic_category();
  const cxx14::error_category &system = cxx14::system_category();

  EXPECT_TRUE(&generic == &cxx14::generic_category());
  EXPECT_TRUE(&system == &cxx14::system_category());
  EXPECT_STREQ("generic", generic.name());
  EXPECT_STREQ("system", system.name());
  EXPECT_TRUE(&generic != &system);
  EXPECT_TRUE(generic != system);
  EXPECT_FALSE(generic == system);
  EXPECT_NO_THROW(cxx14::generic_category());
  EXPECT_NO_THROW(cxx14::system_category());
}

TEST(ErrorCategory, SystemCategoryConditionMapping)
{
  const cxx14::error_category &generic = cxx14::generic_category();
  const cxx14::error_category &system = cxx14::system_category();

  const cxx14::error_condition generic_condition = generic.default_error_condition(ENOENT);
  EXPECT_EQ(ENOENT, generic_condition.value());
  EXPECT_TRUE(&generic_condition.category() == &generic);

  const cxx14::error_condition system_condition = system.default_error_condition(ENOENT);
  EXPECT_EQ(ENOENT, system_condition.value());
  EXPECT_TRUE(&system_condition.category() == &generic);

  EXPECT_TRUE(system.equivalent(ENOENT,
    cxx14::make_error_condition(cxx14::errc::no_such_file_or_directory)));
  EXPECT_TRUE(generic.equivalent(ENOENT,
    cxx14::make_error_condition(cxx14::errc::no_such_file_or_directory)));
  EXPECT_FALSE(system.equivalent(ENOENT,
    cxx14::make_error_condition(cxx14::errc::invalid_argument)));

  EXPECT_TRUE(system.equivalent(cxx14::error_code(ENOENT, system), ENOENT));
  EXPECT_FALSE(system.equivalent(cxx14::error_code(ENOENT, generic), ENOENT));
}

TEST(ErrorCategory, MessageTextAndStreamOperator)
{
  const cxx14::error_category &generic = cxx14::generic_category();
  const std::string generic_message =
    generic.message(static_cast<int>(cxx14::errc::no_such_file_or_directory));
  EXPECT_FALSE(generic_message.empty());
  EXPECT_EQ(generic_message,
    generic.message(static_cast<int>(cxx14::errc::no_such_file_or_directory)));

  const cxx14::error_category &system = cxx14::system_category();
  EXPECT_FALSE(system.message(EINVAL).empty());
  EXPECT_FALSE(cxx14::error_code(EINVAL, system).message().empty());

  std::ostringstream custom_stream;
  custom_stream << cxx14::error_code(42, cxx14_test_error::alternate_category());
  EXPECT_EQ("alternate:42", custom_stream.str());

  std::ostringstream default_stream;
  default_stream << cxx14::error_code();
  EXPECT_EQ("system:0", default_stream.str());

  std::ostringstream generic_stream;
  generic_stream << cxx14::make_error_code(cxx14::errc::invalid_argument);
  std::ostringstream expected;
  expected << "generic:" << static_cast<int>(cxx14::errc::invalid_argument);
  EXPECT_EQ(expected.str(), generic_stream.str());
}
