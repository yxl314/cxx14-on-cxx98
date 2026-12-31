// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/error/error.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <exception>
#include <new>
#include <stdexcept>
#include <string>
#include <typeinfo>

namespace
{

typedef ::std::exception host_exception;
typedef ::std::bad_alloc host_bad_alloc;
typedef ::std::bad_cast host_bad_cast;
typedef ::std::bad_typeid host_bad_typeid;
typedef ::std::logic_error host_logic_error;
typedef ::std::domain_error host_domain_error;
typedef ::std::invalid_argument host_invalid_argument;
typedef ::std::length_error host_length_error;
typedef ::std::out_of_range host_out_of_range;
typedef ::std::overflow_error host_overflow_error;
typedef ::std::range_error host_range_error;
typedef ::std::runtime_error host_runtime_error;
typedef ::std::underflow_error host_underflow_error;
typedef ::std::type_info host_type_info;
typedef ::std::nothrow_t host_nothrow_t;
typedef ::std::new_handler host_new_handler;
typedef ::std::string host_string;

const host_nothrow_t *host_nothrow_object()
{
  return &::std::nothrow;
}

host_new_handler (*host_set_new_handler_function())(host_new_handler)
{
  return &::std::set_new_handler;
}


template <typename _Ex>
bool caught_as_std_exception()
{
  try
    {
      throw _Ex();
    }
  catch (const host_exception &)
    {
      return true;
    }
  return false;
}

template <typename _Ex, typename _Base>
void check_arg_ctors_and_what()
{
  _Ex from_c_str("cxx14 std exception hierarchy");
  EXPECT_STREQ("cxx14 std exception hierarchy", from_c_str.what());

  _Ex from_string(host_string("cxx14 std exception hierarchy"));
  EXPECT_STREQ("cxx14 std exception hierarchy", from_string.what());

  bool caught = false;
  try
    {
      throw _Ex("caught");
    }
  catch (const _Base &caught_error)
    {
      caught = true;
      EXPECT_STREQ("caught", caught_error.what());
    }
  EXPECT_TRUE(caught);
}

}

TEST(ErrorStdExceptionHierarchy, BadAllocAliasIsHostEntity)
{
  EXPECT_TRUE((cxx14::is_same<cxx14::bad_alloc, host_bad_alloc>::value));

  const cxx14::bad_alloc error;
  (void)error;
  EXPECT_TRUE(error.what() != 0);
  EXPECT_TRUE(caught_as_std_exception<cxx14::bad_alloc>());
}

TEST(ErrorStdExceptionHierarchy, BadCastAliasIsHostEntity)
{
  EXPECT_TRUE((cxx14::is_same<cxx14::bad_cast, host_bad_cast>::value));

  const cxx14::bad_cast error;
  (void)error;
  EXPECT_TRUE(error.what() != 0);
  EXPECT_TRUE(caught_as_std_exception<cxx14::bad_cast>());
}

TEST(ErrorStdExceptionHierarchy, BadTypeidAliasIsHostEntity)
{
  EXPECT_TRUE((cxx14::is_same<cxx14::bad_typeid, host_bad_typeid>::value));

  const cxx14::bad_typeid error;
  (void)error;
  EXPECT_TRUE(error.what() != 0);
  EXPECT_TRUE(caught_as_std_exception<cxx14::bad_typeid>());
}

TEST(ErrorStdExceptionHierarchy, LogicErrorAliasIsHostEntity)
{
  EXPECT_TRUE((cxx14::is_same<cxx14::logic_error, host_logic_error>::value));

  check_arg_ctors_and_what<cxx14::logic_error, host_logic_error>();

  cxx14::logic_error source("copy source");
  cxx14::logic_error copied(source);
  EXPECT_STREQ("copy source", copied.what());
  cxx14::logic_error assigned("other");
  assigned = source;
  EXPECT_STREQ("copy source", assigned.what());

  host_exception *deleted = new cxx14::logic_error("deleted");
  delete deleted;
}

TEST(ErrorStdExceptionHierarchy, DomainErrorAliasIsHostEntity)
{
  EXPECT_TRUE((cxx14::is_same<cxx14::domain_error, host_domain_error>::value));
  check_arg_ctors_and_what<cxx14::domain_error, host_logic_error>();
}

