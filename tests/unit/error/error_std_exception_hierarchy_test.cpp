// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// cxx14 error 模块 1.0.4 A-4：标准异常层级 / 辅助类型 using 别名。
//
// 契约行：docs/test-contract/error.md 的 #34–#50（A 类，对应 1.0.3 分类
// classification-summary.md §4.2「A-4 runtime / error 65 行」）。
// 实现口径：A = 语义等价，即**同一宿主实体**（与 exception/bad_exception 同款，
// 直接 using 宿主 C++98 标准库；不重复定义）。因此每条用例的差分证据是
// 「cxx14::X 与 std::X 类型同一」+ 构造/成员/可捕获性对拍，而不是近似实现。
// 只包含模块聚合头 <cxx14/error/error.hpp>（+ type_traits 聚合头做同一性断言）；
// 无平台/编译器/语言标准分支。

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

// 捕获任意标准异常基类：证明 cxx14 别名与宿主 std 异常层级可互换 catch。
template <typename _Ex>
bool caught_as_std_exception()
{
  try
    {
      throw _Ex();
    }
  catch (const std::exception &)
    {
      return true;
    }
  return false;
}

// 从 const char* 与 std::string 两种标准构造来源构造并取 what()。
template <typename _Ex, typename _Base>
void check_arg_ctors_and_what()
{
  _Ex from_c_str("cxx14 std exception hierarchy");
  EXPECT_STREQ("cxx14 std exception hierarchy", from_c_str.what());

  _Ex from_string(std::string("cxx14 std exception hierarchy"));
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

} // namespace

// CONTRACT: error:34 —— bad_alloc 族（class / 构造 / 析构 / what）
TEST(ErrorStdExceptionHierarchy, BadAllocAliasIsHostEntity)
{
  EXPECT_TRUE((cxx14::is_same<cxx14::bad_alloc, std::bad_alloc>::value));

  const cxx14::bad_alloc error;
  (void)error;
  EXPECT_TRUE(error.what() != 0);
  EXPECT_TRUE(caught_as_std_exception<cxx14::bad_alloc>());
}

// CONTRACT: error:35 —— bad_cast 族（class / 构造 / 析构 / what）
TEST(ErrorStdExceptionHierarchy, BadCastAliasIsHostEntity)
{
  EXPECT_TRUE((cxx14::is_same<cxx14::bad_cast, std::bad_cast>::value));

  const cxx14::bad_cast error;
  (void)error;
  EXPECT_TRUE(error.what() != 0);
  EXPECT_TRUE(caught_as_std_exception<cxx14::bad_cast>());
}

// CONTRACT: error:36 —— bad_typeid 族（class / 构造 / 析构 / what）
TEST(ErrorStdExceptionHierarchy, BadTypeidAliasIsHostEntity)
{
  EXPECT_TRUE((cxx14::is_same<cxx14::bad_typeid, std::bad_typeid>::value));

  const cxx14::bad_typeid error;
  (void)error;
  EXPECT_TRUE(error.what() != 0);
  EXPECT_TRUE(caught_as_std_exception<cxx14::bad_typeid>());
}

// CONTRACT: error:37 —— logic_error 族（class / 3 构造 / 析构 / operator= / what）
TEST(ErrorStdExceptionHierarchy, LogicErrorAliasIsHostEntity)
{
  EXPECT_TRUE((cxx14::is_same<cxx14::logic_error, std::logic_error>::value));

  check_arg_ctors_and_what<cxx14::logic_error, std::logic_error>();

  // 拷贝构造 / 拷贝赋值（GCC 6.4 的 logic_error 显式声明并 throw()）。
  cxx14::logic_error source("copy source");
  cxx14::logic_error copied(source);
  EXPECT_STREQ("copy source", copied.what());
  cxx14::logic_error assigned("other");
  assigned = source;
  EXPECT_STREQ("copy source", assigned.what());

  // 析构经 std::exception 基类指针（虚析构）。
  std::exception *deleted = new cxx14::logic_error("deleted");
  delete deleted;
}

// CONTRACT: error:38 —— domain_error 族（class / 2 构造 / 析构）
TEST(ErrorStdExceptionHierarchy, DomainErrorAliasIsHostEntity)
{
  EXPECT_TRUE((cxx14::is_same<cxx14::domain_error, std::domain_error>::value));
  check_arg_ctors_and_what<cxx14::domain_error, std::logic_error>();
}

// CONTRACT: error:39 —— invalid_argument 族（class / 2 构造 / 析构）
TEST(ErrorStdExceptionHierarchy, InvalidArgumentAliasIsHostEntity)
{
  EXPECT_TRUE((cxx14::is_same<cxx14::invalid_argument,
                              std::invalid_argument>::value));
  check_arg_ctors_and_what<cxx14::invalid_argument, std::logic_error>();
}

// CONTRACT: error:40 —— length_error 族（class / 2 构造 / 析构）
TEST(ErrorStdExceptionHierarchy, LengthErrorAliasIsHostEntity)
{
  EXPECT_TRUE((cxx14::is_same<cxx14::length_error,
                              std::length_error>::value));
  check_arg_ctors_and_what<cxx14::length_error, std::logic_error>();
}

