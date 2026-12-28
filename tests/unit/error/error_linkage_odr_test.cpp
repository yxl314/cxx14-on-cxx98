// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/error/error.hpp>

#include <cerrno>
#include <cstring>
#include <exception>
#include <new>
#include <stdexcept>
#include <string>
#include <typeinfo>

namespace cxx14_test_error_link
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

cxx14::exception_ptr tu2_make_exception_ptr(int __v);
void tu2_rethrow_exception_ptr(cxx14::exception_ptr __p);
void tu2_swap_exception_ptr(cxx14::exception_ptr &__a,
			    cxx14::exception_ptr &__b);
bool tu2_exception_ptr_equal(const cxx14::exception_ptr &__a,
			     const cxx14::exception_ptr &__b);
bool tu2_exception_ptr_has_value(const cxx14::exception_ptr &__a);

int tu2_nested_flow();
void tu2_throw_runtime_error(const char *__what);

}

namespace
{

template <typename _A, typename _B>
struct same_type
{
  enum { value = false };
};

template <typename _T>
struct same_type<_T, _T>
{
  enum { value = true };
};

::std::string
as_string(const char *__p)
{ return __p != 0 ? ::std::string(__p) : ::std::string("<null>"); }

}

TEST(ErrorLinkageOdr, InlineFunctionsAndSingletonsAreOneEntityAcrossTUs)
{
  using namespace cxx14_test_error_link;

  EXPECT_EQ(&cxx14::generic_category(), tu2_generic_category());
  EXPECT_EQ(&cxx14::system_category(), tu2_system_category());
  EXPECT_NE(&cxx14::generic_category(), &cxx14::system_category());

  EXPECT_TRUE(tu2_category_name_fn() == &cxx14::error_category::name);
  EXPECT_TRUE(tu2_category_message_fn() == &cxx14::error_category::message);
  EXPECT_TRUE(tu2_error_code_value_fn() == &cxx14::error_code::value);
  EXPECT_TRUE(tu2_error_code_category_fn() == &cxx14::error_code::category);

  EXPECT_FALSE(tu2_errc_code_trait());
  EXPECT_TRUE(tu2_errc_condition_trait());
  EXPECT_TRUE(tu2_errc_struct_condition_trait());
  EXPECT_FALSE(cxx14::is_error_code_enum<cxx14::errc>::value);
  EXPECT_FALSE(cxx14::is_error_code_enum<cxx14::errc::_enum>::value);
  EXPECT_TRUE(cxx14::is_error_condition_enum<cxx14::errc>::value);
  EXPECT_TRUE(cxx14::is_error_condition_enum<cxx14::errc::_enum>::value);

  EXPECT_EQ(&cxx14::is_error_code_enum<cxx14::errc::_enum>::value,
	    tu2_errc_code_trait_addr());
  EXPECT_EQ(&cxx14::is_error_condition_enum<cxx14::errc::_enum>::value,
	    tu2_errc_condition_trait_addr());
  EXPECT_EQ(&cxx14::is_error_condition_enum<cxx14::errc>::value,
	    tu2_errc_condition_trait_addr());
}

