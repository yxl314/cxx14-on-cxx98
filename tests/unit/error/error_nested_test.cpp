// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/error/error.hpp>

#include <cstdlib>
#include <exception>
#include <string>
#include <typeinfo>

namespace
{

struct plain_value
{
  int value;

  plain_value() : value(0) { }
  explicit plain_value(int __cxx14_value) : value(__cxx14_value) { }
};

struct user_destructor
{
  ~user_destructor() { }
};

struct already_nested : cxx14::nested_exception
{
  int tag;

  already_nested() : tag(7) { }
};

struct polymorphic_plain
{
  virtual ~polymorphic_plain() { }
};

struct polymorphic_nested : cxx14::nested_exception
{
  int tag;

  polymorphic_nested() : tag(9) { }
  virtual ~polymorphic_nested() throw() { }
};

struct tracked_nested : cxx14::nested_exception
{
  bool *destroyed;

  explicit tracked_nested(bool *__flag) : destroyed(__flag) { }
  ~tracked_nested() throw() { *destroyed = true; }
};

int g_terminate_exit_code = 0;

void terminate_handler_exits_with_code()
{
  std::exit(g_terminate_exit_code);
}

void rethrow_nested_without_inner()
{
  cxx14::nested_exception empty;
  empty.rethrow_nested();
}

void rethrow_if_nested_empty_base()
{
  cxx14::nested_exception empty;
  cxx14::rethrow_if_nested(empty);
}

}

TEST(ErrorNested, DefaultConstructorOutsideCatchIsEmpty)
{
  cxx14::nested_exception holder;
  EXPECT_FALSE(holder.nested_ptr());
}

TEST(ErrorNested, DefaultConstructorCapturesCurrentException)
{
  cxx14::nested_exception holder;
  try
    {
      throw 31;
    }
  catch (int)
    {
      cxx14::nested_exception inner;
      EXPECT_FALSE(!inner.nested_ptr());
      const std::type_info *type = inner.nested_ptr().CXX14_EXCEPTION_TYPE_CXA();
      ASSERT_TRUE(type != 0);
      EXPECT_STREQ(typeid(int).name(), type->name());
      holder = inner;
    }
  EXPECT_FALSE(!holder.nested_ptr());
}

TEST(ErrorNested, CopyAndAssignmentPreserveNestedPointer)
{
  cxx14::nested_exception original;
  try
    {
      throw 51;
    }
  catch (int)
    {
      cxx14::nested_exception inner;
      original = inner;
    }

  cxx14::nested_exception copied(original);
  EXPECT_TRUE(copied.nested_ptr() == original.nested_ptr());

  cxx14::nested_exception assigned;
  assigned = original;
  EXPECT_TRUE(assigned.nested_ptr() == original.nested_ptr());
}

TEST(ErrorNested, VirtualDestructorRunsForDerived)
{
  bool destroyed = false;
  {
    cxx14::nested_exception *base = new tracked_nested(&destroyed);
    delete base;
  }
  EXPECT_TRUE(destroyed);
}

TEST(ErrorNested, RethrowNestedThrowsCapturedException)
{
  cxx14::nested_exception holder;
  try
    {
      throw 41;
    }
  catch (int)
    {
      cxx14::nested_exception inner;
      holder = inner;
    }

  bool caught = false;
  try
    {
      holder.rethrow_nested();
    }
  catch (int value)
    {
      caught = true;
      EXPECT_EQ(41, value);
    }
  catch (...)
    {
      FAIL() << "重抛的内层异常必须保留动态类型";
    }
  EXPECT_TRUE(caught);
}

TEST(ErrorNested, RethrowNestedWithoutNestedTerminates)
{
  cxx14::terminate_handler previous = cxx14::set_terminate(&terminate_handler_exits_with_code);
  g_terminate_exit_code = 42;

  EXPECT_EXIT(rethrow_nested_without_inner(), ::testing::ExitedWithCode(42), "");

  cxx14::set_terminate(previous);
}

