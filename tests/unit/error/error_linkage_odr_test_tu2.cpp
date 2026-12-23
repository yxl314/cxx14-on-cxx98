// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// cxx14 error 模块 1.1.9 声明与链接（2-TU ODR）单元测试：辅助翻译单元。
//
// 与 error_linkage_odr_test.cpp 由 tests/CMakeLists.txt 的 `<stem>_test_*.cpp`
// 自动链接为同一测试可执行文件（不改 CMake）。本 TU 只包含公开聚合头
// <cxx14/error/error.hpp> 与标准头；函数都在 cxx14_test_error_link 命名空间，
// 主 TU 同名声明后跨 TU 取址/调用，验证内联函数、类别单例、inline 局部静态、
// 模板静态成员、默认实参、exception_ptr 与嵌套异常在 C++98 链接模型下
// 全库唯一一份定义（R2：无 static 于命名空间作用域，故跨 TU 地址可比）。

#include <cxx14/error/error.hpp>

#include <string>

namespace cxx14_test_error_link
{

// 类别单例：跨 TU 必须同一实体（inline 函数局部静态 / 头内 inline）。
const cxx14::error_category *tu2_generic_category();
const cxx14::error_category *tu2_system_category();

// 公开虚函数/成员函数的指针：跨 TU 取址一致（内联空壳 + ABI 后端分派）。
typedef const char *(cxx14::error_category::*category_name_fn)() const;
typedef ::std::string (cxx14::error_category::*category_message_fn)(int) const;

category_name_fn tu2_category_name_fn();
category_message_fn tu2_category_message_fn();

typedef int (cxx14::error_code::*error_code_value_fn)() const;
typedef const cxx14::error_category &
  (cxx14::error_code::*error_code_category_fn)() const;

error_code_value_fn tu2_error_code_value_fn();
error_code_category_fn tu2_error_code_category_fn();

// is_error_*_enum 的静态成员值/地址（integral_constant 类外定义 ODR）。
bool tu2_errc_code_trait();
bool tu2_errc_condition_trait();
bool tu2_errc_struct_condition_trait();
const bool *tu2_errc_code_trait_addr();
const bool *tu2_errc_condition_trait_addr();

// 默认实参与 make 辅助：默认 error_code() 在 system 类别、默认
// error_condition() 在 generic 类别；errc 的 make_error_code/condition 归
// generic 类别。
cxx14::error_code tu2_default_error_code();
cxx14::error_condition tu2_default_error_condition();
cxx14::error_code tu2_make_error_code(cxx14::errc::_enum __e);
cxx14::error_condition tu2_make_error_condition(cxx14::errc::_enum __e);
cxx14::error_condition tu2_condition_from_errc(cxx14::errc::_enum __e);
cxx14::system_error tu2_system_error_from_int(int __v);

// exception_ptr：跨 TU 构造、重抛、自由 swap（ADL 到 cxx14::__exception_ptr
// 的 inline swap，而不是 std::swap 泛型）、比较与安全 bool。
cxx14::exception_ptr tu2_make_exception_ptr(int __v);
void tu2_rethrow_exception_ptr(cxx14::exception_ptr __p);
void tu2_swap_exception_ptr(cxx14::exception_ptr &__a, cxx14::exception_ptr &__b);
bool tu2_exception_ptr_equal(const cxx14::exception_ptr &__a,
			     const cxx14::exception_ptr &__b);
bool tu2_exception_ptr_has_value(const cxx14::exception_ptr &__a);

// nested_exception 跨 TU 重抛：必须在 catch 上下文内 throw_with_nested，
// 否则 nested_exception() 取到的 current_exception() 为空。
int tu2_nested_flow();

// using 别名异常层级：抛 cxx14::runtime_error，宿主 std 基类跨 TU 可捕获。
void tu2_throw_runtime_error(const char *__what);

// ---------------------------------------------------------------------------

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

cxx14::exception_ptr tu2_make_exception_ptr(int __v)
{
  return cxx14::make_exception_ptr(
    cxx14::system_error(__v, cxx14::generic_category(), "tu2-ptr"));
}

void tu2_rethrow_exception_ptr(cxx14::exception_ptr __p)
{ cxx14::rethrow_exception(__p); }

void tu2_swap_exception_ptr(cxx14::exception_ptr &__a, cxx14::exception_ptr &__b)
{
  // 不写 using std::swap：直接非限定调用经 ADL 命中 cxx14::__exception_ptr::swap。
  swap(__a, __b);
}

bool tu2_exception_ptr_equal(const cxx14::exception_ptr &__a,
			     const cxx14::exception_ptr &__b)
{ return __a == __b; }

bool tu2_exception_ptr_has_value(const cxx14::exception_ptr &__a)
{
  if (__a)
    return true;
  return false;
}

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
	  // 在 catch 内调用：nested_ptr 捕获当前正处理的异常（7）。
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

} // namespace cxx14_test_error_link
