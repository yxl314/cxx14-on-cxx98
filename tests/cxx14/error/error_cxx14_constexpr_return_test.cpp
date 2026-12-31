// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/error/error.hpp>

#include <gtest/gtest.h>

#include <cerrno>
#include <exception>
#include <ostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <system_error>
#include <type_traits>
#include <typeinfo>
#include <utility>

namespace
{

namespace cxx14_std_mode_selfcheck
{
constexpr decltype(auto) selfcheck_ref(int &value)
{
  return (value);
}
constexpr bool selfcheck()
{
  int local = 0;
  return &selfcheck_ref(local) == &local;
}
}

}

namespace error_test_enums
{

enum cxx14_code
{
  cxx14_code_value = 42
};

enum cxx14_cond
{
  cxx14_cond_value = 43
};

}

namespace cxx14
{

template <>
struct is_error_code_enum<error_test_enums::cxx14_code> : public true_type
{
};

template <>
struct is_error_condition_enum<error_test_enums::cxx14_cond> : public true_type
{
};

}

namespace error_test_enums
{

inline cxx14::error_code make_error_code(cxx14_code __e) noexcept
{
  return cxx14::error_code(static_cast<int>(__e), cxx14::generic_category());
}

inline cxx14::error_condition make_error_condition(cxx14_cond __e) noexcept
{
  return cxx14::error_condition(static_cast<int>(__e), cxx14::generic_category());
}

}

namespace
{

struct cxx14_constexpr_category : cxx14::error_category
{
  cxx14_constexpr_category() noexcept : cxx14::error_category() {}

  const char *name() const noexcept override { return "cxx14-constexpr-cat"; }

  ::std::string message(int __v) const override
  {
    return ::std::string("cxx14-constexpr-cat:") + ::std::to_string(__v);
  }
};

struct std_constexpr_category : ::std::error_category
{
  constexpr std_constexpr_category() noexcept : ::std::error_category() {}

  const char *name() const noexcept override { return "std-constexpr-cat"; }

