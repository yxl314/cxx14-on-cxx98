// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// error · C++98 档公开多态面测试（1.1.7 virtual / override / final 审查配套）
//
// 用途：
//   * 锁定 C++98 模式下 3 个公开多态类（error_category / nested_exception /
//     system_error）的虚析构与多态删除语义（`delete base_ptr` 触发派生析构）；
//   * 锁定 `system_error::what()` 覆写经 `std::runtime_error&` 与 `std::exception&`
//     的虚派发路径（1.1.7 为 what() 补 `CXX14_DETAIL_OVERRIDE` 后，C++98 展开为空，
//     仍须保持原虚派发语义与 what 文本）；
//   * 锁定用户派生异常类覆写 what() 后经 `std::exception*` 多态删除/派发的行为。
//
// 说明：C++98 无 `override`/`final` 关键字，本文件按 C++98 虚覆写语法编写；C++14 档
// 的 override/final 语义面由 `tests/cxx14/error/error_cxx14_override_final_test.cpp`
// 与 `tests/negative/error/` 的 `NEG-STD: c++14` 用例锁定。
// 本文件只经公开聚合头，不引用内部名（CXX14_DETAIL_* / cxx14::detail::）。

#include <cxx14/error/error.hpp>

#include <gtest/gtest.h>

#include <exception>
#include <stdexcept>
#include <string>

namespace
{

class tracked_category : public cxx14::error_category
{
 public:
  explicit tracked_category(int *__alive) : _alive(__alive) { ++*_alive; }

  ~tracked_category() throw() { --*_alive; }

  const char *name() const throw() { return "tracked-category"; }

  std::string message(int __v) const
  {
    (void)__v;
    return "tracked";
  }

 private:
  int *_alive;
};

class tracked_nested : public cxx14::nested_exception
{
 public:
  explicit tracked_nested(int *__alive) : _alive(__alive) { ++*_alive; }

  ~tracked_nested() throw() { --*_alive; }

 private:
  int *_alive;
};

class tracked_system_error : public cxx14::system_error
{
 public:
  tracked_system_error(const cxx14::error_code &__ec, int *__alive)
    : cxx14::system_error(__ec, "user-ctx"), _alive(__alive)
  {
    ++*_alive;
  }

  ~tracked_system_error() throw() { --*_alive; }

  const char *what() const throw() { return "user-system-error"; }

 private:
  int *_alive;
};

} // namespace

TEST(ErrorPolymorphism, SystemErrorWhatDispatchesThroughStandardBases)
{
  int alive = 0;
  tracked_category cat(&alive);
  cxx14::error_code code(7, cat);
  cxx14::system_error err(code, "ctx");

  const std::runtime_error &as_runtime = err;
  const std::exception &as_exception = err;

  EXPECT_STREQ(err.what(), as_runtime.what());
  EXPECT_STREQ(err.what(), as_exception.what());
  EXPECT_EQ(std::string("ctx: tracked"), std::string(err.what()));
}

TEST(ErrorPolymorphism, SystemErrorUserOverrideDispatchesThroughExceptionBase)
{
  int alive = 0;
  tracked_category cat(&alive);
  cxx14::error_code code(5, cat);

  int derived_alive = 0;
  std::exception *base = new tracked_system_error(code, &derived_alive);
  EXPECT_EQ(1, derived_alive);
  EXPECT_STREQ("user-system-error", base->what());
  delete base;
  EXPECT_EQ(0, derived_alive);
}

TEST(ErrorPolymorphism, ErrorCategoryVirtualDestructorRunsThroughBase)
{
  int alive = 0;
  cxx14::error_category *base = new tracked_category(&alive);
  EXPECT_EQ(1, alive);
  EXPECT_STREQ("tracked-category", base->name());
  EXPECT_EQ(std::string("tracked"), base->message(1));
  delete base;
  EXPECT_EQ(0, alive);
}

TEST(ErrorPolymorphism, NestedExceptionVirtualDestructorRunsThroughBase)
{
  int alive = 0;
  cxx14::nested_exception *base = new tracked_nested(&alive);
  EXPECT_EQ(1, alive);
  EXPECT_TRUE(base->nested_ptr() == cxx14::exception_ptr());
  delete base;
  EXPECT_EQ(0, alive);
}

TEST(ErrorPolymorphism, SystemErrorVirtualDestructorRunsThroughExceptionBase)
{
  int alive = 0;
  tracked_category cat(&alive);
  cxx14::error_code code(9, cat);

  int derived_alive = 0;
  std::exception *base = new tracked_system_error(code, &derived_alive);
  EXPECT_EQ(1, derived_alive);
  delete base;
  EXPECT_EQ(0, derived_alive);
}
