// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/error/error.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>
#include <string>

#include "unit/error/support_error_categories.hpp"

namespace
{

enum code_enum
{
  code_enum_a = 1
};

enum condition_enum
{
  condition_enum_b = 2
};

inline cxx14::error_code make_error_code(code_enum)
{
  return cxx14::error_code(1, cxx14::generic_category());
}

inline cxx14::error_condition make_error_condition(condition_enum)
{
  return cxx14::error_condition(2, cxx14::generic_category());
}

struct Payload
{
  int value;
  explicit Payload(int __v) : value(__v) {}
};

}

namespace cxx14
{

template <>
struct is_error_code_enum<code_enum> : public true_type
{
};

template <>
struct is_error_condition_enum<condition_enum> : public true_type
{
};

}

TEST(ErrorExplicitSafeBool, ErrorCodeConditionSafeBool)
{
  cxx14::error_code zero;
  cxx14::error_code code(EINVAL, cxx14_test_error::alternate_category());
  cxx14::error_condition zero_cond;
  cxx14::error_condition cond(EAGAIN,
                              cxx14_test_error::other_category());

  EXPECT_FALSE(static_cast<bool>(zero));
  EXPECT_TRUE(static_cast<bool>(code));
  EXPECT_FALSE(static_cast<bool>(zero_cond));
  EXPECT_TRUE(static_cast<bool>(cond));

  if (zero)
    FAIL() << "0 值 error_code 的 if 判空应为假";
  if (!code)
    FAIL() << "非 0 值 error_code 的 !x 应为假";

  bool b_zero = zero;
  bool b_code = code;
  EXPECT_FALSE(b_zero);
  EXPECT_TRUE(b_code);

  const bool flag = true;
  EXPECT_EQ(0, zero ? 1 : 0);
  EXPECT_EQ(1, code ? 1 : 0);
  EXPECT_FALSE(zero && flag);
  EXPECT_TRUE(code && flag);

  EXPECT_TRUE((cxx14::is_convertible<cxx14::error_code, bool>::value));
  EXPECT_FALSE((cxx14::is_convertible<cxx14::error_code, int>::value));
  EXPECT_FALSE((cxx14::is_convertible<cxx14::error_code, void *>::value));
  EXPECT_TRUE((cxx14::is_convertible<cxx14::error_condition, bool>::value));
  EXPECT_FALSE((cxx14::is_convertible<cxx14::error_condition, int>::value));

  EXPECT_TRUE(zero == 0);
  EXPECT_TRUE(0 == zero);
  EXPECT_FALSE(zero != 0);
  EXPECT_FALSE(code == 0);
  EXPECT_TRUE(code != 0);
  EXPECT_TRUE(zero == NULL);
  EXPECT_TRUE(zero_cond == 0);
  EXPECT_FALSE(cond == 0);
}

TEST(ErrorExplicitSafeBool, ExceptionPtrSafeBoolAndNullComparisons)
{
  cxx14::exception_ptr empty;
  cxx14::exception_ptr full = cxx14::make_exception_ptr(5);

  EXPECT_FALSE(static_cast<bool>(empty));
  EXPECT_TRUE(static_cast<bool>(full));
  EXPECT_TRUE(!empty);
  EXPECT_FALSE(!full);

  bool b_empty = empty;
  bool b_full = full;
  EXPECT_FALSE(b_empty);
  EXPECT_TRUE(b_full);

  EXPECT_TRUE((cxx14::is_convertible<cxx14::exception_ptr, bool>::value));
  EXPECT_FALSE((cxx14::is_convertible<cxx14::exception_ptr, int>::value));
  EXPECT_FALSE((cxx14::is_convertible<cxx14::exception_ptr, void *>::value));

  EXPECT_TRUE(empty == 0);
  EXPECT_TRUE(0 == empty);
  EXPECT_FALSE(empty != 0);
  EXPECT_FALSE(0 != empty);
  EXPECT_TRUE(empty == NULL);
  EXPECT_TRUE(NULL == empty);
  EXPECT_FALSE(full == 0);
  EXPECT_TRUE(full != 0);
  EXPECT_FALSE(full == NULL);
  EXPECT_TRUE(empty == (void *)0);
  EXPECT_TRUE((void *)0 == empty);

  int object = 0;
  EXPECT_FALSE(empty == &object);
  EXPECT_FALSE(&object == empty);
  EXPECT_FALSE(full == &object);
  EXPECT_TRUE(full != &object);

  cxx14::exception_ptr copy(full);
  EXPECT_TRUE(copy == full);
  cxx14::exception_ptr assigned;
  assigned = full;
  EXPECT_TRUE(assigned == full);
}