// CONTRACT: error:41 —— out_of_range 族（class / 2 构造 / 析构）
TEST(ErrorStdExceptionHierarchy, OutOfRangeAliasIsHostEntity)
{
  EXPECT_TRUE((cxx14::is_same<cxx14::out_of_range,
                              std::out_of_range>::value));
  check_arg_ctors_and_what<cxx14::out_of_range, std::logic_error>();
}

// CONTRACT: error:42 —— overflow_error 族（class / 2 构造 / 析构）
TEST(ErrorStdExceptionHierarchy, OverflowErrorAliasIsHostEntity)
{
  EXPECT_TRUE((cxx14::is_same<cxx14::overflow_error,
                              std::overflow_error>::value));
  check_arg_ctors_and_what<cxx14::overflow_error, std::runtime_error>();
}

// CONTRACT: error:43 —— range_error 族（class / 2 构造 / 析构）
TEST(ErrorStdExceptionHierarchy, RangeErrorAliasIsHostEntity)
{
  EXPECT_TRUE((cxx14::is_same<cxx14::range_error, std::range_error>::value));
  check_arg_ctors_and_what<cxx14::range_error, std::runtime_error>();
}

// CONTRACT: error:44 —— runtime_error 族（class / 3 构造 / 析构 / operator= / what）
TEST(ErrorStdExceptionHierarchy, RuntimeErrorAliasIsHostEntity)
{
  EXPECT_TRUE((cxx14::is_same<cxx14::runtime_error,
                              std::runtime_error>::value));

  check_arg_ctors_and_what<cxx14::runtime_error, std::runtime_error>();

  cxx14::runtime_error source("copy source");
  cxx14::runtime_error copied(source);
  EXPECT_STREQ("copy source", copied.what());
  cxx14::runtime_error assigned("other");
  assigned = source;
  EXPECT_STREQ("copy source", assigned.what());

  std::exception *deleted = new cxx14::runtime_error("deleted");
  delete deleted;
}

// CONTRACT: error:45 —— underflow_error 族（class / 2 构造 / 析构）
TEST(ErrorStdExceptionHierarchy, UnderflowErrorAliasIsHostEntity)
{
  EXPECT_TRUE((cxx14::is_same<cxx14::underflow_error,
                              std::underflow_error>::value));
  check_arg_ctors_and_what<cxx14::underflow_error, std::runtime_error>();
}

// CONTRACT: error:46 —— type_info 族（class / 析构 / name / before / == / !=）
TEST(ErrorStdExceptionHierarchy, TypeInfoAliasIsHostEntity)
{
  EXPECT_TRUE((cxx14::is_same<cxx14::type_info, std::type_info>::value));

  // C++98 宿主 type_info 即 [type.info] 的 name/before/operator==/operator!=；
  // 虚析构由宿主 vtbl 提供（type_info 不可直接析构，只有编译器创建的实例）。
  const cxx14::type_info &integer = typeid(int);
  const cxx14::type_info &character = typeid(char);
  EXPECT_TRUE(integer.name() != 0);
  EXPECT_TRUE(integer.name()[0] != '\0');
  EXPECT_TRUE(integer == typeid(int));
  EXPECT_TRUE(integer != character);
  EXPECT_FALSE(integer.before(typeid(int)));
  EXPECT_TRUE(integer.before(character) || character.before(integer));
}

// CONTRACT: error:47 —— nothrow_t（struct / 构造）
TEST(ErrorStdExceptionHierarchy, NothrowTAliasIsHostEntity)
{
  EXPECT_TRUE((cxx14::is_same<cxx14::nothrow_t, std::nothrow_t>::value));

  const cxx14::nothrow_t value = cxx14::nothrow_t();
  (void)value;
}

// CONTRACT: error:48 —— nothrow 变量（同一宿主实体）
TEST(ErrorStdExceptionHierarchy, NothrowVariableIsHostEntity)
{
  const cxx14::nothrow_t &value = cxx14::nothrow;
  EXPECT_TRUE(&value == &std::nothrow);
}

// CONTRACT: error:49 —— new_handler（函数指针别名）
TEST(ErrorStdExceptionHierarchy, NewHandlerAliasIsHostEntity)
{
  EXPECT_TRUE((cxx14::is_same<cxx14::new_handler, std::new_handler>::value));

  cxx14::new_handler handler = 0;
  EXPECT_TRUE(handler == 0);
}

// CONTRACT: error:50 —— set_new_handler（同一宿主函数，返回旧处理器）
TEST(ErrorStdExceptionHierarchy, SetNewHandlerAliasIsHostEntity)
{
  // 类型同一性：同一函数签名（含返回类型）可赋给宿主函数指针。
  std::new_handler (*function)(std::new_handler) = &cxx14::set_new_handler;
  EXPECT_TRUE(function == &std::set_new_handler);

  cxx14::new_handler previous = cxx14::set_new_handler(0);
  EXPECT_TRUE(cxx14::set_new_handler(previous) == 0);
}
