// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// cxx14 error 模块 error_category / 类别单例 / 流输出单元测试。
//
// 契约行：docs/test-contract/error.md 的 #19、#20、#25（A 类，含 #20 的
// B 类 message() 文本边界）。只包含公开聚合头 <cxx14/error/error.hpp>；
// 确定性文本断言使用共享辅助头里的 fixed_category。

#include <gtest/gtest.h>

#include <cxx14/error/error.hpp>

#include <cerrno>
#include <sstream>
#include <string>

#include "unit/error/support_error_categories.hpp"

namespace
{

// 全部虚函数都改写的类别：验证经 error_category& 的虚分派。
class overriding_category : public cxx14::error_category
{
 public:
  virtual const char *name() const throw() { return "overriding"; }

  virtual std::string message(int) const { return std::string("overriding message"); }

  virtual cxx14::error_condition default_error_condition(int __value) const throw()
  { return cxx14::error_condition(__value + 1000, cxx14::generic_category()); }

  virtual bool equivalent(int __value, const cxx14::error_condition &__condition) const throw()
  { return __condition.value() == __value + 2000; }

  virtual bool equivalent(const cxx14::error_code &__code, int __value) const throw()
  { return __code.value() == __value + 3000; }
};

struct tracked_category : public cxx14::error_category
{
  bool *destroyed;

  explicit tracked_category(bool *__flag) : destroyed(__flag) { }

  virtual const char *name() const throw() { return "tracked"; }
  virtual std::string message(int) const { return std::string("tracked"); }

  ~tracked_category() throw() { *destroyed = true; }
};

} // namespace

// CONTRACT: error:19 —— 默认构造/比较：按对象地址判定，operator< 为指针序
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
  EXPECT_FALSE(first < first);              // 非自反
  EXPECT_FALSE(first_again < first);
  EXPECT_EQ(first_before_second, !(second < first)); // 反对称
}

// CONTRACT: error:19 —— 基类默认实现：
//   default_error_condition(i) = error_condition(i, *this)
//   equivalent(i, cond)        = default_error_condition(i) == cond
//   equivalent(code, i)        = *this == code.category() && code.value() == i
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

// CONTRACT: error:19 —— 派生类的 virtual 改写经 error_category& 正确分派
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

// CONTRACT: error:19 —— virtual ~error_category()：经基类指针删除派生类别
TEST(ErrorCategory, VirtualDestructorRunsForDerived)
{
  bool destroyed = false;
  {
    cxx14::error_category *base = new tracked_category(&destroyed);
    delete base;
  }
  EXPECT_TRUE(destroyed);
}

// CONTRACT: error:20 —— generic_category()/system_category() 返回静态单例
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

// CONTRACT: error:20 —— system 的 default_error_condition 映射到 generic（errno 值不变）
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

  // POSIX errno 域的正向映射
  EXPECT_TRUE(system.equivalent(ENOENT,
    cxx14::make_error_condition(cxx14::errc::no_such_file_or_directory)));
  EXPECT_TRUE(generic.equivalent(ENOENT,
    cxx14::make_error_condition(cxx14::errc::no_such_file_or_directory)));
  EXPECT_FALSE(system.equivalent(ENOENT,
    cxx14::make_error_condition(cxx14::errc::invalid_argument)));

  // BUG-ERROR-009 方向：equivalent(code, i) 只认同类别同值
  EXPECT_TRUE(system.equivalent(cxx14::error_code(ENOENT, system), ENOENT));
  EXPECT_FALSE(system.equivalent(cxx14::error_code(ENOENT, generic), ENOENT));
}

// CONTRACT: error:20 —— message() 文本只断言非空/稳定（宿主 strerror 文本为实现定义）
// CONTRACT: error:25 —— ostream << error_code 输出 "name:value"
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