TEST(ErrorLinkageOdr, DefaultArgumentsAndMakeHelpersFollowGcc64)
{
  using namespace cxx14_test_error_link;

  const cxx14::error_code def_code = tu2_default_error_code();
  EXPECT_EQ(0, def_code.value());
  EXPECT_EQ(&cxx14::system_category(), &def_code.category());

  const cxx14::error_condition def_cond = tu2_default_error_condition();
  EXPECT_EQ(0, def_cond.value());
  EXPECT_EQ(&cxx14::generic_category(), &def_cond.category());

  EXPECT_EQ(0, cxx14::error_code().value());
  EXPECT_EQ(&cxx14::system_category(), &cxx14::error_code().category());
  EXPECT_EQ(0, cxx14::error_condition().value());
  EXPECT_EQ(&cxx14::generic_category(), &cxx14::error_condition().category());

  const cxx14::error_code code_a = tu2_make_error_code(cxx14::errc::invalid_argument);
  EXPECT_EQ(static_cast<int>(cxx14::errc::invalid_argument), code_a.value());
  EXPECT_EQ(&cxx14::generic_category(), &code_a.category());
  EXPECT_TRUE(code_a == cxx14::error_code(code_a.value(), cxx14::generic_category()));

  const cxx14::error_condition cond_a =
    tu2_make_error_condition(cxx14::errc::invalid_argument);
  EXPECT_EQ(static_cast<int>(cxx14::errc::invalid_argument), cond_a.value());
  EXPECT_EQ(&cxx14::generic_category(), &cond_a.category());

  const cxx14::error_condition cond_b =
    tu2_condition_from_errc(cxx14::errc::invalid_argument);
  EXPECT_EQ(cond_a.value(), cond_b.value());
  EXPECT_EQ(&cond_a.category(), &cond_b.category());
  EXPECT_TRUE(cond_a == cond_b);

  const cxx14::system_error se_default;
  EXPECT_EQ(0, se_default.code().value());
  EXPECT_EQ(&cxx14::system_category(), &se_default.code().category());
  EXPECT_EQ(cxx14::error_code().message(), as_string(se_default.what()));

  const cxx14::system_error se_int = tu2_system_error_from_int(22);
  EXPECT_EQ(22, se_int.code().value());
  EXPECT_EQ(&cxx14::generic_category(), &se_int.code().category());
  EXPECT_EQ(cxx14::error_code(22, cxx14::generic_category()).message(),
	    as_string(se_int.what()));

  const cxx14::error_code ec22(22, cxx14::generic_category());
  const cxx14::system_error se_what(ec22, "ctx");
  EXPECT_EQ(::std::string("ctx: ") + ec22.message(), as_string(se_what.what()));
  EXPECT_EQ(ec22.value(), se_what.code().value());

  const cxx14::error_category &a = cxx14::generic_category();
  const cxx14::error_category &b = cxx14::system_category();
  const cxx14::error_code lo(1, a);
  const cxx14::error_code hi(2, a);
  EXPECT_TRUE(lo < hi);
  EXPECT_FALSE(hi < lo);
  EXPECT_FALSE(lo < lo);
  EXPECT_EQ(&a < &b, cxx14::error_code(9, a) < cxx14::error_code(1, b));
  EXPECT_EQ(&b < &a, cxx14::error_code(9, b) < cxx14::error_code(1, a));
  EXPECT_TRUE(lo == cxx14::error_code(1, a));
  EXPECT_TRUE(lo != hi);
  EXPECT_FALSE(lo == hi);

  const cxx14::error_condition clo(1, a);
  const cxx14::error_condition chi(2, a);
  EXPECT_TRUE(clo < chi);
  EXPECT_FALSE(chi < clo);
  EXPECT_EQ(&a < &b,
	    cxx14::error_condition(9, a) < cxx14::error_condition(1, b));
  EXPECT_TRUE(clo == cxx14::error_condition(1, a));
  EXPECT_TRUE(clo != chi);
}

