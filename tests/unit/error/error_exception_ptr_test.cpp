// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/error/error.hpp>
#include <cxx14/move/move.hpp>

#include <string>
#include <typeinfo>

namespace
{

struct base_failure
{
  virtual ~base_failure() { }
  virtual int identity() const { return 1; }
};

struct derived_failure : base_failure
{
  virtual int identity() const { return 2; }
};

}

TEST(ErrorExceptionPtr, DefaultIsNullAndSafeBool)
{
  cxx14::exception_ptr empty;
  EXPECT_FALSE(empty);
  EXPECT_TRUE(!empty);
  EXPECT_TRUE(cxx14::exception_ptr::__safe_bool(empty) == 0);
  EXPECT_TRUE(empty == cxx14::exception_ptr());
  EXPECT_FALSE(empty != cxx14::exception_ptr());
}

TEST(ErrorExceptionPtr, CopySemantics)
{
  cxx14::exception_ptr original = cxx14::make_exception_ptr(41);
  cxx14::exception_ptr copied(original);
  EXPECT_TRUE(original == copied);
  EXPECT_FALSE(original != copied);

  cxx14::exception_ptr assigned = cxx14::make_exception_ptr(42);
  assigned = original;
  EXPECT_TRUE(assigned == original);

  int value = 0;
  try
    {
      cxx14::rethrow_exception(copied);
    }
  catch (int caught)
    {
      value = caught;
    }
  EXPECT_EQ(41, value);
}

TEST(ErrorExceptionPtr, MultipleOwnersSurvive)
{
  cxx14::exception_ptr owners[3];
  try
    {
      throw 51;
    }
  catch (int)
    {
      owners[0] = cxx14::current_exception();
    }

  owners[1] = owners[0];
  owners[2] = owners[0];
  EXPECT_TRUE(owners[0] == owners[1]);
  EXPECT_TRUE(owners[1] == owners[2]);

  int value = 0;
  try
    {
      cxx14::rethrow_exception(owners[2]);
    }
  catch (int caught)
    {
      value = caught;
    }
  EXPECT_EQ(51, value);
}

TEST(ErrorExceptionPtr, TagMoveEmptiesSource)
{
  cxx14::exception_ptr source = cxx14::make_exception_ptr(61);
  cxx14::exception_ptr destination(cxx14::move(source));
  EXPECT_FALSE(source);
  EXPECT_TRUE(destination);
  EXPECT_TRUE(destination != source);

  int value = 0;
  try
    {
      cxx14::rethrow_exception(destination);
    }
  catch (int caught)
    {
      value = caught;
    }
  EXPECT_EQ(61, value);

  source = cxx14::make_exception_ptr(62);
  cxx14::exception_ptr target = cxx14::make_exception_ptr(63);
  target = cxx14::move(source);
  EXPECT_FALSE(source);

  value = 0;
  try
    {
      cxx14::rethrow_exception(target);
    }
  catch (int caught)
    {
      value = caught;
    }
  EXPECT_EQ(62, value);
}

TEST(ErrorExceptionPtr, ConstructFromZeroIsNull)
{
  cxx14::exception_ptr from_zero(0);
  cxx14::exception_ptr copy_initialized = 0;
  EXPECT_FALSE(from_zero);
  EXPECT_FALSE(copy_initialized);
  EXPECT_TRUE(from_zero == copy_initialized);
  EXPECT_TRUE(!from_zero);
}

TEST(ErrorExceptionPtr, SafeBoolDummyCallableThroughPointer)
{
  cxx14::exception_ptr value = cxx14::make_exception_ptr(71);
  cxx14::exception_ptr::__safe_bool member = value;
  EXPECT_TRUE(member != 0);
  (value.*member)();

  bool implicit_true = value;
  EXPECT_TRUE(implicit_true);

  cxx14::exception_ptr empty;
  cxx14::exception_ptr::__safe_bool null_member = empty;
  EXPECT_TRUE(null_member == 0);
  bool implicit_false = empty;
  EXPECT_FALSE(implicit_false);
  EXPECT_TRUE(!empty);
  EXPECT_FALSE(!value);
}

TEST(ErrorExceptionPtr, SwapKeepsIdentity)
{
  cxx14::exception_ptr a = cxx14::make_exception_ptr(81);
  cxx14::exception_ptr b = cxx14::make_exception_ptr(82);
  const cxx14::exception_ptr a_origin = a;
  const cxx14::exception_ptr b_origin = b;

  a.swap(b);
  EXPECT_TRUE(a == b_origin);
  EXPECT_TRUE(b == a_origin);
  EXPECT_TRUE(a != b);

  a.swap(b);
  EXPECT_TRUE(a == a_origin);
  EXPECT_TRUE(b == b_origin);

  cxx14::exception_ptr empty;
  a.swap(empty);
  EXPECT_FALSE(a);
  EXPECT_TRUE(empty == a_origin);

  empty.swap(a);
  EXPECT_TRUE(a == a_origin);
  EXPECT_FALSE(empty);
}

