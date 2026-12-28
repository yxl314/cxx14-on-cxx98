// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/error/error.hpp>

#include <algorithm>
#include <cstddef>
#include <string>
#include <utility>

namespace cxx14_test_user_enum
{

enum class probe_errc
{
  fail = 35
};

inline cxx14::error_code
make_error_code(probe_errc __e) noexcept
{ return cxx14::error_code(static_cast<int>(__e), cxx14::generic_category()); }

}

namespace cxx14
{

template <>
struct is_error_code_enum<cxx14_test_user_enum::probe_errc>
  : public true_type
{ };

}

namespace cxx14_test_error_cxx14_link
{

const cxx14::error_category *tu2_generic_category();
const cxx14::error_category *tu2_system_category();

typedef const char *(cxx14::error_category::*category_name_fn)() const;
typedef ::std::string (cxx14::error_category::*category_message_fn)(int) const;

category_name_fn tu2_category_name_fn();
category_message_fn tu2_category_message_fn();

typedef int (cxx14::error_code::*error_code_value_fn)() const;
typedef const cxx14::error_category &
  (cxx14::error_code::*error_code_category_fn)() const;

error_code_value_fn tu2_error_code_value_fn();
error_code_category_fn tu2_error_code_category_fn();

bool tu2_errc_code_trait();
bool tu2_errc_condition_trait();
bool tu2_errc_struct_condition_trait();
const bool *tu2_errc_code_trait_addr();
const bool *tu2_errc_condition_trait_addr();

cxx14::error_code tu2_default_error_code();
cxx14::error_condition tu2_default_error_condition();
cxx14::error_code tu2_make_error_code(cxx14::errc::_enum __e);
cxx14::error_condition tu2_make_error_condition(cxx14::errc::_enum __e);
cxx14::error_condition tu2_condition_from_errc(cxx14::errc::_enum __e);
cxx14::system_error tu2_system_error_from_int(int __v);

bool tu2_user_enum_trait();
cxx14::error_code tu2_user_enum_code();
cxx14::error_code tu2_user_enum_make_code();

cxx14::exception_ptr tu2_make_exception_ptr(int __v);
void tu2_rethrow_exception_ptr(cxx14::exception_ptr __p);
void tu2_swap_exception_ptr(cxx14::exception_ptr &__a, cxx14::exception_ptr &__b);
bool tu2_exception_ptr_equal(const cxx14::exception_ptr &__a,
			     const cxx14::exception_ptr &__b);
bool tu2_exception_ptr_has_value(const cxx14::exception_ptr &__a);

int tu2_nested_flow();
void tu2_throw_runtime_error(const char *__what);

const cxx14::error_category *tu2_generic_category()
{ return &cxx14::generic_category(); }

const cxx14::error_category *tu2_system_category()
{ return &cxx14::system_category(); }

category_name_fn tu2_category_name_fn()
{ return &cxx14::error_category::name; }

category_message_fn tu2_category_message_fn()
{ return &cxx14::error_category::message; }

error_code_value_fn tu2_error_code_value_fn()
{ return &cxx14::error_code::value; }

error_code_category_fn tu2_error_code_category_fn()
{ return &cxx14::error_code::category; }

bool tu2_errc_code_trait()
{ return cxx14::is_error_code_enum<cxx14::errc::_enum>::value; }

bool tu2_errc_condition_trait()
{ return cxx14::is_error_condition_enum<cxx14::errc::_enum>::value; }

bool tu2_errc_struct_condition_trait()
{ return cxx14::is_error_condition_enum<cxx14::errc>::value; }

const bool *tu2_errc_code_trait_addr()
{ return &cxx14::is_error_code_enum<cxx14::errc::_enum>::value; }

const bool *tu2_errc_condition_trait_addr()
{ return &cxx14::is_error_condition_enum<cxx14::errc::_enum>::value; }

cxx14::error_code tu2_default_error_code()
{ return cxx14::error_code(); }

cxx14::error_condition tu2_default_error_condition()
{ return cxx14::error_condition(); }

cxx14::error_code tu2_make_error_code(cxx14::errc::_enum __e)
{ return cxx14::make_error_code(__e); }

cxx14::error_condition tu2_make_error_condition(cxx14::errc::_enum __e)
{ return cxx14::make_error_condition(__e); }

cxx14::error_condition tu2_condition_from_errc(cxx14::errc::_enum __e)
{ return cxx14::error_condition(__e); }

cxx14::system_error tu2_system_error_from_int(int __v)
{ return cxx14::system_error(__v, cxx14::generic_category()); }

bool tu2_user_enum_trait()
{ return cxx14::is_error_code_enum<cxx14_test_user_enum::probe_errc>::value; }

cxx14::error_code tu2_user_enum_code()
{
  return cxx14::error_code(cxx14_test_user_enum::probe_errc::fail);
}

cxx14::error_code tu2_user_enum_make_code()
{
  return cxx14_test_user_enum::make_error_code(
    cxx14_test_user_enum::probe_errc::fail);
}

cxx14::exception_ptr tu2_make_exception_ptr(int __v)
{
  return cxx14::make_exception_ptr(
    cxx14::system_error(__v, cxx14::generic_category(), "tu2-ptr"));
}

void tu2_rethrow_exception_ptr(cxx14::exception_ptr __p)
{ cxx14::rethrow_exception(__p); }

void tu2_swap_exception_ptr(cxx14::exception_ptr &__a, cxx14::exception_ptr &__b)
{
  swap(__a, __b);
}

bool tu2_exception_ptr_equal(const cxx14::exception_ptr &__a,
			     const cxx14::exception_ptr &__b)
{ return __a == __b; }

bool tu2_exception_ptr_has_value(const cxx14::exception_ptr &__a)
{ return static_cast<bool>(__a); }

int tu2_nested_flow()
{
  try
    {
      try
	{
	  throw cxx14::system_error(7, cxx14::generic_category(), "inner");
	}
      catch (...)
	{
	  cxx14::throw_with_nested(
	    cxx14::system_error(9, cxx14::generic_category(), "outer"));
	}
    }
  catch (const cxx14::system_error &__outer)
    {
      try
	{
	  cxx14::rethrow_if_nested(__outer);
	  return -1;
	}
      catch (const cxx14::system_error &__inner)
	{
	  return static_cast<int>(__outer.code().value() * 10
				  + __inner.code().value());
	}
    }
  return -2;
}

void tu2_throw_runtime_error(const char *__what)
{ throw cxx14::runtime_error(__what); }

}