TEST(ErrorLinkageOdr, ExceptionPtrLinkAndComparisonsAcrossTUs)
{
  using namespace cxx14_test_error_link;

  const cxx14::exception_ptr empty;
  EXPECT_TRUE(!empty);
  EXPECT_FALSE(tu2_exception_ptr_has_value(empty));
  EXPECT_TRUE(empty == cxx14::exception_ptr());
  EXPECT_TRUE(empty == 0);
  EXPECT_TRUE(0 == empty);
  EXPECT_FALSE(empty != 0);

  cxx14::exception_ptr p = tu2_make_exception_ptr(22);
  EXPECT_FALSE(!p);
  EXPECT_TRUE(tu2_exception_ptr_has_value(p));
  EXPECT_TRUE(tu2_exception_ptr_equal(p, p));
  EXPECT_FALSE(tu2_exception_ptr_equal(p, empty));
  EXPECT_FALSE(p == cxx14::exception_ptr());
  EXPECT_TRUE(p != cxx14::exception_ptr());
  EXPECT_TRUE(p != 0);
  EXPECT_TRUE(0 != p);
  EXPECT_FALSE(p == 0);

  const cxx14::exception_ptr copy(p);
  EXPECT_TRUE(p == copy);
  EXPECT_TRUE(tu2_exception_ptr_equal(p, copy));

  try
    {
      tu2_rethrow_exception_ptr(p);
      FAIL() << "expected cxx14::system_error";
    }
  catch (const cxx14::system_error &__e)
    { EXPECT_EQ(22, __e.code().value()); }
  catch (...)
    { FAIL() << "wrong exception type from tu2 rethrow"; }

  bool caught_copy = false;
  try
    {
      cxx14::rethrow_exception(copy);
    }
  catch (const ::std::runtime_error &__e)
    {
      caught_copy = true;
      EXPECT_TRUE(::std::string(__e.what()).find("tu2-ptr")
		  != ::std::string::npos);
    }
  catch (...)
    { ADD_FAILURE() << "expected std::runtime_error"; }
  EXPECT_TRUE(caught_copy);

  cxx14::exception_ptr q = cxx14::make_exception_ptr(
    cxx14::system_error(33, cxx14::generic_category(), "q"));
  tu2_swap_exception_ptr(p, q);
  bool caught_33 = false;
  try
    {
      cxx14::rethrow_exception(p);
    }
  catch (const cxx14::system_error &__e)
    { caught_33 = true; EXPECT_EQ(33, __e.code().value()); }
  catch (...)
    { ADD_FAILURE() << "expected 33 after swap"; }
  EXPECT_TRUE(caught_33);
  bool caught_22 = false;
  try
    {
      cxx14::rethrow_exception(q);
    }
  catch (const cxx14::system_error &__e)
    { caught_22 = true; EXPECT_EQ(22, __e.code().value()); }
  catch (...)
    { ADD_FAILURE() << "expected 22 after swap"; }
  EXPECT_TRUE(caught_22);

  cxx14::exception_ptr r = cxx14::make_exception_ptr(
    cxx14::system_error(44, cxx14::generic_category(), "r"));
  r.swap(q);
  bool caught_44 = false;
  try
    {
      cxx14::rethrow_exception(q);
    }
  catch (const cxx14::system_error &__e)
    { caught_44 = true; EXPECT_EQ(44, __e.code().value()); }
  catch (...)
    { ADD_FAILURE() << "expected 44 after member swap"; }
  EXPECT_TRUE(caught_44);

  try
    {
      throw cxx14::system_error(55, cxx14::generic_category(), "cur");
    }
  catch (...)
    {
      cxx14::exception_ptr cur = cxx14::current_exception();
      EXPECT_TRUE(tu2_exception_ptr_has_value(cur));
      EXPECT_FALSE(cur == p);
      try
	{
	  cxx14::rethrow_exception(cur);
	  FAIL() << "expected 55";
	}
      catch (const cxx14::system_error &__e)
	{ EXPECT_EQ(55, __e.code().value()); }
    }

  cxx14::exception_ptr assigned;
  assigned = q;
  EXPECT_TRUE(assigned == q);
  assigned = empty;
  EXPECT_TRUE(!assigned);
}

TEST(ErrorLinkageOdr, NestedExceptionRethrowAcrossTUs)
{
  using namespace cxx14_test_error_link;

  EXPECT_EQ(97, tu2_nested_flow());

  cxx14::exception_ptr nested;
  try
    {
      try
	{
	  throw cxx14::system_error(5, cxx14::generic_category(), "in");
	}
      catch (...)
	{
	  cxx14::throw_with_nested(
	    cxx14::system_error(6, cxx14::generic_category(), "out"));
	}
    }
  catch (const cxx14::nested_exception &__ne)
    { nested = __ne.nested_ptr(); }
  EXPECT_FALSE(!nested);
  bool caught_inner = false;
  try
    {
      cxx14::rethrow_exception(nested);
    }
  catch (const cxx14::system_error &__e)
    { caught_inner = true; EXPECT_EQ(5, __e.code().value()); }
  catch (...)
    { ADD_FAILURE() << "expected inner 5"; }
  EXPECT_TRUE(caught_inner);

  cxx14::exception_ptr cur;
  try
    {
      throw cxx14::system_error(8, cxx14::generic_category(), "cur");
    }
  catch (...)
    {
      cxx14::nested_exception __ne2;
      cur = __ne2.nested_ptr();
    }
  EXPECT_FALSE(!cur);
  bool caught_current = false;
  try
    {
      cxx14::rethrow_exception(cur);
    }
  catch (const cxx14::system_error &__e)
    { caught_current = true; EXPECT_EQ(8, __e.code().value()); }
  catch (...)
    { ADD_FAILURE() << "expected current 8"; }
  EXPECT_TRUE(caught_current);

  try
    {
      throw cxx14::system_error(12, cxx14::generic_category(), "plain");
    }
  catch (const cxx14::system_error &__plain)
    { cxx14::rethrow_if_nested(__plain); }
}