TEST(ErrorExceptionPtr, EqualityComparesExceptionIdentity)
{
  cxx14::exception_ptr first = cxx14::make_exception_ptr(91);
  cxx14::exception_ptr second = cxx14::make_exception_ptr(91);
  EXPECT_FALSE(first == second);
  EXPECT_TRUE(first != second);

  cxx14::exception_ptr copy(first);
  EXPECT_TRUE(first == copy);
  EXPECT_FALSE(first != copy);
}

TEST(ErrorExceptionPtr, MakeExceptionPtrAndType)
{
  cxx14::exception_ptr empty;
  EXPECT_TRUE(empty.CXX14_EXCEPTION_TYPE_CXA() == 0);

  cxx14::exception_ptr integer = cxx14::make_exception_ptr(5);
  const std::type_info *integer_type = integer.CXX14_EXCEPTION_TYPE_CXA();
  ASSERT_TRUE(integer_type != 0);
  EXPECT_STREQ(typeid(int).name(), integer_type->name());
  EXPECT_TRUE(*integer_type == typeid(int));

  int value = 0;
  try
    {
      cxx14::rethrow_exception(integer);
    }
  catch (int caught)
    {
      value = caught;
    }
  EXPECT_EQ(5, value);

  cxx14::exception_ptr failure = cxx14::make_exception_ptr(derived_failure());
  const std::type_info *failure_type = failure.CXX14_EXCEPTION_TYPE_CXA();
  ASSERT_TRUE(failure_type != 0);
  EXPECT_STREQ(typeid(derived_failure).name(), failure_type->name());
}

TEST(ErrorExceptionPtr, CurrentExceptionInsideCatch)
{
  EXPECT_FALSE(cxx14::current_exception());

  cxx14::exception_ptr captured;
  try
    {
      throw 31;
    }
  catch (int)
    {
      captured = cxx14::current_exception();
      EXPECT_FALSE(!captured);

      cxx14::exception_ptr again = cxx14::current_exception();
      EXPECT_FALSE(!again);
      const std::type_info *type = again.CXX14_EXCEPTION_TYPE_CXA();
      ASSERT_TRUE(type != 0);
      EXPECT_STREQ(typeid(int).name(), type->name());
    }
  EXPECT_FALSE(captured == cxx14::exception_ptr());

  int value = 0;
  try
    {
      cxx14::rethrow_exception(captured);
    }
  catch (int caught)
    {
      value = caught;
    }
  EXPECT_EQ(31, value);

  EXPECT_FALSE(cxx14::current_exception());
}

TEST(ErrorExceptionPtr, RethrowPreservesDynamicType)
{
  cxx14::exception_ptr pointer = cxx14::make_exception_ptr(derived_failure());
  ASSERT_TRUE(pointer);

  try
    {
      cxx14::rethrow_exception(pointer);
    }
  catch (const base_failure &caught)
    {
      EXPECT_EQ(2, caught.identity());
      EXPECT_TRUE(typeid(caught) == typeid(derived_failure));
    }
  catch (...)
    {
      FAIL() << "重抛的异常必须保留动态类型（可被 BaseFailure 捕获）";
    }
}

TEST(ErrorExceptionPtr, NullPointerValueComparisons)
{
  cxx14::exception_ptr empty;
  int object = 0;
  void *non_null = &object;

  EXPECT_TRUE(empty == 0);
  EXPECT_FALSE(empty != 0);
  EXPECT_TRUE(0 == empty);
  EXPECT_FALSE(0 != empty);
  EXPECT_FALSE(empty == non_null);
  EXPECT_TRUE(empty != non_null);
  EXPECT_FALSE(non_null == empty);
  EXPECT_TRUE(non_null != empty);

  cxx14::exception_ptr non_empty =
      cxx14::make_exception_ptr(cxx14::system_error(cxx14::error_code(1, cxx14::generic_category())));
  EXPECT_FALSE(non_empty == 0);
  EXPECT_TRUE(non_empty != 0);
  EXPECT_FALSE(0 == non_empty);
  EXPECT_TRUE(0 != non_empty);
  EXPECT_FALSE(non_empty == non_null);
  EXPECT_TRUE(non_empty != non_null);
  EXPECT_FALSE(non_null == non_empty);
  EXPECT_TRUE(non_null != non_empty);

  EXPECT_TRUE(!empty);
  EXPECT_FALSE(!non_empty);
  EXPECT_TRUE(empty == cxx14::exception_ptr());
  EXPECT_FALSE(non_empty == cxx14::exception_ptr());
}
