// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// error · C++14 标准模式（异常规范 / 析构 / move 对拍）。
//
// 契约：`docs/test-contract/error.md` §1 的「异常保证」列：
//   * 声明 `throw()`（A 类）：5/9/11/12/14/15/16/19/20/21/22/23/24/25/26/27 行；
//   * 声明可抛（不写 `throw()`）：19/20（`message` 分配字符串）、22/23（`message`）、
//     25（`operator<<`）、26（`system_error` 构造）、27（`__throw_*`，noreturn）。
// 对拍口径：C++14 标准模式下，逐项比较 `noexcept(expr)` 与宿主 `std` 对应表达式；
// 并用 `is_nothrow_*` / `is_constructible` / `is_assignable` trait 比较对应类型。
//
// 边界与契约说明：
//   * 安全 bool 载体（契约 #7/#17 B）：仅断言 `static_cast<bool>` / `!` 与 std 同为
//     不抛；`bool b = ec` 等 C++98 载体副作用不在此比较。
//   * exception_ptr 的成员 swap / 自由 swap：C++14 标准仅给出 NullablePointer 语义
//     （[propagation]），未规定 exception_ptr 成员 swap 或 std::swap 的 noexcept；
//     契约 #8 规定成员 swap 为 throw()、自由 swap 无异常规范。此处对成员 swap/自由
//     swap/标准通用 std::swap 分别做本库侧直接断言，不与宿主 std 对拍。
//   * `make_exception_ptr` 内部拷贝抛出（契约 #13 B）：不在此断言。
//   * 消息文本、errc→errno 映射等语义面（契约 #17/#20 B）由 `unit/error/` 既有测试覆盖。
//   * `system_error()` 默认构造与 `exception_ptr` 成员 swap 为 C++98 兼容扩展面，
//     非 C++14 标准 API → 只做本库侧直接断言，不与宿主 std 对拍。
//   * `system_error::what()` 为 [syserr.syserr.members] 强制的 noexcept 成员：本库
//     显式覆写为 throw()，此处直接断言本库侧（不把宿主 std 的标注差异当基准）。
//
// 编译标准：-std=c++14（tests/CMakeLists.txt 对 `cxx14/*/*_test.cpp` 追加源文件级
// `-std=c++14`；本目录由 CXX14_ENABLE_CXX14_TESTS 矩阵注册，见 tests/cxx14/README.md）。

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

// 用户自定义枚举（本库侧）：驱动 cxx14::error_code/error_condition 的模板构造/赋值
// （契约 #18/#22/#23）。工厂只返回 cxx14 类型，ADL 在 cxx14 模板内唯一可见。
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

} // namespace cxx14_error_spec_test

namespace std_error_spec_test
{

// 宿主 std 侧同构枚举：ADL 只可见 std 返回类型的工厂；与本库侧分开命名空间，
// 避免同一实参下两套 make_error_code 在宏/模板实参替换中产生歧义。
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

} // namespace std_error_spec_test

namespace cxx14
{

template <>
struct is_error_code_enum<cxx14_error_spec_test::code> : public true_type
{ };

template <>
struct is_error_condition_enum<cxx14_error_spec_test::cond> : public true_type
{ };

} // namespace cxx14

namespace std
{

template <>
struct is_error_code_enum<std_error_spec_test::code> : public true_type
{ };

template <>
struct is_error_condition_enum<std_error_spec_test::cond> : public true_type
{ };

} // namespace std

// 正项：双方都必须不抛（本库 throw() 声明与 std C++14 无条件 noexcept 对拍）。
#define CXX14_ERROR_SPEC_NOTHROW(ours_expr, std_expr) \
  do { \
    EXPECT_EQ(static_cast<bool>(noexcept((ours_expr))), \
              static_cast<bool>(noexcept((std_expr)))) \
      << "noexcept 对拍: " #ours_expr " vs " #std_expr; \
    EXPECT_TRUE(static_cast<bool>(noexcept((ours_expr)))) << #ours_expr; \
  } while (false)

// 负项：双方都必须可抛（不写 throw() → noexcept(expr) == false）。
#define CXX14_ERROR_SPEC_MAY_THROW(ours_expr, std_expr) \
  do { \
    EXPECT_EQ(static_cast<bool>(noexcept((ours_expr))), \
              static_cast<bool>(noexcept((std_expr)))) \
      << "noexcept 对拍: " #ours_expr " vs " #std_expr; \
    EXPECT_FALSE(static_cast<bool>(noexcept((ours_expr)))) << #ours_expr; \
  } while (false)