TEST(ErrorStdExceptionHierarchy, InvalidArgumentAliasIsHostEntity)
{
  EXPECT_TRUE((cxx14::is_same<cxx14::invalid_argument,
                              host_invalid_argument>::value));
  check_arg_ctors_and_what<cxx14::invalid_argument, host_logic_error>();
}

TEST(ErrorStdExceptionHierarchy, LengthErrorAliasIsHostEntity)
{
  EXPECT_TRUE((cxx14::is_same<cxx14::length_error,
                              host_length_error>::value));
  check_arg_ctors_and_what<cxx14::length_error, host_logic_error>();
}

TEST(ErrorStdExceptionHierarchy, OutOfRangeAliasIsHostEntity)
{
  EXPECT_TRUE((cxx14::is_same<cxx14::out_of_range,
                              host_out_of_range>::value));
  check_arg_ctors_and_what<cxx14::out_of_range, host_logic_error>();
}

TEST(ErrorStdExceptionHierarchy, OverflowErrorAliasIsHostEntity)
{
  EXPECT_TRUE((cxx14::is_same<cxx14::overflow_error,
                              host_overflow_error>::value));
  check_arg_ctors_and_what<cxx14::overflow_error, host_runtime_error>();
}

TEST(ErrorStdExceptionHierarchy, RangeErrorAliasIsHostEntity)
{
  EXPECT_TRUE((cxx14::is_same<cxx14::range_error, host_range_error>::value));
  check_arg_ctors_and_what<cxx14::range_error, host_runtime_error>();
}

TEST(ErrorStdExceptionHierarchy, RuntimeErrorAliasIsHostEntity)
{
  EXPECT_TRUE((cxx14::is_same<cxx14::runtime_error,
                              host_runtime_error>::value));

  check_arg_ctors_and_what<cxx14::runtime_error, host_runtime_error>();

  cxx14::runtime_error source("copy source");
  cxx14::runtime_error copied(source);
  EXPECT_STREQ("copy source", copied.what());
  cxx14::runtime_error assigned("other");
  assigned = source;
  EXPECT_STREQ("copy source", assigned.what());

  host_exception *deleted = new cxx14::runtime_error("deleted");
  delete deleted;
}

TEST(ErrorStdExceptionHierarchy, UnderflowErrorAliasIsHostEntity)
{
  EXPECT_TRUE((cxx14::is_same<cxx14::underflow_error,
                              host_underflow_error>::value));
  check_arg_ctors_and_what<cxx14::underflow_error, host_runtime_error>();
}

TEST(ErrorStdExceptionHierarchy, TypeInfoAliasIsHostEntity)
{
  EXPECT_TRUE((cxx14::is_same<cxx14::type_info, host_type_info>::value));

  const cxx14::type_info &integer = typeid(int);
  const cxx14::type_info &character = typeid(char);
  EXPECT_TRUE(integer.name() != 0);
  EXPECT_TRUE(integer.name()[0] != '\0');
  EXPECT_TRUE(integer == typeid(int));
  EXPECT_TRUE(integer != character);
  EXPECT_FALSE(integer.before(typeid(int)));
  EXPECT_FALSE(character.before(typeid(char)));
  const bool int_before_char = integer.before(character);
  const bool char_before_int = character.before(integer);
  EXPECT_NE(int_before_char, char_before_int);
}

TEST(ErrorStdExceptionHierarchy, NothrowTAliasIsHostEntity)
{
  EXPECT_TRUE((cxx14::is_same<cxx14::nothrow_t, host_nothrow_t>::value));

  const cxx14::nothrow_t value = cxx14::nothrow_t();
  (void)value;
}

TEST(ErrorStdExceptionHierarchy, NothrowVariableIsHostEntity)
{
  const cxx14::nothrow_t &value = cxx14::nothrow;
  EXPECT_TRUE(&value == host_nothrow_object());
}

TEST(ErrorStdExceptionHierarchy, NewHandlerAliasIsHostEntity)
{
  EXPECT_TRUE((cxx14::is_same<cxx14::new_handler, host_new_handler>::value));

  cxx14::new_handler handler = 0;
  EXPECT_TRUE(handler == 0);
}

TEST(ErrorStdExceptionHierarchy, SetNewHandlerAliasIsHostEntity)
{
  host_new_handler (*function)(host_new_handler) = &cxx14::set_new_handler;
  EXPECT_TRUE(function == host_set_new_handler_function());

  cxx14::new_handler previous = cxx14::set_new_handler(0);
  EXPECT_TRUE(cxx14::set_new_handler(previous) == 0);
}