TEST(ErrorExplicitSafeBool, ExceptionPtrConversionBoundaries)
{
  EXPECT_FALSE((cxx14::is_convertible<int, cxx14::exception_ptr>::value));
  EXPECT_FALSE((cxx14::is_convertible<bool, cxx14::exception_ptr>::value));
  EXPECT_FALSE((cxx14::is_convertible<void *, cxx14::exception_ptr>::value));
  EXPECT_FALSE((cxx14::is_constructible<cxx14::exception_ptr, void *>::value));
  EXPECT_FALSE((cxx14::is_constructible<cxx14::exception_ptr, int>::value));

  cxx14::exception_ptr from_zero(0);
  cxx14::exception_ptr from_zero_copy = 0;
  cxx14::exception_ptr from_null = NULL;
  EXPECT_FALSE(from_zero);
  EXPECT_FALSE(from_zero_copy);
  EXPECT_FALSE(from_null);
  EXPECT_TRUE(from_zero == from_zero_copy);
  EXPECT_TRUE(from_zero == from_null);

  cxx14::exception_ptr assigned;
  assigned = 0;
  EXPECT_FALSE(assigned);
  assigned = NULL;
  EXPECT_FALSE(assigned);
}

TEST(ErrorExplicitSafeBool, ConversionMatrix)
{
  EXPECT_TRUE((cxx14::is_convertible<cxx14::errc,
                                     cxx14::error_condition>::value));
  EXPECT_FALSE((cxx14::is_convertible<cxx14::errc,
                                      cxx14::error_code>::value));
  EXPECT_FALSE((cxx14::is_convertible<cxx14::error_code,
                                      cxx14::error_condition>::value));
  EXPECT_FALSE((cxx14::is_convertible<cxx14::error_condition,
                                      cxx14::error_code>::value));
  EXPECT_TRUE((cxx14::is_convertible<cxx14::error_code,
                                     cxx14::system_error>::value));
  EXPECT_FALSE((cxx14::is_convertible<int, cxx14::error_code>::value));
  EXPECT_FALSE((cxx14::is_convertible<int, cxx14::system_error>::value));
  EXPECT_FALSE((cxx14::is_convertible<const char *,
                                      cxx14::system_error>::value));

  cxx14::error_condition cond = cxx14::errc::bad_file_descriptor;
  EXPECT_EQ(static_cast<int>(cxx14::errc::bad_file_descriptor), cond.value());
  EXPECT_TRUE(cond.category() == cxx14::generic_category());
  cxx14::error_condition assigned_cond;
  assigned_cond = cxx14::errc::invalid_argument;
  EXPECT_EQ(static_cast<int>(cxx14::errc::invalid_argument),
            assigned_cond.value());

  cxx14::error_code code = code_enum_a;
  EXPECT_EQ(1, code.value());
  cxx14::error_code assigned_code;
  assigned_code = code_enum_a;
  EXPECT_EQ(1, assigned_code.value());
  cxx14::error_condition custom_cond = condition_enum_b;
  EXPECT_EQ(2, custom_cond.value());
  cxx14::error_condition assigned_custom_cond;
  assigned_custom_cond = condition_enum_b;
  EXPECT_EQ(2, assigned_custom_cond.value());

  cxx14::system_error se = code;
  EXPECT_EQ(1, se.code().value());
  cxx14::system_error se_assigned;
  se_assigned = code;
  EXPECT_EQ(1, se_assigned.code().value());
}

