// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// cxx14 error 模块 nested_exception / throw_with_nested / rethrow_if_nested 单元测试。
//
// 契约行：docs/test-contract/error.md 的 #14、#15、#16（A 类），以及 #3 的
// terminate 路径证据。只包含公开聚合头 <cxx14/error/error.hpp>；
// 无平台/编译器分支（terminate 用 set_terminate + 退出码观测）。

#include <gtest/gtest.h>

#include <cxx14/error/error.hpp>

#include <cstdlib>
#include <exception>
#include <string>
#include <typeinfo>

namespace
{

// 非多态类类型：#15 的「包装成同时派生自 T 与 nested_exception 的对象」。
struct plain_value
{
  int value;

  plain_value() : value(0) { }
  explicit plain_value(int __value) : value(__value) { }
};

// 用户声明析构（C++98 中可抛规范）的类型：#15 的 BUG-error-003 回归边界。
struct user_destructor
{
  ~user_destructor() { }
};

// 已派生自 nested_exception 的类型：#15 的「原样 throw」分支。
struct already_nested : cxx14::nested_exception
{
  int tag;

  already_nested() : tag(7) { }
};

// 多态但未派生 nested_exception：#16 的「无效果」分支。
struct polymorphic_plain
{
  virtual ~polymorphic_plain() { }
};

// 多态且派生 nested_exception：#16 的重抛分支。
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

} // namespace

// CONTRACT: error:14 —— 默认构造在 catch 之外不捕获任何异常
TEST(ErrorNested, DefaultConstructorOutsideCatchIsEmpty)
{
  cxx14::nested_exception holder;
  EXPECT_FALSE(holder.nested_ptr());
}

// CONTRACT: error:14 —— 默认构造在 catch 内捕获当前异常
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

// CONTRACT: error:14 —— 拷贝/赋值保持 nested_ptr 指向同一异常对象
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

// CONTRACT: error:14 —— 虚析构：经 nested_exception* 删除派生对象
TEST(ErrorNested, VirtualDestructorRunsForDerived)
{
  bool destroyed = false;
  {
    cxx14::nested_exception *base = new tracked_nested(&destroyed);
    delete base;
  }
  EXPECT_TRUE(destroyed);
}

// CONTRACT: error:14 —— rethrow_nested 重抛捕获到的内层异常（保留动态类型）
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

// CONTRACT: error:3 —— rethrow_nested 无内层时调用 terminate（处理器用退出码观测）
// CONTRACT: error:14 —— 无内层嵌套的终止行为
TEST(ErrorNested, RethrowNestedWithoutNestedTerminates)
{
  cxx14::terminate_handler previous = cxx14::set_terminate(&terminate_handler_exits_with_code);
  g_terminate_exit_code = 42;

  EXPECT_EXIT(rethrow_nested_without_inner(), ::testing::ExitedWithCode(42), "");

  cxx14::set_terminate(previous);
}

// CONTRACT: error:15 —— 类类型包装：异常对象同时派生自 T 与 nested_exception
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

// CONTRACT: error:15 —— 非类类型原样 throw（不得实例化 _Nested_exception<int>）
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

// CONTRACT: error:15 —— BUG-error-003：用户声明析构的类型仍可包装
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

// CONTRACT: error:15 —— 已派生 nested_exception 的类型原样 throw（不再包装）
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

// CONTRACT: error:16 —— 动态类型派生 nested_exception 时重抛内层异常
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

// CONTRACT: error:16 —— 经 nested_exception 基类引用同样重抛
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

// CONTRACT: error:16 —— 非多态类型无效果（BUG-error-005：SFINAE 守卫，不硬错误）
TEST(ErrorNested, RethrowIfNestedNonPolymorphicHasNoEffect)
{
  EXPECT_NO_THROW(cxx14::rethrow_if_nested(polymorphic_plain()));
  EXPECT_NO_THROW(cxx14::rethrow_if_nested(plain_value()));
}

// CONTRACT: error:16 —— 非类类型无效果（不得触发 dynamic_cast 硬错误）
TEST(ErrorNested, RethrowIfNestedNonClassHasNoEffect)
{
  EXPECT_NO_THROW(cxx14::rethrow_if_nested(5));
}

// CONTRACT: error:16 —— 多态但未派生 nested_exception 的类型无效果
TEST(ErrorNested, RethrowIfNestedPolymorphicNonNestedHasNoEffect)
{
  polymorphic_plain plain;
  EXPECT_NO_THROW(cxx14::rethrow_if_nested(plain));
}

// CONTRACT: error:3 —— rethrow_if_nested 命中空 nested_exception 时调用 terminate
// CONTRACT: error:16 —— 空嵌套基的重抛终止行为
TEST(ErrorNested, RethrowIfNestedEmptyBaseTerminates)
{
  cxx14::terminate_handler previous = cxx14::set_terminate(&terminate_handler_exits_with_code);
  g_terminate_exit_code = 43;

  EXPECT_EXIT(rethrow_if_nested_empty_base(), ::testing::ExitedWithCode(43), "");

  cxx14::set_terminate(previous);
}