TEST(ErrorNested, ThrowWithNestedWrapsClassType)
{
  try
    {
      cxx14::throw_with_nested(plain_value(5));
    }
  catch (const cxx14::nested_exception &caught)
    {
      const plain_value *payload = dynamic_cast<const plain_value *>(&caught);
      ASSERT_TRUE(payload != 0);
      EXPECT_EQ(5, payload->value);
    }
  catch (...)
    {
      FAIL() << "类类型必须被包装成派生自 nested_exception 的对象";
    }
}

TEST(ErrorNested, ThrowWithNestedNonClassThrowsValue)
{
  try
    {
      cxx14::throw_with_nested(61);
    }
  catch (int value)
    {
      EXPECT_EQ(61, value);
    }
  catch (...)
    {
      FAIL() << "非类类型必须原样抛出";
    }
}

TEST(ErrorNested, ThrowWithNestedUserDeclaredDestructor)
{
  try
    {
      cxx14::throw_with_nested(user_destructor());
    }
  catch (const cxx14::nested_exception &caught)
    {
      const user_destructor *payload = dynamic_cast<const user_destructor *>(&caught);
      EXPECT_TRUE(payload != 0);
    }
  catch (...)
    {
      FAIL() << "声明了析构的用户类型必须仍可被包装";
    }
}

TEST(ErrorNested, ThrowWithNestedDerivedThrowsAsIs)
{
  try
    {
      cxx14::throw_with_nested(already_nested());
    }
  catch (const already_nested &caught)
    {
      EXPECT_TRUE(typeid(caught) == typeid(already_nested));
      EXPECT_EQ(7, caught.tag);
    }
  catch (...)
    {
      FAIL() << "已派生 nested_exception 的类型必须原样抛出";
    }
}

TEST(ErrorNested, RethrowIfNestedRethrowsCaptured)
{
  polymorphic_nested holder;
  try
    {
      throw 71;
    }
  catch (int)
    {
      polymorphic_nested inner;
      holder = inner;
    }

  bool caught = false;
  try
    {
      cxx14::rethrow_if_nested(holder);
    }
  catch (int value)
    {
      caught = true;
      EXPECT_EQ(71, value);
    }
  catch (...)
    {
      FAIL() << "应当重抛捕获到的内层异常";
    }
  EXPECT_TRUE(caught);
}

TEST(ErrorNested, RethrowIfNestedThroughBaseReference)
{
  polymorphic_nested holder;
  try
    {
      throw 73;
    }
  catch (int)
    {
      polymorphic_nested inner;
      holder = inner;
    }

  const cxx14::nested_exception &base = holder;
  bool caught = false;
  try
    {
      cxx14::rethrow_if_nested(base);
    }
  catch (int value)
    {
      caught = true;
      EXPECT_EQ(73, value);
    }
  catch (...)
    {
      FAIL() << "经基类引用也应重抛内层异常";
    }
  EXPECT_TRUE(caught);
}

TEST(ErrorNested, RethrowIfNestedNonPolymorphicHasNoEffect)
{
  EXPECT_NO_THROW(cxx14::rethrow_if_nested(polymorphic_plain()));
  EXPECT_NO_THROW(cxx14::rethrow_if_nested(plain_value()));
}

TEST(ErrorNested, RethrowIfNestedNonClassHasNoEffect)
{
  EXPECT_NO_THROW(cxx14::rethrow_if_nested(5));
}

TEST(ErrorNested, RethrowIfNestedPolymorphicNonNestedHasNoEffect)
{
  polymorphic_plain plain;
  EXPECT_NO_THROW(cxx14::rethrow_if_nested(plain));
}

TEST(ErrorNested, RethrowIfNestedEmptyBaseTerminates)
{
  cxx14::terminate_handler previous = cxx14::set_terminate(&terminate_handler_exits_with_code);
  g_terminate_exit_code = 43;

  EXPECT_EXIT(rethrow_if_nested_empty_base(), ::testing::ExitedWithCode(43), "");

  cxx14::set_terminate(previous);
}
