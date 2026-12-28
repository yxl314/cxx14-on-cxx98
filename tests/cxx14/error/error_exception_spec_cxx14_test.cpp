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

