// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/functional/functional.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include "unit/functional/support_functional_fixtures.hpp"

namespace
{

struct C
{
  int value;
  int f() { return value; }
};

struct StatefulNullary
{
  typedef int result_type;
  int calls;
  StatefulNullary() : calls(0) {}
  int operator()() { return ++calls; }
};

typedef cxx14::_Bind<StatefulNullary()> bind_nullary_type;
typedef cxx14::_Bind<functional_test::MutableUnary(int)> bind_unary_type;
typedef cxx14::_Bind_result<long, StatefulNullary()> bind_result_type;

}

TEST(FunctionalSpecialMembers, ReferenceWrapperTrivialCopy)
{
  EXPECT_TRUE((cxx14::is_trivially_copyable<
               cxx14::reference_wrapper<int> >::value));
  EXPECT_TRUE((cxx14::is_trivially_copy_constructible<
               cxx14::reference_wrapper<int> >::value));
  EXPECT_TRUE((cxx14::is_trivially_copy_assignable<
               cxx14::reference_wrapper<int> >::value));

  int first = 1;
  int second = 2;
  cxx14::reference_wrapper<int> original(first);
  cxx14::reference_wrapper<int> copied(original);
  EXPECT_TRUE(&copied.get() == &first);

  cxx14::reference_wrapper<int> assigned(second);
  assigned = original;
  EXPECT_TRUE(&assigned.get() == &first);
  assigned.get() = 5;
  EXPECT_EQ(5, first);
  EXPECT_EQ(2, second);

  EXPECT_FALSE((cxx14::is_default_constructible<
                cxx14::reference_wrapper<int> >::value));
}

TEST(FunctionalSpecialMembers, BindSpecialMembers)
{
  EXPECT_TRUE(cxx14::is_copy_constructible<bind_unary_type>::value);
  EXPECT_FALSE(cxx14::is_default_constructible<bind_unary_type>::value);

  EXPECT_TRUE(cxx14::is_copy_constructible<bind_result_type>::value);
  EXPECT_FALSE(cxx14::is_default_constructible<bind_result_type>::value);

  bind_nullary_type original((StatefulNullary()));
  bind_nullary_type copy(original);
  EXPECT_EQ(1, original());
  EXPECT_EQ(2, original());
  EXPECT_EQ(1, copy());
}

TEST(FunctionalSpecialMembers, MemFnSpecialMembers)
{
  typedef cxx14::_Mem_fn<int (C::*)()> mem_fn_type;
  EXPECT_TRUE(cxx14::is_copy_constructible<mem_fn_type>::value);
  EXPECT_TRUE(cxx14::is_copy_assignable<mem_fn_type>::value);
  EXPECT_FALSE(cxx14::is_default_constructible<mem_fn_type>::value);

  C object;
  object.value = 7;
  mem_fn_type original(cxx14::mem_fn(&C::f));
  mem_fn_type copy(original);
  EXPECT_EQ(7, copy(object));
}

TEST(FunctionalSpecialMembers, FunctionSpecialMembers)
{
  typedef cxx14::function<int(int)> function_type;
  EXPECT_TRUE((cxx14::is_copy_constructible<function_type>::value));
  EXPECT_TRUE((cxx14::is_copy_assignable<function_type>::value));
  EXPECT_FALSE((cxx14::is_trivially_copyable<function_type>::value));

  function_type original = functional_test::Unary();
  function_type copy(original);
  function_type assigned;
  function_type defaulted;
  EXPECT_FALSE(static_cast<bool>(defaulted));
  assigned = original;
  EXPECT_EQ(2, copy(1));
  EXPECT_EQ(2, assigned(1));
}

TEST(FunctionalSpecialMembers, BadFunctionCallSpecialMembers)
{
  EXPECT_TRUE(
      (cxx14::is_copy_constructible<cxx14::bad_function_call>::value));

  cxx14::bad_function_call error;
  cxx14::bad_function_call copy(error);
  EXPECT_TRUE(error.what() != 0);
  EXPECT_TRUE(copy.what() != 0);
}
