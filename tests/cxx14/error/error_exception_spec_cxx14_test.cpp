// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/error/error.hpp>

#include <gtest/gtest.h>

#include <cerrno>
#include <cstddef>
#include <exception>
#include <new>
#include <ostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <system_error>
#include <type_traits>
#include <typeinfo>
#include <utility>

namespace cxx14_error_spec_test
{

enum code
{
  code_value = 42
};

enum cond
{
  cond_value = 43
};

inline cxx14::error_code make_error_code(code __e) throw()
{ return cxx14::error_code(static_cast<int>(__e), cxx14::generic_category()); }

inline cxx14::error_condition make_error_condition(cond __e) throw()
{ return cxx14::error_condition(static_cast<int>(__e), cxx14::generic_category()); }

}

namespace std_error_spec_test
{

enum code
{
  code_value = 42
};

enum cond
{
  cond_value = 43
};

inline std::error_code make_error_code(code __e) noexcept
{ return std::error_code(static_cast<int>(__e), std::generic_category()); }

inline std::error_condition make_error_condition(cond __e) noexcept
{ return std::error_condition(static_cast<int>(__e), std::generic_category()); }

}

namespace cxx14
{

template <>
struct is_error_code_enum<cxx14_error_spec_test::code> : public true_type
{ };

template <>
struct is_error_condition_enum<cxx14_error_spec_test::cond> : public true_type
{ };

}

namespace std
{

template <>
struct is_error_code_enum<std_error_spec_test::code> : public true_type
{ };

template <>
struct is_error_condition_enum<std_error_spec_test::cond> : public true_type
{ };

}

#define CXX14_ERROR_SPEC_NOTHROW(ours_expr, std_expr) \
  do { \
    EXPECT_EQ(static_cast<bool>(noexcept((ours_expr))), \
              static_cast<bool>(noexcept((std_expr)))) \
      << "noexcept 对拍: " #ours_expr " vs " #std_expr; \
    EXPECT_TRUE(static_cast<bool>(noexcept((ours_expr)))) << #ours_expr; \
  } while (false)

#define CXX14_ERROR_SPEC_MAY_THROW(ours_expr, std_expr) \
  do { \
    EXPECT_EQ(static_cast<bool>(noexcept((ours_expr))), \
              static_cast<bool>(noexcept((std_expr)))) \
      << "noexcept 对拍: " #ours_expr " vs " #std_expr; \
    EXPECT_FALSE(static_cast<bool>(noexcept((ours_expr)))) << #ours_expr; \
  } while (false)

