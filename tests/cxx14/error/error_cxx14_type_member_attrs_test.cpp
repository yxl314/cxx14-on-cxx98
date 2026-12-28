// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/error/error.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <exception>
#include <stdexcept>
#include <string>
#include <system_error>
#include <type_traits>

namespace
{

struct copy_only_payload
{
  explicit copy_only_payload(int __v) : value(__v) { }
  copy_only_payload(const copy_only_payload &) = default;
  copy_only_payload(copy_only_payload &&) = delete;
  virtual ~copy_only_payload() { }
  int value;
};

struct throwing_dtor_payload
{
  explicit throwing_dtor_payload(int __v) : value(__v) { }
  throwing_dtor_payload(const throwing_dtor_payload &) = default;
  throwing_dtor_payload(throwing_dtor_payload &&) noexcept = default;
  virtual ~throwing_dtor_payload() noexcept(false) { }
  int value;
};

TEST(ErrorCxx14TypeMemberAttrs, ErrcValueInitAndMakeHelpers)
{
  const cxx14::error_condition assigned = cxx14::errc{};
  EXPECT_EQ(0, assigned.value());
  EXPECT_TRUE(&assigned.category() == &cxx14::generic_category());

  cxx14::error_condition assigned_later;
  assigned_later = cxx14::errc{};
  EXPECT_EQ(0, assigned_later.value());
  EXPECT_TRUE(&assigned_later.category() == &cxx14::generic_category());

  const cxx14::error_condition direct(cxx14::errc{});
  EXPECT_EQ(0, direct.value());
  EXPECT_TRUE(&direct.category() == &cxx14::generic_category());

  const cxx14::error_condition made_condition =
    cxx14::make_error_condition(cxx14::errc{});
  EXPECT_EQ(0, made_condition.value());
  EXPECT_TRUE(&made_condition.category() == &cxx14::generic_category());
  EXPECT_TRUE(made_condition
              == cxx14::error_condition(0, cxx14::generic_category()));

  const cxx14::error_code made_code = cxx14::make_error_code(cxx14::errc{});
  EXPECT_EQ(0, made_code.value());
  EXPECT_TRUE(&made_code.category() == &cxx14::generic_category());
  EXPECT_TRUE(made_code == cxx14::error_code(0, cxx14::generic_category()));

  const std::error_condition std_condition = std::errc{};
  EXPECT_EQ(std_condition.value(), made_condition.value());
  EXPECT_STREQ(std_condition.category().name(), made_condition.category().name());
  EXPECT_EQ(std::make_error_code(std::errc{}).value(), made_code.value());
  EXPECT_STREQ(std::make_error_code(std::errc{}).category().name(),
               made_code.category().name());
  EXPECT_EQ(std::make_error_condition(std::errc{}).value(),
            made_condition.value());
  EXPECT_STREQ(std::make_error_condition(std::errc{}).category().name(),
               made_condition.category().name());

  const cxx14::error_condition non_zero =
    cxx14::make_error_condition(cxx14::errc::invalid_argument);
  EXPECT_EQ(EINVAL, non_zero.value());
  EXPECT_TRUE(&non_zero.category() == &cxx14::generic_category());
  const cxx14::error_code non_zero_code =
    cxx14::make_error_code(cxx14::errc::invalid_argument);
  EXPECT_EQ(EINVAL, non_zero_code.value());
}

TEST(ErrorCxx14TypeMemberAttrs, ErrcValueInitAndScopedEnumBoundary)
{
  cxx14::errc zero = cxx14::errc{};
  EXPECT_EQ(cxx14::make_error_condition(cxx14::errc::_enum(0)),
            cxx14::make_error_condition(zero));
  EXPECT_EQ(0, cxx14::make_error_code(zero).value());
  EXPECT_TRUE(&cxx14::make_error_condition(zero).category()
              == &cxx14::generic_category());

  const cxx14::error_condition from_enum = cxx14::errc::invalid_argument;
  EXPECT_EQ(EINVAL, from_enum.value());
  EXPECT_TRUE(&from_enum.category() == &cxx14::generic_category());

  const std::error_condition std_zero = std::errc{};
  EXPECT_EQ(std_zero.value(), cxx14::make_error_condition(cxx14::errc{}).value());
  EXPECT_STREQ(std_zero.category().name(),
               cxx14::make_error_condition(cxx14::errc{}).category().name());

}

TEST(ErrorCxx14TypeMemberAttrs, PublicTypeTraitsObservableFacts)
{
  cxx14::error_code source(7, cxx14::generic_category());
  cxx14::error_code copied = source;
  EXPECT_EQ(source, copied);
  EXPECT_EQ(7, copied.value());
  EXPECT_TRUE(&copied.category() == &source.category());

  cxx14::error_condition condition_source(9, cxx14::generic_category());
  cxx14::error_condition condition_copied = condition_source;
  EXPECT_EQ(condition_source, condition_copied);
  EXPECT_EQ(9, condition_copied.value());

  EXPECT_EQ(0, cxx14::make_error_condition(cxx14::errc()).value());
  EXPECT_EQ(0, cxx14::make_error_code(cxx14::errc()).value());

}

TEST(ErrorCxx14TypeMemberAttrs, ErrorCodeKeepsErrcRejected)
{
  const cxx14::error_code from_enum = cxx14::make_error_code(cxx14::errc::_enum(0));
  EXPECT_EQ(0, from_enum.value());
  EXPECT_TRUE(&from_enum.category() == &cxx14::generic_category());
  EXPECT_TRUE(from_enum == cxx14::error_code(0, cxx14::generic_category()));

  const cxx14::error_code from_value(5, cxx14::generic_category());
  EXPECT_EQ(5, from_value.value());
  EXPECT_STREQ("generic", from_value.category().name());
  EXPECT_FALSE(from_value == from_enum);
}

TEST(ErrorCxx14TypeMemberAttrs, ErrorConditionAcceptsErrcValueInit)
{
  const cxx14::error_condition zero = cxx14::errc{};
  EXPECT_EQ(cxx14::error_condition(), zero);
  EXPECT_TRUE(&zero.category() == &cxx14::generic_category());
  EXPECT_FALSE(static_cast<bool>(zero));

  const cxx14::error_condition non_zero(cxx14::errc::invalid_argument);
  EXPECT_EQ(EINVAL, non_zero.value());
  EXPECT_NE(cxx14::error_condition(), non_zero);
  EXPECT_TRUE(static_cast<bool>(non_zero));
}

TEST(ErrorCxx14TypeMemberAttrs, ThrowWithNestedCopyOnlyPayloadBoundary)
{
  int nested_value = -1;
  try
    {
      try
        {
          const copy_only_payload source(41);
          throw source;
        }
      catch (const copy_only_payload &)
        {
          const copy_only_payload nested(42);
          cxx14::throw_with_nested(nested);
        }
    }
  catch (const copy_only_payload &__outer)
    {
      EXPECT_EQ(42, __outer.value);
      try
        {
          cxx14::rethrow_if_nested(__outer);
        }
      catch (const copy_only_payload &__inner)
        {
          nested_value = __inner.value;
        }
    }
  EXPECT_EQ(41, nested_value);
}

TEST(ErrorCxx14TypeMemberAttrs, ThrowWithNestedThrowingDestructorBoundary)
{
  int nested_value = -1;
  try
    {
      try
        {
          throw throwing_dtor_payload(51);
        }
      catch (const throwing_dtor_payload &)
        {
          cxx14::throw_with_nested(throwing_dtor_payload(52));
        }
    }
  catch (const throwing_dtor_payload &__outer)
    {
      EXPECT_EQ(52, __outer.value);
      try
        {
          cxx14::rethrow_if_nested(__outer);
        }
      catch (const throwing_dtor_payload &__inner)
        {
          nested_value = __inner.value;
        }
    }
  EXPECT_EQ(51, nested_value);
}

}