TEST(ErrorExplicitSafeBool, NestedExceptionConversions)
{
  EXPECT_FALSE((cxx14::is_convertible<Payload,
                                      cxx14::_Nested_exception<Payload> >::value));
  EXPECT_TRUE((cxx14::is_convertible<cxx14::nested_exception,
                                     cxx14::nested_exception>::value));
  EXPECT_TRUE((cxx14::is_constructible<
               cxx14::nested_exception,
               const cxx14::nested_exception &>::value));
  EXPECT_FALSE((cxx14::is_convertible<cxx14::nested_exception, bool>::value));

  Payload payload(4);
  cxx14::_Nested_exception<Payload> wrapper(payload);
  const Payload *inner = dynamic_cast<const Payload *>(&wrapper);
  ASSERT_TRUE(inner != 0);
  EXPECT_EQ(4, inner->value);
  EXPECT_FALSE(wrapper.nested_ptr());

  cxx14::nested_exception empty;
  cxx14::nested_exception copied(empty);
  EXPECT_TRUE(copied.nested_ptr() == empty.nested_ptr());
}

TEST(ErrorExplicitSafeBool, ErrcScopedEnumBoundary)
{
  EXPECT_FALSE((cxx14::is_enum<cxx14::errc>::value));
  EXPECT_TRUE((cxx14::is_class<cxx14::errc>::value));
  EXPECT_TRUE((cxx14::is_trivially_copyable<cxx14::errc>::value));

  EXPECT_FALSE((cxx14::is_error_code_enum<cxx14::errc>::value));
  EXPECT_TRUE((cxx14::is_error_condition_enum<cxx14::errc>::value));
  EXPECT_FALSE((cxx14::is_error_condition_enum<const cxx14::errc>::value));
  EXPECT_FALSE((cxx14::is_error_condition_enum<int>::value));
  EXPECT_TRUE((cxx14::is_error_code_enum<code_enum>::value));
  EXPECT_TRUE((cxx14::is_error_condition_enum<condition_enum>::value));

  int raw = cxx14::errc::bad_file_descriptor;
  EXPECT_EQ(static_cast<int>(cxx14::errc::bad_file_descriptor), raw);
  EXPECT_TRUE(cxx14::errc::bad_file_descriptor ==
              cxx14::errc::bad_file_descriptor);
}

TEST(ErrorExplicitSafeBool, ExceptionPtrMoveCarrierAndTraits)
{
  EXPECT_TRUE((cxx14::is_move_constructible<cxx14::exception_ptr>::value));
  EXPECT_TRUE((cxx14::is_move_assignable<cxx14::exception_ptr>::value));
  EXPECT_TRUE((cxx14::is_copy_constructible<cxx14::exception_ptr>::value));
  EXPECT_TRUE((cxx14::is_copy_assignable<cxx14::exception_ptr>::value));

  cxx14::exception_ptr source = cxx14::make_exception_ptr(7);
  cxx14::exception_ptr moved = cxx14::move(source);
  EXPECT_FALSE(source);
  EXPECT_TRUE(moved);
  bool caught = false;
  try
    {
      cxx14::rethrow_exception(moved);
    }
  catch (int value)
    {
      caught = (value == 7);
    }
  catch (...)
    {
    }
  EXPECT_TRUE(caught);

  cxx14::exception_ptr assigned_source = cxx14::make_exception_ptr(9);
  cxx14::exception_ptr target;
  target = cxx14::move(assigned_source);
  EXPECT_FALSE(assigned_source);
  EXPECT_TRUE(target);

  cxx14::exception_ptr &self = target;
  target = cxx14::move(self);
  EXPECT_TRUE(target);

  EXPECT_TRUE((cxx14::is_copy_constructible<cxx14::error_code>::value));
  EXPECT_TRUE((cxx14::is_copy_constructible<cxx14::error_condition>::value));
  EXPECT_TRUE((cxx14::is_copy_constructible<cxx14::system_error>::value));
  EXPECT_TRUE((cxx14::is_copy_constructible<cxx14::nested_exception>::value));
  EXPECT_TRUE((cxx14::is_trivially_copyable<cxx14::error_code>::value));
  EXPECT_TRUE((cxx14::is_trivially_copyable<cxx14::error_condition>::value));
}