#define CXX14_ERROR_SPEC_TRAIT(ours_expr, std_expr) \
  static_assert(((ours_expr)) == ((std_expr)), \
                "trait 对拍失败: " #ours_expr " != " #std_expr)

TEST(ErrorExceptionSpecCxx14, NothrowSurfaceMatchesStd)
{
  CXX14_ERROR_SPEC_NOTHROW(cxx14::error_code(), std::error_code());
  CXX14_ERROR_SPEC_NOTHROW((cxx14::error_code(1, cxx14::generic_category())),
                           (std::error_code(1, std::generic_category())));
  CXX14_ERROR_SPEC_NOTHROW(cxx14::error_code(cxx14_error_spec_test::code_value),
                           std::error_code(std_error_spec_test::code_value));
  CXX14_ERROR_SPEC_NOTHROW(std::declval<cxx14::error_code&>() =
                               std::declval<const cxx14::error_code&>(),
                           std::declval<std::error_code&>() =
                               std::declval<const std::error_code&>());
  CXX14_ERROR_SPEC_NOTHROW(std::declval<cxx14::error_code&>() =
                               cxx14_error_spec_test::code_value,
                           std::declval<std::error_code&>() =
                               std_error_spec_test::code_value);
  CXX14_ERROR_SPEC_NOTHROW(std::declval<cxx14::error_code&>().clear(),
                           std::declval<std::error_code&>().clear());
  CXX14_ERROR_SPEC_NOTHROW(std::declval<const cxx14::error_code&>().value(),
                           std::declval<const std::error_code&>().value());
  CXX14_ERROR_SPEC_NOTHROW(std::declval<const cxx14::error_code&>().category(),
                           std::declval<const std::error_code&>().category());
  CXX14_ERROR_SPEC_NOTHROW(
      std::declval<const cxx14::error_code&>().default_error_condition(),
      std::declval<const std::error_code&>().default_error_condition());
  CXX14_ERROR_SPEC_NOTHROW(
      static_cast<bool>(std::declval<const cxx14::error_code&>()),
      static_cast<bool>(std::declval<const std::error_code&>()));
  CXX14_ERROR_SPEC_NOTHROW(!std::declval<const cxx14::error_code&>(),
                           !std::declval<const std::error_code&>());
  CXX14_ERROR_SPEC_NOTHROW(
      std::declval<const cxx14::error_code&>() == std::declval<const cxx14::error_code&>(),
      std::declval<const std::error_code&>() == std::declval<const std::error_code&>());
  CXX14_ERROR_SPEC_NOTHROW(
      std::declval<const cxx14::error_code&>() != std::declval<const cxx14::error_code&>(),
      std::declval<const std::error_code&>() != std::declval<const std::error_code&>());
  CXX14_ERROR_SPEC_NOTHROW(
      std::declval<const cxx14::error_code&>() < std::declval<const cxx14::error_code&>(),
      std::declval<const std::error_code&>() < std::declval<const std::error_code&>());
  CXX14_ERROR_SPEC_NOTHROW(
      std::declval<const cxx14::error_code&>() == std::declval<const cxx14::error_condition&>(),
      std::declval<const std::error_code&>() == std::declval<const std::error_condition&>());
  CXX14_ERROR_SPEC_NOTHROW(
      std::declval<const cxx14::error_condition&>() == std::declval<const cxx14::error_code&>(),
      std::declval<const std::error_condition&>() == std::declval<const std::error_code&>());
  CXX14_ERROR_SPEC_NOTHROW(
      std::declval<const cxx14::error_code&>() != std::declval<const cxx14::error_condition&>(),
      std::declval<const std::error_code&>() != std::declval<const std::error_condition&>());
  CXX14_ERROR_SPEC_NOTHROW(
      std::declval<const cxx14::error_condition&>() != std::declval<const cxx14::error_code&>(),
      std::declval<const std::error_condition&>() != std::declval<const std::error_code&>());

  CXX14_ERROR_SPEC_NOTHROW(cxx14::error_condition(), std::error_condition());
  CXX14_ERROR_SPEC_NOTHROW((cxx14::error_condition(1, cxx14::generic_category())),
                           (std::error_condition(1, std::generic_category())));
  CXX14_ERROR_SPEC_NOTHROW(cxx14::error_condition(cxx14::errc::invalid_argument),
                           std::error_condition(std::errc::invalid_argument));
  CXX14_ERROR_SPEC_NOTHROW(cxx14::error_condition(cxx14_error_spec_test::cond_value),
                           std::error_condition(std_error_spec_test::cond_value));
  CXX14_ERROR_SPEC_NOTHROW(std::declval<cxx14::error_condition&>() =
                               std::declval<const cxx14::error_condition&>(),
                           std::declval<std::error_condition&>() =
                               std::declval<const std::error_condition&>());
  CXX14_ERROR_SPEC_NOTHROW(std::declval<cxx14::error_condition&>() =
                               cxx14::errc::invalid_argument,
                           std::declval<std::error_condition&>() =
                               std::errc::invalid_argument);
  CXX14_ERROR_SPEC_NOTHROW(std::declval<cxx14::error_condition&>() =
                               cxx14_error_spec_test::cond_value,
                           std::declval<std::error_condition&>() =
                               std_error_spec_test::cond_value);
  CXX14_ERROR_SPEC_NOTHROW(std::declval<cxx14::error_condition&>().clear(),
                           std::declval<std::error_condition&>().clear());
  CXX14_ERROR_SPEC_NOTHROW(std::declval<const cxx14::error_condition&>().value(),
                           std::declval<const std::error_condition&>().value());
  CXX14_ERROR_SPEC_NOTHROW(std::declval<const cxx14::error_condition&>().category(),
                           std::declval<const std::error_condition&>().category());
  CXX14_ERROR_SPEC_NOTHROW(
      static_cast<bool>(std::declval<const cxx14::error_condition&>()),
      static_cast<bool>(std::declval<const std::error_condition&>()));
  CXX14_ERROR_SPEC_NOTHROW(!std::declval<const cxx14::error_condition&>(),
                           !std::declval<const std::error_condition&>());
  CXX14_ERROR_SPEC_NOTHROW(
      std::declval<const cxx14::error_condition&>() ==
          std::declval<const cxx14::error_condition&>(),
      std::declval<const std::error_condition&>() ==
          std::declval<const std::error_condition&>());
  CXX14_ERROR_SPEC_NOTHROW(
      std::declval<const cxx14::error_condition&>() !=
          std::declval<const cxx14::error_condition&>(),
      std::declval<const std::error_condition&>() !=
          std::declval<const std::error_condition&>());
  CXX14_ERROR_SPEC_NOTHROW(
      std::declval<const cxx14::error_condition&>() <
          std::declval<const cxx14::error_condition&>(),
      std::declval<const std::error_condition&>() <
          std::declval<const std::error_condition&>());

  CXX14_ERROR_SPEC_NOTHROW(std::declval<const cxx14::error_category&>().name(),
                           std::declval<const std::error_category&>().name());
  CXX14_ERROR_SPEC_NOTHROW(
      std::declval<const cxx14::error_category&>().default_error_condition(0),
      std::declval<const std::error_category&>().default_error_condition(0));
  CXX14_ERROR_SPEC_NOTHROW(
      std::declval<const cxx14::error_category&>().equivalent(
          0, std::declval<const cxx14::error_condition&>()),
      std::declval<const std::error_category&>().equivalent(
          0, std::declval<const std::error_condition&>()));
  CXX14_ERROR_SPEC_NOTHROW(
      std::declval<const cxx14::error_category&>().equivalent(
          std::declval<const cxx14::error_code&>(), 0),
      std::declval<const std::error_category&>().equivalent(
          std::declval<const std::error_code&>(), 0));
  CXX14_ERROR_SPEC_NOTHROW(
      std::declval<const cxx14::error_category&>() < std::declval<const cxx14::error_category&>(),
      std::declval<const std::error_category&>() < std::declval<const std::error_category&>());
  CXX14_ERROR_SPEC_NOTHROW(
      std::declval<const cxx14::error_category&>() == std::declval<const cxx14::error_category&>(),
      std::declval<const std::error_category&>() == std::declval<const std::error_category&>());
  CXX14_ERROR_SPEC_NOTHROW(
      std::declval<const cxx14::error_category&>() != std::declval<const cxx14::error_category&>(),
      std::declval<const std::error_category&>() != std::declval<const std::error_category&>());
  CXX14_ERROR_SPEC_NOTHROW(cxx14::generic_category(), std::generic_category());
  CXX14_ERROR_SPEC_NOTHROW(cxx14::system_category(), std::system_category());
  CXX14_ERROR_SPEC_NOTHROW(cxx14::make_error_code(cxx14::errc::invalid_argument),
                           std::make_error_code(std::errc::invalid_argument));
  CXX14_ERROR_SPEC_NOTHROW(cxx14::make_error_condition(cxx14::errc::invalid_argument),
                           std::make_error_condition(std::errc::invalid_argument));

  CXX14_ERROR_SPEC_NOTHROW(std::declval<const cxx14::system_error&>().code(),
                           std::declval<const std::system_error&>().code());
  EXPECT_TRUE(noexcept(std::declval<const cxx14::system_error&>().what()))
      << "cxx14::system_error::what() 应为无条件 noexcept";
  CXX14_ERROR_SPEC_NOTHROW(std::declval<cxx14::system_error&>().~system_error(),
                           std::declval<std::system_error&>().~system_error());

  CXX14_ERROR_SPEC_NOTHROW(cxx14::exception_ptr(), std::exception_ptr());
  CXX14_ERROR_SPEC_NOTHROW(cxx14::exception_ptr(std::declval<const cxx14::exception_ptr&>()),
                           std::exception_ptr(std::declval<const std::exception_ptr&>()));
  CXX14_ERROR_SPEC_NOTHROW(cxx14::exception_ptr(std::declval<cxx14::exception_ptr&&>()),
                           std::exception_ptr(std::declval<std::exception_ptr&&>()));
  CXX14_ERROR_SPEC_NOTHROW(cxx14::exception_ptr(nullptr), std::exception_ptr(nullptr));
  CXX14_ERROR_SPEC_NOTHROW(std::declval<cxx14::exception_ptr&>() =
                               std::declval<const cxx14::exception_ptr&>(),
                           std::declval<std::exception_ptr&>() =
                               std::declval<const std::exception_ptr&>());
  CXX14_ERROR_SPEC_NOTHROW(std::declval<cxx14::exception_ptr&>() =
                               std::declval<cxx14::exception_ptr&&>(),
                           std::declval<std::exception_ptr&>() =
                               std::declval<std::exception_ptr&&>());
  CXX14_ERROR_SPEC_NOTHROW(std::declval<cxx14::exception_ptr&>().~exception_ptr(),
                           std::declval<std::exception_ptr&>().~exception_ptr());
  EXPECT_TRUE(noexcept(std::declval<cxx14::exception_ptr&>().swap(
      std::declval<cxx14::exception_ptr&>())))
      << "cxx14::exception_ptr 成员 swap 应为无条件 noexcept";
  EXPECT_TRUE(noexcept(std::swap(std::declval<cxx14::exception_ptr&>(),
                                 std::declval<cxx14::exception_ptr&>())))
      << "std::swap(cxx14::exception_ptr&, cxx14::exception_ptr&) 应为 noexcept";
  CXX14_ERROR_SPEC_NOTHROW(!std::declval<const cxx14::exception_ptr&>(),
                           !std::declval<const std::exception_ptr&>());
  CXX14_ERROR_SPEC_NOTHROW(
      static_cast<bool>(std::declval<const cxx14::exception_ptr&>()),
      static_cast<bool>(std::declval<const std::exception_ptr&>()));
  CXX14_ERROR_SPEC_NOTHROW(
      std::declval<const cxx14::exception_ptr&>() == std::declval<const cxx14::exception_ptr&>(),
      std::declval<const std::exception_ptr&>() == std::declval<const std::exception_ptr&>());
  CXX14_ERROR_SPEC_NOTHROW(
      std::declval<const cxx14::exception_ptr&>() != std::declval<const cxx14::exception_ptr&>(),
      std::declval<const std::exception_ptr&>() != std::declval<const std::exception_ptr&>());
  CXX14_ERROR_SPEC_NOTHROW(
      std::declval<const cxx14::exception_ptr&>() == nullptr,
      std::declval<const std::exception_ptr&>() == nullptr);
  CXX14_ERROR_SPEC_NOTHROW(
      nullptr == std::declval<const cxx14::exception_ptr&>(),
      nullptr == std::declval<const std::exception_ptr&>());
  CXX14_ERROR_SPEC_NOTHROW(
      std::declval<const cxx14::exception_ptr&>() != nullptr,
      std::declval<const std::exception_ptr&>() != nullptr);
  CXX14_ERROR_SPEC_NOTHROW(
      nullptr != std::declval<const cxx14::exception_ptr&>(),
      nullptr != std::declval<const std::exception_ptr&>());
  CXX14_ERROR_SPEC_NOTHROW(cxx14::current_exception(), std::current_exception());
  CXX14_ERROR_SPEC_NOTHROW(cxx14::make_exception_ptr(1), std::make_exception_ptr(1));

  CXX14_ERROR_SPEC_NOTHROW(cxx14::nested_exception(), std::nested_exception());
  CXX14_ERROR_SPEC_NOTHROW(
      cxx14::nested_exception(std::declval<const cxx14::nested_exception&>()),
      std::nested_exception(std::declval<const std::nested_exception&>()));
  CXX14_ERROR_SPEC_NOTHROW(
      std::declval<cxx14::nested_exception&>() =
          std::declval<const cxx14::nested_exception&>(),
      std::declval<std::nested_exception&>() =
          std::declval<const std::nested_exception&>());
  CXX14_ERROR_SPEC_NOTHROW(std::declval<cxx14::nested_exception&>().~nested_exception(),
                           std::declval<std::nested_exception&>().~nested_exception());
  CXX14_ERROR_SPEC_NOTHROW(std::declval<const cxx14::nested_exception&>().nested_ptr(),
                           std::declval<const std::nested_exception&>().nested_ptr());

  EXPECT_TRUE(noexcept(std::declval<const cxx14::exception_ptr&>().CXX14_EXCEPTION_TYPE_CXA()));
  EXPECT_TRUE(noexcept(std::declval<const cxx14::exception_ptr&>() == (void *)0));
  EXPECT_TRUE(noexcept(std::declval<const cxx14::exception_ptr&>() != (void *)0));
  EXPECT_TRUE(noexcept((void *)0 == std::declval<const cxx14::exception_ptr&>()));
  EXPECT_TRUE(noexcept((void *)0 != std::declval<const cxx14::exception_ptr&>()));
}

TEST(ErrorExceptionSpecCxx14, MayThrowSurfaceMatchesStd)
{
  CXX14_ERROR_SPEC_MAY_THROW(std::declval<const cxx14::error_code&>().message(),
                             std::declval<const std::error_code&>().message());
  CXX14_ERROR_SPEC_MAY_THROW(std::declval<const cxx14::error_condition&>().message(),
                             std::declval<const std::error_condition&>().message());
  CXX14_ERROR_SPEC_MAY_THROW(std::declval<const cxx14::error_category&>().message(0),
                             std::declval<const std::error_category&>().message(0));
  CXX14_ERROR_SPEC_MAY_THROW(
      std::declval<std::ostream&>() << std::declval<const cxx14::error_code&>(),
      std::declval<std::ostream&>() << std::declval<const std::error_code&>());

  EXPECT_FALSE(noexcept(cxx14::system_error()))
      << "cxx14::system_error 默认构造应可抛（不标 throw()）";
  CXX14_ERROR_SPEC_MAY_THROW(cxx14::system_error(cxx14::error_code()),
                             std::system_error(std::error_code()));
  CXX14_ERROR_SPEC_MAY_THROW(cxx14::system_error(cxx14::error_code(), "x"),
                             std::system_error(std::error_code(), "x"));
  CXX14_ERROR_SPEC_MAY_THROW(
      cxx14::system_error(cxx14::error_code(), std::declval<const std::string&>()),
      std::system_error(std::error_code(), std::declval<const std::string&>()));
  CXX14_ERROR_SPEC_MAY_THROW((cxx14::system_error(1, cxx14::generic_category())),
                             (std::system_error(1, std::generic_category())));
  CXX14_ERROR_SPEC_MAY_THROW((cxx14::system_error(1, cxx14::generic_category(), "x")),
                             (std::system_error(1, std::generic_category(), "x")));

  CXX14_ERROR_SPEC_MAY_THROW(cxx14::rethrow_exception(std::declval<cxx14::exception_ptr>()),
                             std::rethrow_exception(std::declval<std::exception_ptr>()));
  CXX14_ERROR_SPEC_MAY_THROW(std::declval<const cxx14::nested_exception&>().rethrow_nested(),
                             std::declval<const std::nested_exception&>().rethrow_nested());
  CXX14_ERROR_SPEC_MAY_THROW(
      cxx14::throw_with_nested(std::declval<const std::runtime_error&>()),
      std::throw_with_nested(std::declval<const std::runtime_error&>()));
  CXX14_ERROR_SPEC_MAY_THROW(
      cxx14::rethrow_if_nested(std::declval<const std::runtime_error&>()),
      std::rethrow_if_nested(std::declval<const std::runtime_error&>()));

  using std::swap;
  EXPECT_FALSE(noexcept(swap(std::declval<cxx14::exception_ptr&>(),
                             std::declval<cxx14::exception_ptr&>())))
      << "cxx14::__exception_ptr::swap 不应声明 throw()";

  EXPECT_FALSE(noexcept(cxx14::__throw_system_error(1)));
  EXPECT_FALSE(noexcept(cxx14::__throw_runtime_error("x")));
  EXPECT_FALSE(noexcept(cxx14::__throw_invalid_argument("x")));
  EXPECT_FALSE(noexcept(cxx14::__throw_out_of_range("x")));
  EXPECT_FALSE(noexcept(cxx14::__throw_logic_error("x")));
}

TEST(ErrorExceptionSpecCxx14, TraitParityWithHostStd)
{
  CXX14_ERROR_SPEC_TRAIT((std::is_nothrow_default_constructible<cxx14::error_code>::value),
                         (std::is_nothrow_default_constructible<std::error_code>::value));
  CXX14_ERROR_SPEC_TRAIT((std::is_nothrow_copy_constructible<cxx14::error_code>::value),
                         (std::is_nothrow_copy_constructible<std::error_code>::value));
  CXX14_ERROR_SPEC_TRAIT((std::is_nothrow_move_constructible<cxx14::error_code>::value),
                         (std::is_nothrow_move_constructible<std::error_code>::value));
  CXX14_ERROR_SPEC_TRAIT((std::is_nothrow_copy_assignable<cxx14::error_code>::value),
                         (std::is_nothrow_copy_assignable<std::error_code>::value));
  CXX14_ERROR_SPEC_TRAIT((std::is_nothrow_move_assignable<cxx14::error_code>::value),
                         (std::is_nothrow_move_assignable<std::error_code>::value));
  CXX14_ERROR_SPEC_TRAIT((std::is_nothrow_destructible<cxx14::error_code>::value),
                         (std::is_nothrow_destructible<std::error_code>::value));
  CXX14_ERROR_SPEC_TRAIT(
      (std::is_nothrow_constructible<cxx14::error_code, int,
                                     const cxx14::error_category&>::value),
      (std::is_nothrow_constructible<std::error_code, int,
                                     const std::error_category&>::value));
  CXX14_ERROR_SPEC_TRAIT(
      (std::is_nothrow_constructible<cxx14::error_code,
                                     cxx14_error_spec_test::code>::value),
      (std::is_nothrow_constructible<std::error_code,
                                     std_error_spec_test::code>::value));
  CXX14_ERROR_SPEC_TRAIT(
      (std::is_nothrow_assignable<cxx14::error_code&,
                                  cxx14_error_spec_test::code>::value),
      (std::is_nothrow_assignable<std::error_code&,
                                  std_error_spec_test::code>::value));

  CXX14_ERROR_SPEC_TRAIT((std::is_nothrow_default_constructible<cxx14::error_condition>::value),
                         (std::is_nothrow_default_constructible<std::error_condition>::value));
  CXX14_ERROR_SPEC_TRAIT((std::is_nothrow_copy_constructible<cxx14::error_condition>::value),
                         (std::is_nothrow_copy_constructible<std::error_condition>::value));
  CXX14_ERROR_SPEC_TRAIT((std::is_nothrow_move_constructible<cxx14::error_condition>::value),
                         (std::is_nothrow_move_constructible<std::error_condition>::value));
  CXX14_ERROR_SPEC_TRAIT((std::is_nothrow_copy_assignable<cxx14::error_condition>::value),
                         (std::is_nothrow_copy_assignable<std::error_condition>::value));
  CXX14_ERROR_SPEC_TRAIT((std::is_nothrow_move_assignable<cxx14::error_condition>::value),
                         (std::is_nothrow_move_assignable<std::error_condition>::value));
  CXX14_ERROR_SPEC_TRAIT((std::is_nothrow_destructible<cxx14::error_condition>::value),
                         (std::is_nothrow_destructible<std::error_condition>::value));
  CXX14_ERROR_SPEC_TRAIT(
      (std::is_nothrow_constructible<cxx14::error_condition, int,
                                     const cxx14::error_category&>::value),
      (std::is_nothrow_constructible<std::error_condition, int,
                                     const std::error_category&>::value));
  CXX14_ERROR_SPEC_TRAIT(
      (std::is_nothrow_constructible<cxx14::error_condition,
                                     cxx14::errc::_enum>::value),
      (std::is_nothrow_constructible<std::error_condition, std::errc>::value));
  CXX14_ERROR_SPEC_TRAIT(
      (std::is_nothrow_assignable<cxx14::error_condition&,
                                  cxx14::errc::_enum>::value),
      (std::is_nothrow_assignable<std::error_condition&, std::errc>::value));
  CXX14_ERROR_SPEC_TRAIT(
      (std::is_nothrow_constructible<cxx14::error_condition,
                                     cxx14_error_spec_test::cond>::value),
      (std::is_nothrow_constructible<std::error_condition,
                                     std_error_spec_test::cond>::value));

  CXX14_ERROR_SPEC_TRAIT((cxx14::is_error_code_enum<cxx14::errc>::value),
                         (std::is_error_code_enum<std::errc>::value));
  CXX14_ERROR_SPEC_TRAIT((cxx14::is_error_condition_enum<cxx14::errc>::value),
                         (std::is_error_condition_enum<std::errc>::value));
  CXX14_ERROR_SPEC_TRAIT(
      (cxx14::is_error_code_enum<cxx14_error_spec_test::code>::value),
      (std::is_error_code_enum<std_error_spec_test::code>::value));
  CXX14_ERROR_SPEC_TRAIT(
      (cxx14::is_error_condition_enum<cxx14_error_spec_test::cond>::value),
      (std::is_error_condition_enum<std_error_spec_test::cond>::value));
  CXX14_ERROR_SPEC_TRAIT((cxx14::is_error_code_enum<int>::value),
                         (std::is_error_code_enum<int>::value));
  static_assert(cxx14::is_error_condition_enum<cxx14::errc::_enum>::value,
                "errc::_enum 必须为 error_condition 枚举（scoped-enum 模拟）");
  static_assert(!cxx14::is_error_code_enum<cxx14::errc::_enum>::value,
                "errc::_enum 不得为 error_code 枚举（C++14 [syserr.errcode.enum]）");

  CXX14_ERROR_SPEC_TRAIT((std::is_nothrow_destructible<cxx14::error_category>::value),
                         (std::is_nothrow_destructible<std::error_category>::value));
  CXX14_ERROR_SPEC_TRAIT((std::is_copy_constructible<cxx14::error_category>::value),
                         (std::is_copy_constructible<std::error_category>::value));
  CXX14_ERROR_SPEC_TRAIT((std::is_copy_assignable<cxx14::error_category>::value),
                         (std::is_copy_assignable<std::error_category>::value));

  CXX14_ERROR_SPEC_TRAIT((std::is_nothrow_destructible<cxx14::system_error>::value),
                         (std::is_nothrow_destructible<std::system_error>::value));
  CXX14_ERROR_SPEC_TRAIT((std::is_nothrow_default_constructible<cxx14::system_error>::value),
                         (std::is_nothrow_default_constructible<std::system_error>::value));
  CXX14_ERROR_SPEC_TRAIT((std::is_constructible<cxx14::system_error, cxx14::error_code>::value),
                         (std::is_constructible<std::system_error, std::error_code>::value));
  CXX14_ERROR_SPEC_TRAIT(
      (std::is_constructible<cxx14::system_error, cxx14::error_code, const char*>::value),
      (std::is_constructible<std::system_error, std::error_code, const char*>::value));
  CXX14_ERROR_SPEC_TRAIT(
      (std::is_nothrow_constructible<cxx14::system_error, cxx14::error_code, const char*>::value),
      (std::is_nothrow_constructible<std::system_error, std::error_code, const char*>::value));
  CXX14_ERROR_SPEC_TRAIT(
      (std::is_constructible<cxx14::system_error, int,
                             const cxx14::error_category&>::value),
      (std::is_constructible<std::system_error, int,
                             const std::error_category&>::value));
  CXX14_ERROR_SPEC_TRAIT(
      (std::is_nothrow_constructible<cxx14::system_error, int,
                                     const cxx14::error_category&>::value),
      (std::is_nothrow_constructible<std::system_error, int,
                                     const std::error_category&>::value));
  CXX14_ERROR_SPEC_TRAIT((std::is_nothrow_copy_constructible<cxx14::system_error>::value),
                         (std::is_nothrow_copy_constructible<std::system_error>::value));
  CXX14_ERROR_SPEC_TRAIT((std::is_nothrow_move_constructible<cxx14::system_error>::value),
                         (std::is_nothrow_move_constructible<std::system_error>::value));
  CXX14_ERROR_SPEC_TRAIT((std::is_nothrow_copy_assignable<cxx14::system_error>::value),
                         (std::is_nothrow_copy_assignable<std::system_error>::value));
  CXX14_ERROR_SPEC_TRAIT((std::is_nothrow_move_assignable<cxx14::system_error>::value),
                         (std::is_nothrow_move_assignable<std::system_error>::value));

  CXX14_ERROR_SPEC_TRAIT((std::is_nothrow_default_constructible<cxx14::exception_ptr>::value),
                         (std::is_nothrow_default_constructible<std::exception_ptr>::value));
  CXX14_ERROR_SPEC_TRAIT((std::is_nothrow_copy_constructible<cxx14::exception_ptr>::value),
                         (std::is_nothrow_copy_constructible<std::exception_ptr>::value));
  CXX14_ERROR_SPEC_TRAIT((std::is_nothrow_move_constructible<cxx14::exception_ptr>::value),
                         (std::is_nothrow_move_constructible<std::exception_ptr>::value));
  CXX14_ERROR_SPEC_TRAIT((std::is_nothrow_copy_assignable<cxx14::exception_ptr>::value),
                         (std::is_nothrow_copy_assignable<std::exception_ptr>::value));
  CXX14_ERROR_SPEC_TRAIT((std::is_nothrow_move_assignable<cxx14::exception_ptr>::value),
                         (std::is_nothrow_move_assignable<std::exception_ptr>::value));
  CXX14_ERROR_SPEC_TRAIT((std::is_nothrow_destructible<cxx14::exception_ptr>::value),
                         (std::is_nothrow_destructible<std::exception_ptr>::value));
  CXX14_ERROR_SPEC_TRAIT(
      (std::is_nothrow_constructible<cxx14::exception_ptr, std::nullptr_t>::value),
      (std::is_nothrow_constructible<std::exception_ptr, std::nullptr_t>::value));

  CXX14_ERROR_SPEC_TRAIT((std::is_nothrow_default_constructible<cxx14::nested_exception>::value),
                         (std::is_nothrow_default_constructible<std::nested_exception>::value));
  CXX14_ERROR_SPEC_TRAIT((std::is_nothrow_copy_constructible<cxx14::nested_exception>::value),
                         (std::is_nothrow_copy_constructible<std::nested_exception>::value));
  CXX14_ERROR_SPEC_TRAIT((std::is_nothrow_move_constructible<cxx14::nested_exception>::value),
                         (std::is_nothrow_move_constructible<std::nested_exception>::value));
  CXX14_ERROR_SPEC_TRAIT((std::is_nothrow_copy_assignable<cxx14::nested_exception>::value),
                         (std::is_nothrow_copy_assignable<std::nested_exception>::value));
  CXX14_ERROR_SPEC_TRAIT((std::is_nothrow_move_assignable<cxx14::nested_exception>::value),
                         (std::is_nothrow_move_assignable<std::nested_exception>::value));
  CXX14_ERROR_SPEC_TRAIT((std::is_nothrow_destructible<cxx14::nested_exception>::value),
                         (std::is_nothrow_destructible<std::nested_exception>::value));

  EXPECT_TRUE((std::is_nothrow_move_constructible<cxx14::exception_ptr>::value));
  EXPECT_TRUE((std::is_nothrow_destructible<cxx14::system_error>::value));
  EXPECT_TRUE((std::is_nothrow_copy_assignable<cxx14::nested_exception>::value));
  EXPECT_FALSE((std::is_nothrow_default_constructible<cxx14::system_error>::value));
}

TEST(ErrorExceptionSpecCxx14, RuntimeSemanticsUnderDeclaredSpecs)
{
  const cxx14::error_code ec = cxx14::make_error_code(cxx14::errc::invalid_argument);
  const cxx14::error_condition cond =
      cxx14::make_error_condition(cxx14::errc::invalid_argument);
  EXPECT_EQ(EINVAL, ec.value());
  EXPECT_STREQ("generic", ec.category().name());
  EXPECT_TRUE(ec == cond);
  EXPECT_FALSE(ec != cond);
  EXPECT_FALSE(ec == cxx14::error_code());
  EXPECT_EQ(cond, ec.default_error_condition());
  EXPECT_FALSE(ec.message().empty());

  const cxx14::error_code def;
  EXPECT_EQ(0, def.value());
  EXPECT_STREQ("system", def.category().name());
  EXPECT_TRUE(def == cxx14::error_code(0, cxx14::system_category()));
  EXPECT_FALSE(static_cast<bool>(def));
  EXPECT_TRUE(!def);
  EXPECT_TRUE(static_cast<bool>(ec));
  EXPECT_FALSE(!ec);

  std::ostringstream ours_os;
  ours_os << ec;
  std::ostringstream std_os;
  std_os << std::error_code(EINVAL, std::generic_category());
  EXPECT_EQ(std_os.str(), ours_os.str());

  const cxx14::error_category &g = cxx14::generic_category();
  const cxx14::error_category &s = cxx14::system_category();
  EXPECT_EQ(&g, &cxx14::generic_category());
  EXPECT_EQ(&s, &cxx14::system_category());
  const cxx14::error_category &g_alias = g;
  EXPECT_TRUE(g == g_alias);
  EXPECT_FALSE(g != g_alias);
  EXPECT_TRUE(g != s);
  EXPECT_NE(g < s, s < g);

  const cxx14::error_code custom_code = cxx14_error_spec_test::code_value;
  EXPECT_EQ(42, custom_code.value());
  EXPECT_STREQ("generic", custom_code.category().name());
  cxx14::error_code assigned_code;
  assigned_code = cxx14_error_spec_test::code_value;
  EXPECT_TRUE(assigned_code == custom_code);
  const cxx14::error_condition custom_cond = cxx14_error_spec_test::cond_value;
  EXPECT_EQ(43, custom_cond.value());
  cxx14::error_condition assigned_cond;
  assigned_cond = cxx14_error_spec_test::cond_value;
  EXPECT_TRUE(assigned_cond == custom_cond);

  const cxx14::error_code manual(77, cxx14::generic_category());
  EXPECT_EQ(77, manual.value());
  EXPECT_STREQ("generic", manual.category().name());
  EXPECT_EQ(cxx14::error_condition(77, cxx14::generic_category()),
            manual.default_error_condition());

  bool caught_ctx = false;
  try
    {
      throw cxx14::system_error(ec, "ctx");
    }
  catch (const cxx14::system_error &e)
    {
      caught_ctx = true;
      EXPECT_EQ(ec, e.code());
      const std::string what(e.what());
      ASSERT_GE(what.size(), 5u);
      EXPECT_EQ(0, what.compare(0, 5, "ctx: "));
    }
  EXPECT_TRUE(caught_ctx);

  bool caught_rte = false;
  try
    {
      throw cxx14::system_error(ec);
    }
  catch (const std::runtime_error &e)
    {
      caught_rte = true;
      EXPECT_EQ(ec.message(), std::string(e.what()));
    }
  EXPECT_TRUE(caught_rte);

  bool caught_sys = false;
  try
    {
      cxx14::__throw_system_error(EINVAL);
    }
  catch (const cxx14::system_error &e)
    {
      caught_sys = true;
      EXPECT_EQ(EINVAL, e.code().value());
      EXPECT_TRUE(e.code().category() == cxx14::system_category());
    }
  EXPECT_TRUE(caught_sys);

  bool caught_oor = false;
  try
    {
      cxx14::__throw_out_of_range("oor");
    }
  catch (const std::out_of_range &e)
    {
      caught_oor = true;
      EXPECT_STREQ("oor", e.what());
    }
  EXPECT_TRUE(caught_oor);

  bool caught_rt = false;
  try
    {
      cxx14::__throw_runtime_error("rt");
    }
  catch (const std::runtime_error &e)
    {
      caught_rt = true;
      EXPECT_STREQ("rt", e.what());
    }
  EXPECT_TRUE(caught_rt);

  bool caught_ia = false;
  try
    {
      cxx14::__throw_invalid_argument("ia");
    }
  catch (const std::invalid_argument &e)
    {
      caught_ia = true;
      EXPECT_STREQ("ia", e.what());
    }
  EXPECT_TRUE(caught_ia);

  bool caught_le = false;
  try
    {
      cxx14::__throw_logic_error("le");
    }
  catch (const std::logic_error &e)
    {
      caught_le = true;
      EXPECT_STREQ("le", e.what());
    }
  EXPECT_TRUE(caught_le);

  cxx14::exception_ptr empty;
  EXPECT_FALSE(static_cast<bool>(empty));
  EXPECT_TRUE(!empty);
  EXPECT_TRUE(empty == nullptr);
  EXPECT_TRUE(nullptr == empty);
  EXPECT_FALSE(empty != nullptr);
  EXPECT_FALSE(nullptr != empty);
  EXPECT_TRUE(empty == cxx14::exception_ptr());
  EXPECT_FALSE(empty != cxx14::exception_ptr());
  EXPECT_TRUE(empty.CXX14_EXCEPTION_TYPE_CXA() == nullptr);
  EXPECT_FALSE(static_cast<bool>(cxx14::current_exception()));

  cxx14::exception_ptr ep = cxx14::make_exception_ptr(std::runtime_error("mep"));
  EXPECT_TRUE(static_cast<bool>(ep));
  EXPECT_FALSE(!ep);
  EXPECT_FALSE(ep == nullptr);
  EXPECT_FALSE(nullptr == ep);
  EXPECT_TRUE(ep != nullptr);
  EXPECT_TRUE(nullptr != ep);
  const cxx14::exception_ptr &ep_alias = ep;
  EXPECT_TRUE(ep == ep_alias);
  EXPECT_FALSE(ep != ep_alias);
  EXPECT_TRUE(ep != empty);
  EXPECT_TRUE(ep != cxx14::exception_ptr());
  ASSERT_NE(ep.CXX14_EXCEPTION_TYPE_CXA(), nullptr);
  EXPECT_TRUE(*ep.CXX14_EXCEPTION_TYPE_CXA() == typeid(std::runtime_error));

  cxx14::exception_ptr copied(ep);
  EXPECT_TRUE(copied == ep);
  cxx14::exception_ptr assigned;
  assigned = ep;
  EXPECT_TRUE(assigned == ep);
  EXPECT_TRUE(assigned != empty);

  cxx14::exception_ptr other = cxx14::make_exception_ptr(std::runtime_error("other"));
  EXPECT_FALSE(copied == other);
  copied.swap(other);
  EXPECT_TRUE(copied != other);
  EXPECT_TRUE(copied != ep);
  EXPECT_TRUE(other == ep);
  EXPECT_TRUE(copied != nullptr);
  EXPECT_TRUE(other != nullptr);

  using std::swap;
  cxx14::exception_ptr first = cxx14::make_exception_ptr(std::runtime_error("first"));
  cxx14::exception_ptr second = cxx14::make_exception_ptr(std::runtime_error("second"));
  const cxx14::exception_ptr first_origin = first;
  const cxx14::exception_ptr second_origin = second;
  swap(first, second);
  EXPECT_TRUE(first == second_origin);
  EXPECT_TRUE(second == first_origin);
  EXPECT_TRUE(first != second);
  std::string swapped_what;
  try
    {
      cxx14::rethrow_exception(first);
    }
  catch (const std::runtime_error &e)
    {
      swapped_what = e.what();
    }
  EXPECT_EQ("second", swapped_what);

  bool caught_throw = false;
  cxx14::exception_ptr caught_ep;
  try
    {
      throw std::runtime_error("boom");
    }
  catch (...)
    {
      caught_ep = cxx14::current_exception();
      caught_throw = true;
    }
  EXPECT_TRUE(caught_throw);
  EXPECT_TRUE(caught_ep != nullptr);
  std::string rethrown;
  try
    {
      cxx14::rethrow_exception(caught_ep);
    }
  catch (const std::runtime_error &e)
    {
      rethrown = e.what();
    }
  EXPECT_EQ("boom", rethrown);
  EXPECT_TRUE(caught_ep != nullptr);

  cxx14::nested_exception empty_nested;
  EXPECT_FALSE(static_cast<bool>(empty_nested.nested_ptr()));
  cxx14::nested_exception copied_nested(empty_nested);
  cxx14::nested_exception assigned_nested;
  assigned_nested = copied_nested;
  EXPECT_FALSE(static_cast<bool>(assigned_nested.nested_ptr()));

  bool caught_outer = false;
  try
    {
      try
        {
          throw std::runtime_error("inner");
        }
      catch (...)
        {
          cxx14::throw_with_nested(std::runtime_error("outer"));
        }
    }
  catch (const std::runtime_error &outer)
    {
      caught_outer = true;
      EXPECT_STREQ("outer", outer.what());
      const cxx14::nested_exception *nested =
          dynamic_cast<const cxx14::nested_exception *>(&outer);
      ASSERT_NE(nested, nullptr);
      EXPECT_TRUE(nested->nested_ptr() != nullptr);
      EXPECT_TRUE(nested->nested_ptr().CXX14_EXCEPTION_TYPE_CXA() != nullptr);
      EXPECT_TRUE(*nested->nested_ptr().CXX14_EXCEPTION_TYPE_CXA() ==
                  typeid(std::runtime_error));

      bool via_free = false;
      try
        {
          cxx14::rethrow_if_nested(outer);
        }
      catch (const std::runtime_error &inner)
        {
          via_free = true;
          EXPECT_STREQ("inner", inner.what());
        }
      EXPECT_TRUE(via_free);

      bool via_member = false;
      try
        {
          nested->rethrow_nested();
        }
      catch (const std::runtime_error &inner)
        {
          via_member = true;
          EXPECT_STREQ("inner", inner.what());
        }
      EXPECT_TRUE(via_member);
    }
  EXPECT_TRUE(caught_outer);
}

#undef CXX14_ERROR_SPEC_NOTHROW
#undef CXX14_ERROR_SPEC_MAY_THROW
#undef CXX14_ERROR_SPEC_TRAIT

TEST(ErrorExceptionSpecCxx14, AliasIdentityMatchesHostStd)
{
  static_assert(std::is_same<cxx14::exception, std::exception>::value,
                "cxx14::exception 应为 std::exception 别名");
  static_assert(std::is_same<cxx14::bad_exception, std::bad_exception>::value,
                "cxx14::bad_exception 应为 std::bad_exception 别名");
  static_assert(std::is_same<cxx14::type_info, std::type_info>::value,
                "cxx14::type_info 应为 std::type_info 别名");
  static_assert(std::is_same<cxx14::nothrow_t, std::nothrow_t>::value,
                "cxx14::nothrow_t 应为 std::nothrow_t 别名");
  static_assert(std::is_same<cxx14::new_handler, std::new_handler>::value,
                "cxx14::new_handler 应为 std::new_handler 别名");
  static_assert(std::is_same<cxx14::terminate_handler, std::terminate_handler>::value,
                "cxx14::terminate_handler 应为 std::terminate_handler 别名");
  static_assert(std::is_base_of<std::exception, cxx14::system_error>::value,
                "cxx14::system_error 应派生自 std::exception（经 runtime_error）");
  static_assert(std::is_base_of<std::runtime_error, cxx14::system_error>::value,
                "cxx14::system_error 应派生自 std::runtime_error");
  EXPECT_TRUE((std::is_same<cxx14::exception, std::exception>::value));
  EXPECT_TRUE((std::is_base_of<std::exception, cxx14::system_error>::value));
}