// 编译期 trait 对拍（值不同直接编译失败并显示两侧表达式）。
#define CXX14_ERROR_SPEC_TRAIT(ours_expr, std_expr) \
  static_assert(((ours_expr)) == ((std_expr)), \
                "trait 对拍失败: " #ours_expr " != " #std_expr)

// ── 1. 声明 throw() 的面：noexcept(expr) 与 std 一致且为 true ──
TEST(ErrorExceptionSpecCxx14, NothrowSurfaceMatchesStd)
{
  // error_code：构造/赋值/clear/value/category/default_error_condition/safe-bool/比较
  CXX14_ERROR_SPEC_NOTHROW(cxx14::error_code(), std::error_code());
  CXX14_ERROR_SPEC_NOTHROW((cxx14::error_code(1, cxx14::generic_category())),
                           (std::error_code(1, std::generic_category())));
  CXX14_ERROR_SPEC_NOTHROW(cxx14::error_code(cxx14_error_spec_test::code_value),
                           std::error_code(std_error_spec_test::code_value));
  CXX14_ERROR_SPEC_NOTHROW(std::declval<cxx14::error_code&>() =
                               std::declval<const cxx14::error_code&>(),
                           std::declval<std::error_code&>() =
                               std::declval<const std::error_code&>());
  CXX14_ERROR_SPEC_NOTHROW(std::declval<cxx14::error_code&>() =
                               cxx14_error_spec_test::code_value,
                           std::declval<std::error_code&>() =
                               std_error_spec_test::code_value);
  CXX14_ERROR_SPEC_NOTHROW(std::declval<cxx14::error_code&>().clear(),
                           std::declval<std::error_code&>().clear());
  CXX14_ERROR_SPEC_NOTHROW(std::declval<const cxx14::error_code&>().value(),
                           std::declval<const std::error_code&>().value());
  CXX14_ERROR_SPEC_NOTHROW(std::declval<const cxx14::error_code&>().category(),
                           std::declval<const std::error_code&>().category());
  CXX14_ERROR_SPEC_NOTHROW(
      std::declval<const cxx14::error_code&>().default_error_condition(),
      std::declval<const std::error_code&>().default_error_condition());
  CXX14_ERROR_SPEC_NOTHROW(
      static_cast<bool>(std::declval<const cxx14::error_code&>()),
      static_cast<bool>(std::declval<const std::error_code&>()));
  CXX14_ERROR_SPEC_NOTHROW(!std::declval<const cxx14::error_code&>(),
                           !std::declval<const std::error_code&>());
  CXX14_ERROR_SPEC_NOTHROW(
      std::declval<const cxx14::error_code&>() == std::declval<const cxx14::error_code&>(),
      std::declval<const std::error_code&>() == std::declval<const std::error_code&>());
  CXX14_ERROR_SPEC_NOTHROW(
      std::declval<const cxx14::error_code&>() != std::declval<const cxx14::error_code&>(),
      std::declval<const std::error_code&>() != std::declval<const std::error_code&>());
  CXX14_ERROR_SPEC_NOTHROW(
      std::declval<const cxx14::error_code&>() < std::declval<const cxx14::error_code&>(),
      std::declval<const std::error_code&>() < std::declval<const std::error_code&>());
  CXX14_ERROR_SPEC_NOTHROW(
      std::declval<const cxx14::error_code&>() == std::declval<const cxx14::error_condition&>(),
      std::declval<const std::error_code&>() == std::declval<const std::error_condition&>());
  CXX14_ERROR_SPEC_NOTHROW(
      std::declval<const cxx14::error_condition&>() == std::declval<const cxx14::error_code&>(),
      std::declval<const std::error_condition&>() == std::declval<const std::error_code&>());
  CXX14_ERROR_SPEC_NOTHROW(
      std::declval<const cxx14::error_code&>() != std::declval<const cxx14::error_condition&>(),
      std::declval<const std::error_code&>() != std::declval<const std::error_condition&>());
  CXX14_ERROR_SPEC_NOTHROW(
      std::declval<const cxx14::error_condition&>() != std::declval<const cxx14::error_code&>(),
      std::declval<const std::error_condition&>() != std::declval<const std::error_code&>());

  // error_condition：同 error_code（无 operator<<）
  CXX14_ERROR_SPEC_NOTHROW(cxx14::error_condition(), std::error_condition());
  CXX14_ERROR_SPEC_NOTHROW((cxx14::error_condition(1, cxx14::generic_category())),
                           (std::error_condition(1, std::generic_category())));
  CXX14_ERROR_SPEC_NOTHROW(cxx14::error_condition(cxx14::errc::invalid_argument),
                           std::error_condition(std::errc::invalid_argument));
  CXX14_ERROR_SPEC_NOTHROW(cxx14::error_condition(cxx14_error_spec_test::cond_value),
                           std::error_condition(std_error_spec_test::cond_value));
  CXX14_ERROR_SPEC_NOTHROW(std::declval<cxx14::error_condition&>() =
                               std::declval<const cxx14::error_condition&>(),
                           std::declval<std::error_condition&>() =
                               std::declval<const std::error_condition&>());
  CXX14_ERROR_SPEC_NOTHROW(std::declval<cxx14::error_condition&>() =
                               cxx14::errc::invalid_argument,
                           std::declval<std::error_condition&>() =
                               std::errc::invalid_argument);
  CXX14_ERROR_SPEC_NOTHROW(std::declval<cxx14::error_condition&>() =
                               cxx14_error_spec_test::cond_value,
                           std::declval<std::error_condition&>() =
                               std_error_spec_test::cond_value);
  CXX14_ERROR_SPEC_NOTHROW(std::declval<cxx14::error_condition&>().clear(),
                           std::declval<std::error_condition&>().clear());
  CXX14_ERROR_SPEC_NOTHROW(std::declval<const cxx14::error_condition&>().value(),
                           std::declval<const std::error_condition&>().value());
  CXX14_ERROR_SPEC_NOTHROW(std::declval<const cxx14::error_condition&>().category(),
                           std::declval<const std::error_condition&>().category());
  CXX14_ERROR_SPEC_NOTHROW(
      static_cast<bool>(std::declval<const cxx14::error_condition&>()),
      static_cast<bool>(std::declval<const std::error_condition&>()));
  CXX14_ERROR_SPEC_NOTHROW(!std::declval<const cxx14::error_condition&>(),
                           !std::declval<const std::error_condition&>());
  CXX14_ERROR_SPEC_NOTHROW(
      std::declval<const cxx14::error_condition&>() ==
          std::declval<const cxx14::error_condition&>(),
      std::declval<const std::error_condition&>() ==
          std::declval<const std::error_condition&>());
  CXX14_ERROR_SPEC_NOTHROW(
      std::declval<const cxx14::error_condition&>() !=
          std::declval<const cxx14::error_condition&>(),
      std::declval<const std::error_condition&>() !=
          std::declval<const std::error_condition&>());
  CXX14_ERROR_SPEC_NOTHROW(
      std::declval<const cxx14::error_condition&>() <
          std::declval<const cxx14::error_condition&>(),
      std::declval<const std::error_condition&>() <
          std::declval<const std::error_condition&>());

  // error_category：name / default_error_condition / equivalent / 比较均 throw()；
  // 仅 message 可抛（见下一 TEST）
  CXX14_ERROR_SPEC_NOTHROW(std::declval<const cxx14::error_category&>().name(),
                           std::declval<const std::error_category&>().name());
  CXX14_ERROR_SPEC_NOTHROW(
      std::declval<const cxx14::error_category&>().default_error_condition(0),
      std::declval<const std::error_category&>().default_error_condition(0));
  CXX14_ERROR_SPEC_NOTHROW(
      std::declval<const cxx14::error_category&>().equivalent(
          0, std::declval<const cxx14::error_condition&>()),
      std::declval<const std::error_category&>().equivalent(
          0, std::declval<const std::error_condition&>()));
  CXX14_ERROR_SPEC_NOTHROW(
      std::declval<const cxx14::error_category&>().equivalent(
          std::declval<const cxx14::error_code&>(), 0),
      std::declval<const std::error_category&>().equivalent(
          std::declval<const std::error_code&>(), 0));
  CXX14_ERROR_SPEC_NOTHROW(
      std::declval<const cxx14::error_category&>() < std::declval<const cxx14::error_category&>(),
      std::declval<const std::error_category&>() < std::declval<const std::error_category&>());
  CXX14_ERROR_SPEC_NOTHROW(
      std::declval<const cxx14::error_category&>() == std::declval<const cxx14::error_category&>(),
      std::declval<const std::error_category&>() == std::declval<const std::error_category&>());
  CXX14_ERROR_SPEC_NOTHROW(
      std::declval<const cxx14::error_category&>() != std::declval<const cxx14::error_category&>(),
      std::declval<const std::error_category&>() != std::declval<const std::error_category&>());
  CXX14_ERROR_SPEC_NOTHROW(cxx14::generic_category(), std::generic_category());
  CXX14_ERROR_SPEC_NOTHROW(cxx14::system_category(), std::system_category());
  CXX14_ERROR_SPEC_NOTHROW(cxx14::make_error_code(cxx14::errc::invalid_argument),
                           std::make_error_code(std::errc::invalid_argument));
  CXX14_ERROR_SPEC_NOTHROW(cxx14::make_error_condition(cxx14::errc::invalid_argument),
                           std::make_error_condition(std::errc::invalid_argument));

  // system_error：析构/code()/what() 不抛；构造可抛（见下一 TEST）
  CXX14_ERROR_SPEC_NOTHROW(std::declval<const cxx14::system_error&>().code(),
                           std::declval<const std::system_error&>().code());
  // [syserr.syserr.members]：system_error::what() 必须为 const noexcept（C++14
  // 标准强制）。本库显式覆写并转发 runtime_error::what()；直接断言本库侧，
  // 避免把宿主 std 对 what() 的标注差异当作对拍基准。
  EXPECT_TRUE(noexcept(std::declval<const cxx14::system_error&>().what()))
      << "cxx14::system_error::what() 应为无条件 noexcept";
  CXX14_ERROR_SPEC_NOTHROW(std::declval<cxx14::system_error&>().~system_error(),
                           std::declval<std::system_error&>().~system_error());

  // exception_ptr：public throw() 面（默认/拷贝/移动构造、拷贝/移动赋值、析构、成员
  // swap、operator!/bool、==/!=、空指针比较、type 扩展、current_exception、
  // make_exception_ptr）
  CXX14_ERROR_SPEC_NOTHROW(cxx14::exception_ptr(), std::exception_ptr());
  CXX14_ERROR_SPEC_NOTHROW(cxx14::exception_ptr(std::declval<const cxx14::exception_ptr&>()),
                           std::exception_ptr(std::declval<const std::exception_ptr&>()));
  CXX14_ERROR_SPEC_NOTHROW(cxx14::exception_ptr(std::declval<cxx14::exception_ptr&&>()),
                           std::exception_ptr(std::declval<std::exception_ptr&&>()));
  CXX14_ERROR_SPEC_NOTHROW(cxx14::exception_ptr(nullptr), std::exception_ptr(nullptr));
  CXX14_ERROR_SPEC_NOTHROW(std::declval<cxx14::exception_ptr&>() =
                               std::declval<const cxx14::exception_ptr&>(),
                           std::declval<std::exception_ptr&>() =
                               std::declval<const std::exception_ptr&>());
  CXX14_ERROR_SPEC_NOTHROW(std::declval<cxx14::exception_ptr&>() =
                               std::declval<cxx14::exception_ptr&&>(),
                           std::declval<std::exception_ptr&>() =
                               std::declval<std::exception_ptr&&>());
  CXX14_ERROR_SPEC_NOTHROW(std::declval<cxx14::exception_ptr&>().~exception_ptr(),
                           std::declval<std::exception_ptr&>().~exception_ptr());
  // cxx14::exception_ptr 成员 swap 为契约 #8 的 throw() 面（C++14 标准未规定
  // exception_ptr 成员 swap）→ 直接断言本库侧。
  EXPECT_TRUE(noexcept(std::declval<cxx14::exception_ptr&>().swap(
      std::declval<cxx14::exception_ptr&>())))
      << "cxx14::exception_ptr 成员 swap 应为无条件 noexcept";
  // 标准通用 std::swap 的异常规范为条件 noexcept：本库 exception_ptr 的拷贝/移动
  // 构造与赋值均 throw() → 标准通用 std::swap 在本库类型上为 noexcept。
  EXPECT_TRUE(noexcept(std::swap(std::declval<cxx14::exception_ptr&>(),
                                 std::declval<cxx14::exception_ptr&>())))
      << "std::swap(cxx14::exception_ptr&, cxx14::exception_ptr&) 应为 noexcept";
  CXX14_ERROR_SPEC_NOTHROW(!std::declval<const cxx14::exception_ptr&>(),
                           !std::declval<const std::exception_ptr&>());
  CXX14_ERROR_SPEC_NOTHROW(
      static_cast<bool>(std::declval<const cxx14::exception_ptr&>()),
      static_cast<bool>(std::declval<const std::exception_ptr&>()));
  CXX14_ERROR_SPEC_NOTHROW(
      std::declval<const cxx14::exception_ptr&>() == std::declval<const cxx14::exception_ptr&>(),
      std::declval<const std::exception_ptr&>() == std::declval<const std::exception_ptr&>());
  CXX14_ERROR_SPEC_NOTHROW(
      std::declval<const cxx14::exception_ptr&>() != std::declval<const cxx14::exception_ptr&>(),
      std::declval<const std::exception_ptr&>() != std::declval<const std::exception_ptr&>());
  CXX14_ERROR_SPEC_NOTHROW(
      std::declval<const cxx14::exception_ptr&>() == nullptr,
      std::declval<const std::exception_ptr&>() == nullptr);
  CXX14_ERROR_SPEC_NOTHROW(
      nullptr == std::declval<const cxx14::exception_ptr&>(),
      nullptr == std::declval<const std::exception_ptr&>());
  CXX14_ERROR_SPEC_NOTHROW(
      std::declval<const cxx14::exception_ptr&>() != nullptr,
      std::declval<const std::exception_ptr&>() != nullptr);
  CXX14_ERROR_SPEC_NOTHROW(
      nullptr != std::declval<const cxx14::exception_ptr&>(),
      nullptr != std::declval<const std::exception_ptr&>());
  CXX14_ERROR_SPEC_NOTHROW(cxx14::current_exception(), std::current_exception());
  CXX14_ERROR_SPEC_NOTHROW(cxx14::make_exception_ptr(1), std::make_exception_ptr(1));

  // nested_exception：默认/拷贝构造、拷贝赋值、析构、nested_ptr 不抛；
  // throw_with_nested/rethrow_if_nested/rethrow_nested 可抛（见下一 TEST）
  CXX14_ERROR_SPEC_NOTHROW(cxx14::nested_exception(), std::nested_exception());
  CXX14_ERROR_SPEC_NOTHROW(
      cxx14::nested_exception(std::declval<const cxx14::nested_exception&>()),
      std::nested_exception(std::declval<const std::nested_exception&>()));
  CXX14_ERROR_SPEC_NOTHROW(
      std::declval<cxx14::nested_exception&>() =
          std::declval<const cxx14::nested_exception&>(),
      std::declval<std::nested_exception&>() =
          std::declval<const std::nested_exception&>());
  CXX14_ERROR_SPEC_NOTHROW(std::declval<cxx14::nested_exception&>().~nested_exception(),
                           std::declval<std::nested_exception&>().~nested_exception());
  CXX14_ERROR_SPEC_NOTHROW(std::declval<const cxx14::nested_exception&>().nested_ptr(),
                           std::declval<const std::nested_exception&>().nested_ptr());

  // error 模块扩展（std 无对应公开等价物，只断言本库声明 throw()）：
  // exception_ptr 的 CXX14_EXCEPTION_TYPE_CXA 与 void* 空值比较（契约 #7/#10）
  EXPECT_TRUE(noexcept(std::declval<const cxx14::exception_ptr&>().CXX14_EXCEPTION_TYPE_CXA()));
  EXPECT_TRUE(noexcept(std::declval<const cxx14::exception_ptr&>() == (void *)0));
  EXPECT_TRUE(noexcept(std::declval<const cxx14::exception_ptr&>() != (void *)0));
  EXPECT_TRUE(noexcept((void *)0 == std::declval<const cxx14::exception_ptr&>()));
  EXPECT_TRUE(noexcept((void *)0 != std::declval<const cxx14::exception_ptr&>()));
}

// ── 2. 未声明 throw() 的面：noexcept(expr) 与 std 一致且为 false ──
TEST(ErrorExceptionSpecCxx14, MayThrowSurfaceMatchesStd)
{
  // 分配/输出/可抛构造面：message 与 operator<< 均可抛
  CXX14_ERROR_SPEC_MAY_THROW(std::declval<const cxx14::error_code&>().message(),
                             std::declval<const std::error_code&>().message());
  CXX14_ERROR_SPEC_MAY_THROW(std::declval<const cxx14::error_condition&>().message(),
                             std::declval<const std::error_condition&>().message());
  CXX14_ERROR_SPEC_MAY_THROW(std::declval<const cxx14::error_category&>().message(0),
                             std::declval<const std::error_category&>().message(0));
  CXX14_ERROR_SPEC_MAY_THROW(
      std::declval<std::ostream&>() << std::declval<const cxx14::error_code&>(),
      std::declval<std::ostream&>() << std::declval<const std::error_code&>());

  // system_error 构造（消息拼接/字符串拷贝可抛）
  // cxx14::system_error() 默认构造为 C++98 兼容扩展且可抛；C++14 标准未提供
  // system_error 默认构造 → 只断言本库侧。
  EXPECT_FALSE(noexcept(cxx14::system_error()))
      << "cxx14::system_error 默认构造应可抛（不标 throw()）";
  CXX14_ERROR_SPEC_MAY_THROW(cxx14::system_error(cxx14::error_code()),
                             std::system_error(std::error_code()));
  CXX14_ERROR_SPEC_MAY_THROW(cxx14::system_error(cxx14::error_code(), "x"),
                             std::system_error(std::error_code(), "x"));
  CXX14_ERROR_SPEC_MAY_THROW(
      cxx14::system_error(cxx14::error_code(), std::declval<const std::string&>()),
      std::system_error(std::error_code(), std::declval<const std::string&>()));
  CXX14_ERROR_SPEC_MAY_THROW((cxx14::system_error(1, cxx14::generic_category())),
                             (std::system_error(1, std::generic_category())));
  CXX14_ERROR_SPEC_MAY_THROW((cxx14::system_error(1, cxx14::generic_category(), "x")),
                             (std::system_error(1, std::generic_category(), "x")));

  // exception_ptr / nested_exception 的可抛面（契约 #11/#12/#14/#15/#16）
  CXX14_ERROR_SPEC_MAY_THROW(cxx14::rethrow_exception(std::declval<cxx14::exception_ptr>()),
                             std::rethrow_exception(std::declval<std::exception_ptr>()));
  CXX14_ERROR_SPEC_MAY_THROW(std::declval<const cxx14::nested_exception&>().rethrow_nested(),
                             std::declval<const std::nested_exception&>().rethrow_nested());
  CXX14_ERROR_SPEC_MAY_THROW(
      cxx14::throw_with_nested(std::declval<const std::runtime_error&>()),
      std::throw_with_nested(std::declval<const std::runtime_error&>()));
  CXX14_ERROR_SPEC_MAY_THROW(
      cxx14::rethrow_if_nested(std::declval<const std::runtime_error&>()),
      std::rethrow_if_nested(std::declval<const std::runtime_error&>()));

  // ADL 自由 swap（契约 #8）：本库 `cxx14::__exception_ptr::swap` 无 throw()/noexcept；
  // C++14 标准未规定 exception_ptr 自由 swap 的 noexcept（参见 [propagation]）。
  using std::swap;
  EXPECT_FALSE(noexcept(swap(std::declval<cxx14::exception_ptr&>(),
                             std::declval<cxx14::exception_ptr&>())))
      << "cxx14::__exception_ptr::swap 不应声明 throw()";

  // 公开的 __throw_* 助手（契约 #27）：noreturn 但未声明 throw()（可抛）
  EXPECT_FALSE(noexcept(cxx14::__throw_system_error(1)));
  EXPECT_FALSE(noexcept(cxx14::__throw_runtime_error("x")));
  EXPECT_FALSE(noexcept(cxx14::__throw_invalid_argument("x")));
  EXPECT_FALSE(noexcept(cxx14::__throw_out_of_range("x")));
  EXPECT_FALSE(noexcept(cxx14::__throw_logic_error("x")));
}

// ── 3. 析构 / move / copy / 构造 trait 与宿主 std 同值（编译期） ──
TEST(ErrorExceptionSpecCxx14, TraitParityWithHostStd)
{
  // error_code：标量成员 + 用户声明构造/模板赋值 → 拷贝/移动均隐式 noexcept
  CXX14_ERROR_SPEC_TRAIT((std::is_nothrow_default_constructible<cxx14::error_code>::value),
                         (std::is_nothrow_default_constructible<std::error_code>::value));
  CXX14_ERROR_SPEC_TRAIT((std::is_nothrow_copy_constructible<cxx14::error_code>::value),
                         (std::is_nothrow_copy_constructible<std::error_code>::value));
  CXX14_ERROR_SPEC_TRAIT((std::is_nothrow_move_constructible<cxx14::error_code>::value),
                         (std::is_nothrow_move_constructible<std::error_code>::value));
  CXX14_ERROR_SPEC_TRAIT((std::is_nothrow_copy_assignable<cxx14::error_code>::value),
                         (std::is_nothrow_copy_assignable<std::error_code>::value));
  CXX14_ERROR_SPEC_TRAIT((std::is_nothrow_move_assignable<cxx14::error_code>::value),
                         (std::is_nothrow_move_assignable<std::error_code>::value));
  CXX14_ERROR_SPEC_TRAIT((std::is_nothrow_destructible<cxx14::error_code>::value),
                         (std::is_nothrow_destructible<std::error_code>::value));
  CXX14_ERROR_SPEC_TRAIT(
      (std::is_nothrow_constructible<cxx14::error_code, int,
                                     const cxx14::error_category&>::value),
      (std::is_nothrow_constructible<std::error_code, int,
                                     const std::error_category&>::value));
  CXX14_ERROR_SPEC_TRAIT(
      (std::is_nothrow_constructible<cxx14::error_code,
                                     cxx14_error_spec_test::code>::value),
      (std::is_nothrow_constructible<std::error_code,
                                     std_error_spec_test::code>::value));
  CXX14_ERROR_SPEC_TRAIT(
      (std::is_nothrow_assignable<cxx14::error_code&,
                                  cxx14_error_spec_test::code>::value),
      (std::is_nothrow_assignable<std::error_code&,
                                  std_error_spec_test::code>::value));

  // error_condition：同 error_code；errc 条件枚举驱动模板构造/赋值
  CXX14_ERROR_SPEC_TRAIT((std::is_nothrow_default_constructible<cxx14::error_condition>::value),
                         (std::is_nothrow_default_constructible<std::error_condition>::value));
  CXX14_ERROR_SPEC_TRAIT((std::is_nothrow_copy_constructible<cxx14::error_condition>::value),
                         (std::is_nothrow_copy_constructible<std::error_condition>::value));
  CXX14_ERROR_SPEC_TRAIT((std::is_nothrow_move_constructible<cxx14::error_condition>::value),
                         (std::is_nothrow_move_constructible<std::error_condition>::value));
  CXX14_ERROR_SPEC_TRAIT((std::is_nothrow_copy_assignable<cxx14::error_condition>::value),
                         (std::is_nothrow_copy_assignable<std::error_condition>::value));
  CXX14_ERROR_SPEC_TRAIT((std::is_nothrow_move_assignable<cxx14::error_condition>::value),
                         (std::is_nothrow_move_assignable<std::error_condition>::value));
  CXX14_ERROR_SPEC_TRAIT((std::is_nothrow_destructible<cxx14::error_condition>::value),
                         (std::is_nothrow_destructible<std::error_condition>::value));
  CXX14_ERROR_SPEC_TRAIT(
      (std::is_nothrow_constructible<cxx14::error_condition, int,
                                     const cxx14::error_category&>::value),
      (std::is_nothrow_constructible<std::error_condition, int,
                                     const std::error_category&>::value));
  CXX14_ERROR_SPEC_TRAIT(
      (std::is_nothrow_constructible<cxx14::error_condition,
                                     cxx14::errc::_enum>::value),
      (std::is_nothrow_constructible<std::error_condition, std::errc>::value));
  CXX14_ERROR_SPEC_TRAIT(
      (std::is_nothrow_assignable<cxx14::error_condition&,
                                  cxx14::errc::_enum>::value),
      (std::is_nothrow_assignable<std::error_condition&, std::errc>::value));
  CXX14_ERROR_SPEC_TRAIT(
      (std::is_nothrow_constructible<cxx14::error_condition,
                                     cxx14_error_spec_test::cond>::value),
      (std::is_nothrow_constructible<std::error_condition,
                                     std_error_spec_test::cond>::value));

  // 枚举 trait 可观察值（契约 #18 A；errc 的 scoped-enum 模拟面另见 #17 B）
  CXX14_ERROR_SPEC_TRAIT((cxx14::is_error_code_enum<cxx14::errc>::value),
                         (std::is_error_code_enum<std::errc>::value));
  CXX14_ERROR_SPEC_TRAIT((cxx14::is_error_condition_enum<cxx14::errc>::value),
                         (std::is_error_condition_enum<std::errc>::value));
  CXX14_ERROR_SPEC_TRAIT(
      (cxx14::is_error_code_enum<cxx14_error_spec_test::code>::value),
      (std::is_error_code_enum<std_error_spec_test::code>::value));
  CXX14_ERROR_SPEC_TRAIT(
      (cxx14::is_error_condition_enum<cxx14_error_spec_test::cond>::value),
      (std::is_error_condition_enum<std_error_spec_test::cond>::value));
  CXX14_ERROR_SPEC_TRAIT((cxx14::is_error_code_enum<int>::value),
                         (std::is_error_code_enum<int>::value));
  // errc 的 struct 模拟（B #17）：`errc::_enum` 扩展特化仅本库存在，不比较 std
  static_assert(cxx14::is_error_condition_enum<cxx14::errc::_enum>::value,
                "errc::_enum 必须为 error_condition 枚举（scoped-enum 模拟）");
  static_assert(!cxx14::is_error_code_enum<cxx14::errc::_enum>::value,
                "errc::_enum 不得为 error_code 枚举（C++14 [syserr.errcode.enum]）");

  // error_category：抽象基类，析构 noexcept、不可拷贝（契约 #19）
  CXX14_ERROR_SPEC_TRAIT((std::is_nothrow_destructible<cxx14::error_category>::value),
                         (std::is_nothrow_destructible<std::error_category>::value));
  CXX14_ERROR_SPEC_TRAIT((std::is_copy_constructible<cxx14::error_category>::value),
                         (std::is_copy_constructible<std::error_category>::value));
  CXX14_ERROR_SPEC_TRAIT((std::is_copy_assignable<cxx14::error_category>::value),
                         (std::is_copy_assignable<std::error_category>::value));

  // system_error：虚析构 noexcept；构造/拷贝/移动均非 noexcept（基类 runtime_error
  // 字符串拷贝可抛，且虚析构抑制隐式 move → 右值经拷贝构造）
  CXX14_ERROR_SPEC_TRAIT((std::is_nothrow_destructible<cxx14::system_error>::value),
                         (std::is_nothrow_destructible<std::system_error>::value));
  CXX14_ERROR_SPEC_TRAIT((std::is_nothrow_default_constructible<cxx14::system_error>::value),
                         (std::is_nothrow_default_constructible<std::system_error>::value));
  CXX14_ERROR_SPEC_TRAIT((std::is_constructible<cxx14::system_error, cxx14::error_code>::value),
                         (std::is_constructible<std::system_error, std::error_code>::value));
  CXX14_ERROR_SPEC_TRAIT(
      (std::is_constructible<cxx14::system_error, cxx14::error_code, const char*>::value),
      (std::is_constructible<std::system_error, std::error_code, const char*>::value));
  CXX14_ERROR_SPEC_TRAIT(
      (std::is_nothrow_constructible<cxx14::system_error, cxx14::error_code, const char*>::value),
      (std::is_nothrow_constructible<std::system_error, std::error_code, const char*>::value));
  CXX14_ERROR_SPEC_TRAIT(
      (std::is_constructible<cxx14::system_error, int,
                             const cxx14::error_category&>::value),
      (std::is_constructible<std::system_error, int,
                             const std::error_category&>::value));
  CXX14_ERROR_SPEC_TRAIT(
      (std::is_nothrow_constructible<cxx14::system_error, int,
                                     const cxx14::error_category&>::value),
      (std::is_nothrow_constructible<std::system_error, int,
                                     const std::error_category&>::value));
  CXX14_ERROR_SPEC_TRAIT((std::is_nothrow_copy_constructible<cxx14::system_error>::value),
                         (std::is_nothrow_copy_constructible<std::system_error>::value));
  CXX14_ERROR_SPEC_TRAIT((std::is_nothrow_move_constructible<cxx14::system_error>::value),
                         (std::is_nothrow_move_constructible<std::system_error>::value));
  CXX14_ERROR_SPEC_TRAIT((std::is_nothrow_copy_assignable<cxx14::system_error>::value),
                         (std::is_nothrow_copy_assignable<std::system_error>::value));
  CXX14_ERROR_SPEC_TRAIT((std::is_nothrow_move_assignable<cxx14::system_error>::value),
                         (std::is_nothrow_move_assignable<std::system_error>::value));

  // exception_ptr：C++14 模式 move 绑定到 throw() 的拷贝/赋值（源不搬空 → 1.1.2 P1-1 B），
  // noexcept trait 与 std 同值
  CXX14_ERROR_SPEC_TRAIT((std::is_nothrow_default_constructible<cxx14::exception_ptr>::value),
                         (std::is_nothrow_default_constructible<std::exception_ptr>::value));
  CXX14_ERROR_SPEC_TRAIT((std::is_nothrow_copy_constructible<cxx14::exception_ptr>::value),
                         (std::is_nothrow_copy_constructible<std::exception_ptr>::value));
  CXX14_ERROR_SPEC_TRAIT((std::is_nothrow_move_constructible<cxx14::exception_ptr>::value),
                         (std::is_nothrow_move_constructible<std::exception_ptr>::value));
  CXX14_ERROR_SPEC_TRAIT((std::is_nothrow_copy_assignable<cxx14::exception_ptr>::value),
                         (std::is_nothrow_copy_assignable<std::exception_ptr>::value));
  CXX14_ERROR_SPEC_TRAIT((std::is_nothrow_move_assignable<cxx14::exception_ptr>::value),
                         (std::is_nothrow_move_assignable<std::exception_ptr>::value));
  CXX14_ERROR_SPEC_TRAIT((std::is_nothrow_destructible<cxx14::exception_ptr>::value),
                         (std::is_nothrow_destructible<std::exception_ptr>::value));
  CXX14_ERROR_SPEC_TRAIT(
      (std::is_nothrow_constructible<cxx14::exception_ptr, std::nullptr_t>::value),
      (std::is_nothrow_constructible<std::exception_ptr, std::nullptr_t>::value));

  // nested_exception：默认/拷贝/赋值/析构均 noexcept；无 move 成员 → 右值绑定 noexcept
  // 拷贝；rethrow_nested 非 noexcept
  CXX14_ERROR_SPEC_TRAIT((std::is_nothrow_default_constructible<cxx14::nested_exception>::value),
                         (std::is_nothrow_default_constructible<std::nested_exception>::value));
  CXX14_ERROR_SPEC_TRAIT((std::is_nothrow_copy_constructible<cxx14::nested_exception>::value),
                         (std::is_nothrow_copy_constructible<std::nested_exception>::value));
  CXX14_ERROR_SPEC_TRAIT((std::is_nothrow_move_constructible<cxx14::nested_exception>::value),
                         (std::is_nothrow_move_constructible<std::nested_exception>::value));
  CXX14_ERROR_SPEC_TRAIT((std::is_nothrow_copy_assignable<cxx14::nested_exception>::value),
                         (std::is_nothrow_copy_assignable<std::nested_exception>::value));
  CXX14_ERROR_SPEC_TRAIT((std::is_nothrow_move_assignable<cxx14::nested_exception>::value),
                         (std::is_nothrow_move_assignable<std::nested_exception>::value));
  CXX14_ERROR_SPEC_TRAIT((std::is_nothrow_destructible<cxx14::nested_exception>::value),
                         (std::is_nothrow_destructible<std::nested_exception>::value));

  // 显式运行期断言：保证本 TEST 在 -O0..-O2 下都有断言执行
  EXPECT_TRUE((std::is_nothrow_move_constructible<cxx14::exception_ptr>::value));
  EXPECT_TRUE((std::is_nothrow_destructible<cxx14::system_error>::value));
  EXPECT_TRUE((std::is_nothrow_copy_assignable<cxx14::nested_exception>::value));
  EXPECT_FALSE((std::is_nothrow_default_constructible<cxx14::system_error>::value));
}

// ── 4. 运行期语义：按声明规范工作（可抛面抛出被捕获、throw() 面不抛且结果正确） ──
TEST(ErrorExceptionSpecCxx14, RuntimeSemanticsUnderDeclaredSpecs)
{
  // error_code / error_condition：构造、比较、消息、单例、排序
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

  // operator<<：文本与 std 同形（category:value）
  std::ostringstream ours_os;
  ours_os << ec;
  std::ostringstream std_os;
  std_os << std::error_code(EINVAL, std::generic_category());
  EXPECT_EQ(std_os.str(), ours_os.str());

  // generic/system 单例与比较/排序（契约 #19/#20）
  const cxx14::error_category &g = cxx14::generic_category();
  const cxx14::error_category &s = cxx14::system_category();
  EXPECT_EQ(&g, &cxx14::generic_category());
  EXPECT_EQ(&s, &cxx14::system_category());
  const cxx14::error_category &g_alias = g;
  EXPECT_TRUE(g == g_alias);
  EXPECT_FALSE(g != g_alias);
  EXPECT_TRUE(g != s);
  EXPECT_NE(g < s, s < g);

  // 用户自定义枚举 → error_code/error_condition 模板构造与赋值（契约 #18/#22/#23）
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

  // 直接构造 error_code(int, category) 与 default_error_condition
  const cxx14::error_code manual(77, cxx14::generic_category());
  EXPECT_EQ(77, manual.value());
  EXPECT_STREQ("generic", manual.category().name());
  EXPECT_EQ(cxx14::error_condition(77, cxx14::generic_category()),
            manual.default_error_condition());

  // system_error：可抛构造抛出后被 catch 捕获，code()/what() 正确（契约 #26）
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

  // __throw_system_error：抛携带 system_category 的 system_error（契约 #27）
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

  // 公开 throw 助手：按声明抛对应标准异常，可被捕获（契约 #27）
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

  // exception_ptr：空值/safe-bool/null 比较/类型/拷贝/赋值/成员 swap/ADL 自由 swap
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
  // swap 后：copied 持有旧 other，other 持有旧 copied（与 ep 同一异常对象）
  EXPECT_TRUE(copied != other);
  EXPECT_TRUE(copied != ep);
  EXPECT_TRUE(other == ep);
  EXPECT_TRUE(copied != nullptr);
  EXPECT_TRUE(other != nullptr);

  // ADL 自由 swap（契约 #8）：非成员自由 swap 可见并交换身份（含自 unit C++98
  // 用例迁移的精确身份断言）。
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

  // current_exception / rethrow_exception：捕获后重抛保留类型与消息（契约 #11/#12）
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

  // nested_exception / throw_with_nested / rethrow_if_nested / rethrow_nested
  // （契约 #14/#15/#16）
  cxx14::nested_exception empty_nested;
  EXPECT_FALSE(static_cast<bool>(empty_nested.nested_ptr()));
  cxx14::nested_exception copied_nested(empty_nested);
  cxx14::nested_exception assigned_nested;
  assigned_nested = copied_nested;
  EXPECT_FALSE(static_cast<bool>(assigned_nested.nested_ptr()));

  // nested_exception 默认构造在 catch 处理器内调用 current_exception() 捕获"当前
  // 正在处理的异常"（C++14 [except.nested] 语义）；throw_with_nested 按 std
  // 契约在 catch 内调用，把 inner 嵌套进 outer。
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

#undef CXX14_ERROR_SPEC_NOTHROW
#undef CXX14_ERROR_SPEC_MAY_THROW
#undef CXX14_ERROR_SPEC_TRAIT

// ── 5. 别名同一性：C++14 std 对拍（C++98 单元测试中的 std 实体断言迁入本档） ──
TEST(ErrorExceptionSpecCxx14, AliasIdentityMatchesHostStd)
{
  static_assert(std::is_same<cxx14::exception, std::exception>::value,
                "cxx14::exception 应为 std::exception 别名");
  static_assert(std::is_same<cxx14::bad_exception, std::bad_exception>::value,
                "cxx14::bad_exception 应为 std::bad_exception 别名");
  static_assert(std::is_same<cxx14::type_info, std::type_info>::value,
                "cxx14::type_info 应为 std::type_info 别名");
  static_assert(std::is_same<cxx14::nothrow_t, std::nothrow_t>::value,
                "cxx14::nothrow_t 应为 std::nothrow_t 别名");
  static_assert(std::is_same<cxx14::new_handler, std::new_handler>::value,
                "cxx14::new_handler 应为 std::new_handler 别名");
  static_assert(std::is_same<cxx14::terminate_handler, std::terminate_handler>::value,
                "cxx14::terminate_handler 应为 std::terminate_handler 别名");
  static_assert(std::is_base_of<std::exception, cxx14::system_error>::value,
                "cxx14::system_error 应派生自 std::exception（经 runtime_error）");
  static_assert(std::is_base_of<std::runtime_error, cxx14::system_error>::value,
                "cxx14::system_error 应派生自 std::runtime_error");
  EXPECT_TRUE((std::is_same<cxx14::exception, std::exception>::value));
  EXPECT_TRUE((std::is_base_of<std::exception, cxx14::system_error>::value));
}