  ::std::string message(int __v) const override
  {
    return ::std::string("std-constexpr-cat:") + ::std::to_string(__v);
  }
};

auto trailing_category_name(const cxx14::error_category &__cat) -> decltype(__cat.name())
{
  return __cat.name();
}

auto trailing_code_value(const cxx14::error_code &__ec) -> decltype(__ec.value())
{
  return __ec.value();
}

auto trailing_code_category(const cxx14::error_code &__ec) -> decltype(__ec.category())
{
  return __ec.category();
}

auto trailing_code_message(const cxx14::error_code &__ec) -> decltype(__ec.message())
{
  return __ec.message();
}

auto trailing_code_default_condition(const cxx14::error_code &__ec)
  -> decltype(__ec.default_error_condition())
{
  return __ec.default_error_condition();
}

auto trailing_condition_value(const cxx14::error_condition &__ec) -> decltype(__ec.value())
{
  return __ec.value();
}

auto trailing_system_error_code(const cxx14::system_error &__se) -> decltype(__se.code())
{
  return __se.code();
}

auto trailing_system_error_what(const cxx14::system_error &__se) -> decltype(__se.what())
{
  return __se.what();
}

auto trailing_exception_ptr_empty(const cxx14::exception_ptr &__ep) -> decltype(!__ep)
{
  return !__ep;
}

auto trailing_exception_ptr_type(const cxx14::exception_ptr &__ep)
  -> decltype(__ep.CXX14_EXCEPTION_TYPE_CXA())
{
  return __ep.CXX14_EXCEPTION_TYPE_CXA();
}

auto trailing_nested_ptr(const cxx14::nested_exception &__ne) -> decltype(__ne.nested_ptr())
{
  return __ne.nested_ptr();
}

auto trailing_current_exception() -> decltype(cxx14::current_exception())
{
  return cxx14::current_exception();
}

auto trailing_make_exception_ptr(int __v) -> decltype(cxx14::make_exception_ptr(__v))
{
  return cxx14::make_exception_ptr(__v);
}

auto trailing_make_error_code(cxx14::errc::_enum __e) -> decltype(cxx14::make_error_code(__e))
{
  return cxx14::make_error_code(__e);
}

auto trailing_make_error_condition(cxx14::errc::_enum __e)
  -> decltype(cxx14::make_error_condition(__e))
{
  return cxx14::make_error_condition(__e);
}

decltype(auto) deduced_category_name(const cxx14::error_category &__cat)
{
  return (__cat.name());
}

decltype(auto) deduced_code_value(const cxx14::error_code &__ec)
{
  return (__ec.value());
}

decltype(auto) deduced_code_category(const cxx14::error_code &__ec)
{
  return (__ec.category());
}

decltype(auto) deduced_code_message(const cxx14::error_code &__ec)
{
  return (__ec.message());
}

decltype(auto) deduced_code_default_condition(const cxx14::error_code &__ec)
{
  return (__ec.default_error_condition());
}

decltype(auto) deduced_system_error_code(const cxx14::system_error &__se)
{
  return (__se.code());
}

decltype(auto) deduced_system_error_what(const cxx14::system_error &__se)
{
  return (__se.what());
}

decltype(auto) deduced_exception_ptr_empty(const cxx14::exception_ptr &__ep)
{
  return (!__ep);
}

decltype(auto) deduced_exception_ptr_type(const cxx14::exception_ptr &__ep)
{
  return (__ep.CXX14_EXCEPTION_TYPE_CXA());
}

decltype(auto) deduced_nested_ptr(const cxx14::nested_exception &__ne)
{
  return (__ne.nested_ptr());
}

decltype(auto) deduced_current_exception()
{
  return (cxx14::current_exception());
}

decltype(auto) deduced_make_exception_ptr(int __v)
{
  return (cxx14::make_exception_ptr(__v));
}

TEST(ErrorConstexprReturnCxx14, ConstexprCategoryParityWithStd)
{
  cxx14_constexpr_category cxx14_cat;
  std_constexpr_category std_cat;

  EXPECT_STREQ("cxx14-constexpr-cat", cxx14_cat.name());
  EXPECT_STREQ("std-constexpr-cat", std_cat.name());
  EXPECT_EQ("cxx14-constexpr-cat:7", cxx14_cat.message(7));
  EXPECT_EQ("std-constexpr-cat:7", std_cat.message(7));

  cxx14::error_condition cxx14_cond = cxx14_cat.default_error_condition(7);
  ::std::error_condition std_cond = std_cat.default_error_condition(7);
  EXPECT_EQ(7, cxx14_cond.value());
  EXPECT_EQ(7, std_cond.value());
  EXPECT_TRUE(cxx14_cond.category() == cxx14_cat);
  EXPECT_TRUE(std_cond.category() == std_cat);

  EXPECT_TRUE(cxx14_cat.equivalent(7, cxx14::error_condition(7, cxx14_cat)));
  EXPECT_FALSE(cxx14_cat.equivalent(7, cxx14::error_condition(8, cxx14_cat)));
  EXPECT_TRUE(std_cat.equivalent(7, ::std::error_condition(7, std_cat)));
  EXPECT_FALSE(std_cat.equivalent(7, ::std::error_condition(8, std_cat)));

  EXPECT_TRUE(cxx14_cat.equivalent(cxx14::error_code(7, cxx14_cat), 7));
  EXPECT_FALSE(cxx14_cat.equivalent(cxx14::error_code(7, cxx14::generic_category()), 7));
  EXPECT_FALSE(cxx14_cat.equivalent(cxx14::error_code(8, cxx14_cat), 7));
  EXPECT_TRUE(std_cat.equivalent(::std::error_code(7, std_cat), 7));
  EXPECT_FALSE(std_cat.equivalent(::std::error_code(7, ::std::generic_category()), 7));
  EXPECT_FALSE(std_cat.equivalent(::std::error_code(8, std_cat), 7));

  cxx14_constexpr_category cxx14_cat_other;
  std_constexpr_category std_cat_other;
  const cxx14::error_category &cxx14_cat_ref = cxx14_cat;
  const ::std::error_category &std_cat_ref = std_cat;
  EXPECT_TRUE(cxx14_cat_ref == cxx14_cat);
  EXPECT_FALSE(cxx14_cat_ref != cxx14_cat);
  EXPECT_FALSE(cxx14_cat == cxx14_cat_other);
  EXPECT_TRUE(cxx14_cat != cxx14_cat_other);
  EXPECT_FALSE(cxx14_cat == cxx14::generic_category());
  EXPECT_TRUE(cxx14_cat != cxx14::generic_category());
  EXPECT_FALSE(cxx14_cat_ref < cxx14_cat);
  EXPECT_NE(cxx14_cat < cxx14_cat_other, cxx14_cat_other < cxx14_cat);
  EXPECT_NE(cxx14_cat < cxx14::generic_category(), cxx14::generic_category() < cxx14_cat);
  EXPECT_TRUE(std_cat_ref == std_cat);
  EXPECT_FALSE(std_cat == std_cat_other);
  EXPECT_FALSE(std_cat == ::std::generic_category());
  EXPECT_FALSE(std_cat_ref < std_cat);
  EXPECT_NE(std_cat < std_cat_other, std_cat_other < std_cat);
  EXPECT_NE(std_cat < ::std::generic_category(), ::std::generic_category() < std_cat);

  const cxx14::error_category &cxx14_generic = cxx14::generic_category();
  const cxx14::error_category &cxx14_system = cxx14::system_category();
  const ::std::error_category &std_generic = ::std::generic_category();
  EXPECT_STREQ(std_generic.name(), cxx14_generic.name());
  EXPECT_STREQ(::std::system_category().name(), cxx14_system.name());
  EXPECT_EQ(&cxx14_generic, &cxx14::generic_category());
  EXPECT_EQ(&cxx14_system, &cxx14::system_category());
  EXPECT_FALSE(cxx14_generic == cxx14_system);
}

TEST(ErrorConstexprReturnCxx14, AutoDecltypeAutoAndTrailingReturnDeduction)
{
  cxx14_constexpr_category cxx14_cat;

  auto ec = cxx14::make_error_code(cxx14::errc::invalid_argument);
auto cond = cxx14::make_error_condition(cxx14::errc::invalid_argument);
auto &cat_ref = cxx14::generic_category();
const auto &cat_cref = cxx14_cat;
decltype(auto) ec_value = ec.value();
decltype(auto) ec_category = ec.category();
decltype(auto) ec_condition = ec.default_error_condition();
decltype(auto) ec_message = ec.message();
EXPECT_STREQ("cxx14-constexpr-cat", trailing_category_name(cxx14_cat));
  EXPECT_EQ(static_cast<int>(cxx14::errc::invalid_argument), trailing_code_value(ec));
  EXPECT_TRUE(&trailing_code_category(ec) == &cxx14::generic_category());
  EXPECT_EQ(ec.message(), trailing_code_message(ec));
  EXPECT_TRUE(trailing_code_default_condition(ec) ==
              cxx14::error_condition(EINVAL, cxx14::generic_category()));
  EXPECT_EQ(static_cast<int>(cxx14::errc::invalid_argument), trailing_condition_value(cond));
  EXPECT_EQ(static_cast<int>(cxx14::errc::invalid_argument),
            trailing_make_error_code(cxx14::errc::invalid_argument).value());
  EXPECT_EQ(static_cast<int>(cxx14::errc::invalid_argument),
            trailing_make_error_condition(cxx14::errc::invalid_argument).value());

  EXPECT_STREQ("cxx14-constexpr-cat", deduced_category_name(cxx14_cat));
  EXPECT_EQ(static_cast<int>(cxx14::errc::invalid_argument), deduced_code_value(ec));
  EXPECT_TRUE(&deduced_code_category(ec) == &cxx14::generic_category());
  EXPECT_EQ(ec.message(), deduced_code_message(ec));
  EXPECT_TRUE(deduced_code_default_condition(ec) ==
              cxx14::error_condition(EINVAL, cxx14::generic_category()));

  cxx14::system_error se(cxx14::make_error_code(cxx14::errc::invalid_argument), "ctx");
  auto &se_code = se.code();
auto se_what = se.what();
EXPECT_TRUE(&trailing_system_error_code(se) == &se.code());
  EXPECT_STREQ(se.what(), trailing_system_error_what(se));
  EXPECT_TRUE(&deduced_system_error_code(se) == &se.code());
  EXPECT_STREQ(se.what(), deduced_system_error_what(se));
  EXPECT_EQ(static_cast<int>(cxx14::errc::invalid_argument), se_code.value());

  cxx14::exception_ptr empty;
  auto ep_empty = trailing_exception_ptr_empty(empty);
EXPECT_TRUE(ep_empty);
  EXPECT_TRUE(trailing_exception_ptr_type(empty) == nullptr);
  EXPECT_TRUE(deduced_exception_ptr_empty(empty));
  EXPECT_TRUE(deduced_exception_ptr_type(empty) == nullptr);

  try {
    throw ::std::runtime_error("deduction");
  } catch (...) {
    cxx14::exception_ptr ep = cxx14::current_exception();
    auto ep_deduced = deduced_current_exception();
cxx14::exception_ptr ep_trailing = trailing_current_exception();
    EXPECT_FALSE(!ep_trailing);
    EXPECT_FALSE(trailing_exception_ptr_empty(ep));
    EXPECT_FALSE(deduced_exception_ptr_empty(ep));
    ASSERT_TRUE(trailing_exception_ptr_type(ep) != nullptr);
    EXPECT_TRUE(*trailing_exception_ptr_type(ep) == typeid(::std::runtime_error));
    ASSERT_TRUE(deduced_exception_ptr_type(ep) != nullptr);
    EXPECT_TRUE(*deduced_exception_ptr_type(ep) == typeid(::std::runtime_error));
    EXPECT_FALSE(!ep_deduced);
  }

  cxx14::exception_ptr made = deduced_make_exception_ptr(5);
  EXPECT_FALSE(!made);
  ASSERT_TRUE(made.CXX14_EXCEPTION_TYPE_CXA() != nullptr);
  EXPECT_TRUE(*made.CXX14_EXCEPTION_TYPE_CXA() == typeid(int));
  cxx14::exception_ptr made_trailing = trailing_make_exception_ptr(5);
  EXPECT_FALSE(!made_trailing);
  ASSERT_TRUE(made_trailing.CXX14_EXCEPTION_TYPE_CXA() != nullptr);
  EXPECT_TRUE(*made_trailing.CXX14_EXCEPTION_TYPE_CXA() == typeid(int));

  try {
    throw ::std::runtime_error("outer");
  } catch (...) {
    cxx14::nested_exception ne;
    auto np = trailing_nested_ptr(ne);
EXPECT_FALSE(!np);
    ASSERT_TRUE(np.CXX14_EXCEPTION_TYPE_CXA() != nullptr);
    EXPECT_TRUE(*np.CXX14_EXCEPTION_TYPE_CXA() == typeid(::std::runtime_error));
    EXPECT_FALSE(!deduced_nested_ptr(ne));
  }
}

TEST(ErrorConstexprReturnCxx14, ReturnTypeRuntimeParityWithStd)
{
  const cxx14::error_code cxx14_ec = cxx14::make_error_code(cxx14::errc::invalid_argument);
  const ::std::error_code std_ec = ::std::make_error_code(::std::errc::invalid_argument);
  EXPECT_EQ(EINVAL, cxx14_ec.value());
  EXPECT_EQ(std_ec.value(), cxx14_ec.value());
  EXPECT_STREQ(::std::generic_category().name(), cxx14_ec.category().name());
  EXPECT_FALSE(cxx14_ec.message().empty());

  const cxx14::error_condition cxx14_cond =
    cxx14::make_error_condition(cxx14::errc::invalid_argument);
  const ::std::error_condition std_cond =
    ::std::make_error_condition(::std::errc::invalid_argument);
  EXPECT_EQ(EINVAL, cxx14_cond.value());
  EXPECT_EQ(std_cond.value(), cxx14_cond.value());
  EXPECT_STREQ(::std::generic_category().name(), cxx14_cond.category().name());

  cxx14::error_code default_code;
  EXPECT_EQ(0, default_code.value());
  EXPECT_TRUE(default_code.category() == cxx14::system_category());
  default_code = cxx14::make_error_code(cxx14::errc::operation_not_permitted);
  EXPECT_EQ(EPERM, default_code.value());
  default_code.clear();
  EXPECT_EQ(0, default_code.value());
  EXPECT_TRUE(default_code.category() == cxx14::system_category());
  cxx14::error_condition default_cond;
  EXPECT_EQ(0, default_cond.value());
  EXPECT_TRUE(default_cond.category() == cxx14::generic_category());
  default_cond.assign(ENOENT, cxx14::system_category());
  EXPECT_EQ(ENOENT, default_cond.value());
  default_cond.clear();
  EXPECT_EQ(0, default_cond.value());
  EXPECT_TRUE(default_cond.category() == cxx14::generic_category());

  EXPECT_TRUE(cxx14_ec.default_error_condition() ==
              cxx14::error_condition(EINVAL, cxx14::generic_category()));
  EXPECT_TRUE(cxx14::system_category().default_error_condition(ENOENT) ==
              cxx14::error_condition(ENOENT, cxx14::generic_category()));

  EXPECT_TRUE(cxx14_ec == cxx14::error_code(EINVAL, cxx14::generic_category()));
  EXPECT_TRUE(cxx14_ec == cxx14_cond);
  EXPECT_TRUE(cxx14_cond == cxx14_ec);
  EXPECT_TRUE(cxx14_cond == cxx14::error_condition(EINVAL, cxx14::generic_category()));
  EXPECT_FALSE(cxx14_ec != cxx14_cond);
  EXPECT_TRUE(cxx14_ec != cxx14::error_code(EINVAL + 1, cxx14::generic_category()));
  EXPECT_TRUE(cxx14_ec < cxx14::error_code(EINVAL + 1, cxx14::generic_category()));
  EXPECT_FALSE(cxx14::error_code(EINVAL + 1, cxx14::generic_category()) < cxx14_ec);
  EXPECT_TRUE(std_ec == std_cond);
  EXPECT_TRUE(std_ec < ::std::error_code(EINVAL + 1, ::std::generic_category()));
  EXPECT_EQ(std_ec < ::std::error_code(EINVAL + 1, ::std::generic_category()),
            cxx14_ec < cxx14::error_code(EINVAL + 1, cxx14::generic_category()));

  ::std::ostringstream cxx14_out;
  cxx14_out << cxx14_ec;
  ::std::ostringstream std_out;
  std_out << std_ec;
  EXPECT_EQ(std_out.str(), cxx14_out.str());
  EXPECT_EQ("generic:" + ::std::to_string(EINVAL), cxx14_out.str());

  cxx14::error_code user_code = error_test_enums::cxx14_code_value;
  EXPECT_EQ(42, user_code.value());
  EXPECT_TRUE(user_code.category() == cxx14::generic_category());
  cxx14::error_code assigned_code;
  cxx14::error_code &assign_result = (assigned_code = error_test_enums::cxx14_code_value);
  EXPECT_TRUE(&assign_result == &assigned_code);
  EXPECT_EQ(42, assigned_code.value());
  cxx14::error_condition user_cond = error_test_enums::cxx14_cond_value;
  EXPECT_EQ(43, user_cond.value());
  EXPECT_TRUE(user_cond.category() == cxx14::generic_category());
  cxx14::error_condition assigned_cond;
  cxx14::error_condition &cond_assign_result =
    (assigned_cond = error_test_enums::cxx14_cond_value);
  EXPECT_TRUE(&cond_assign_result == &assigned_cond);
  EXPECT_EQ(43, assigned_cond.value());

  cxx14::system_error se(cxx14::make_error_code(cxx14::errc::invalid_argument), "ctx");
  EXPECT_TRUE(&se.code() == &se.code());
  EXPECT_EQ(EINVAL, se.code().value());
  EXPECT_TRUE(se.code().category() == cxx14::generic_category());
  const ::std::string what_text = se.what();
  EXPECT_EQ(0u, what_text.find("ctx"));
  EXPECT_NE(::std::string::npos, what_text.find(cxx14_ec.message()));
  EXPECT_EQ("ctx: " + cxx14_ec.message(), what_text);
  try {
    throw se;
  } catch (const ::std::runtime_error &__caught) {
    EXPECT_EQ(what_text, ::std::string(__caught.what()));
  }
}

TEST(ErrorConstexprReturnCxx14, ThrowHelperAndExceptionReturnBehavior)
{
  cxx14::exception_ptr ep;
  try {
    throw ::std::runtime_error("rethrow-me");
  } catch (...) {
    ep = cxx14::current_exception();
  }
  ASSERT_TRUE(ep.CXX14_EXCEPTION_TYPE_CXA() != nullptr);
  EXPECT_TRUE(*ep.CXX14_EXCEPTION_TYPE_CXA() == typeid(::std::runtime_error));
  bool rethrown = false;
  try {
    cxx14::rethrow_exception(ep);
  } catch (const ::std::runtime_error &__caught) {
    rethrown = true;
    EXPECT_STREQ("rethrow-me", __caught.what());
  }
  EXPECT_TRUE(rethrown);

  cxx14::exception_ptr made = cxx14::make_exception_ptr(::std::logic_error("made"));
  ASSERT_TRUE(made.CXX14_EXCEPTION_TYPE_CXA() != nullptr);
  EXPECT_TRUE(*made.CXX14_EXCEPTION_TYPE_CXA() == typeid(::std::logic_error));
  bool made_caught = false;
  try {
    cxx14::rethrow_exception(made);
  } catch (const ::std::logic_error &__caught) {
    made_caught = true;
    EXPECT_STREQ("made", __caught.what());
  }
  EXPECT_TRUE(made_caught);

  try {
    throw ::std::runtime_error("nested-outer");
  } catch (...) {
    cxx14::nested_exception ne;
    cxx14::exception_ptr nested = ne.nested_ptr();
    EXPECT_FALSE(!nested);
    ASSERT_TRUE(nested.CXX14_EXCEPTION_TYPE_CXA() != nullptr);
    EXPECT_TRUE(*nested.CXX14_EXCEPTION_TYPE_CXA() == typeid(::std::runtime_error));
    bool nested_rethrown = false;
    try {
      ne.rethrow_nested();
    } catch (const ::std::runtime_error &__caught) {
      nested_rethrown = true;
      EXPECT_STREQ("nested-outer", __caught.what());
    }
    EXPECT_TRUE(nested_rethrown);
  }

  bool inner_rethrown = false;
  bool outer_is_nested = false;
  try {
    try {
      throw ::std::runtime_error("inner");
    } catch (...) {
      cxx14::throw_with_nested(::std::logic_error("outer"));
    }
  } catch (const ::std::logic_error &__outer) {
    outer_is_nested = (dynamic_cast<const cxx14::nested_exception *>(&__outer) != nullptr);
    try {
      cxx14::rethrow_if_nested(__outer);
    } catch (const ::std::runtime_error &__inner) {
      inner_rethrown = true;
      EXPECT_STREQ("inner", __inner.what());
    }
  }
  EXPECT_TRUE(outer_is_nested);
  EXPECT_TRUE(inner_rethrown);

  bool caught = false;
  try {
    cxx14::__throw_system_error(EINVAL);
  } catch (const cxx14::system_error &__se) {
    caught = true;
    EXPECT_EQ(EINVAL, __se.code().value());
    EXPECT_TRUE(__se.code().category() == cxx14::system_category());
  }
  EXPECT_TRUE(caught);

  caught = false;
  try {
    cxx14::__throw_runtime_error("helper-runtime");
  } catch (const ::std::runtime_error &__e) {
    caught = true;
    EXPECT_STREQ("helper-runtime", __e.what());
  }
  EXPECT_TRUE(caught);

  caught = false;
  try {
    cxx14::__throw_invalid_argument("helper-invalid");
  } catch (const ::std::invalid_argument &__e) {
    caught = true;
    EXPECT_STREQ("helper-invalid", __e.what());
  }
  EXPECT_TRUE(caught);

  caught = false;
  try {
    cxx14::__throw_out_of_range("helper-out-of-range");
  } catch (const ::std::out_of_range &__e) {
    caught = true;
    EXPECT_STREQ("helper-out-of-range", __e.what());
  }
  EXPECT_TRUE(caught);

  caught = false;
  try {
    cxx14::__throw_logic_error("helper-logic");
  } catch (const ::std::logic_error &__e) {
    caught = true;
    EXPECT_STREQ("helper-logic", __e.what());
  }
  EXPECT_TRUE(caught);
}

}