TEST(ErrorLinkageOdr, UsingAliasesShareStdEntitiesAndHierarchy)
{
  using namespace cxx14_test_error_link;

  EXPECT_TRUE((same_type<cxx14::exception, ::std::exception>::value != 0));
  EXPECT_TRUE((same_type<cxx14::bad_exception, ::std::bad_exception>::value != 0));
  EXPECT_TRUE((same_type<cxx14::terminate_handler,
			 ::std::terminate_handler>::value != 0));
  EXPECT_TRUE((same_type<cxx14::logic_error, ::std::logic_error>::value != 0));
  EXPECT_TRUE((same_type<cxx14::runtime_error, ::std::runtime_error>::value != 0));
  EXPECT_TRUE((same_type<cxx14::domain_error, ::std::domain_error>::value != 0));
  EXPECT_TRUE((same_type<cxx14::invalid_argument,
			 ::std::invalid_argument>::value != 0));
  EXPECT_TRUE((same_type<cxx14::length_error, ::std::length_error>::value != 0));
  EXPECT_TRUE((same_type<cxx14::out_of_range, ::std::out_of_range>::value != 0));
  EXPECT_TRUE((same_type<cxx14::overflow_error, ::std::overflow_error>::value != 0));
  EXPECT_TRUE((same_type<cxx14::range_error, ::std::range_error>::value != 0));
  EXPECT_TRUE((same_type<cxx14::underflow_error,
			 ::std::underflow_error>::value != 0));
  EXPECT_TRUE((same_type<cxx14::bad_alloc, ::std::bad_alloc>::value != 0));
  EXPECT_TRUE((same_type<cxx14::bad_cast, ::std::bad_cast>::value != 0));
  EXPECT_TRUE((same_type<cxx14::bad_typeid, ::std::bad_typeid>::value != 0));
  EXPECT_TRUE((same_type<cxx14::type_info, ::std::type_info>::value != 0));
  EXPECT_TRUE((same_type<cxx14::nothrow_t, ::std::nothrow_t>::value != 0));
  EXPECT_TRUE((same_type<cxx14::new_handler, ::std::new_handler>::value != 0));

  EXPECT_TRUE(&cxx14::terminate == &::std::terminate);
  EXPECT_TRUE(&cxx14::set_terminate == &::std::set_terminate);
  EXPECT_TRUE(&cxx14::set_new_handler == &::std::set_new_handler);
  EXPECT_EQ(&cxx14::nothrow, &::std::nothrow);

  try
    {
      tu2_throw_runtime_error("tu2 boom");
      FAIL() << "expected std::runtime_error";
    }
  catch (const ::std::runtime_error &__e)
    { EXPECT_EQ(::std::string("tu2 boom"), as_string(__e.what())); }

  try
    {
      tu2_throw_runtime_error("tu2 boom 2");
      FAIL() << "expected std::exception";
    }
  catch (const ::std::exception &__e)
    { EXPECT_EQ(::std::string("tu2 boom 2"), as_string(__e.what())); }

  try
    {
      throw cxx14::system_error(2, cxx14::generic_category(), "sys");
    }
  catch (const ::std::runtime_error &__e)
    { EXPECT_EQ(0u, ::std::string(__e.what()).find("sys")); }
}
