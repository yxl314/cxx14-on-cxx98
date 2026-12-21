// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// error · C++14 标准模式测试（1.1.6 constexpr / auto / 返回类型审计）
//
// 1.1.6 审计结论（证据见 docs/验证/1.1.6/error.md）：
//   * constexpr：C++14 参考头中 error 模块唯一的 constexpr 项是
//     `constexpr error_category() noexcept`（[syserr.errcat.overview]/1；
//     GCC 6.4 `<system_error>` 与宿主 libstdc++ 均如此）。1.1.5 及之前本库
//     `error_category()` 缺 constexpr，导致按标准写的派生类别
//     `constexpr my_category() : error_category() {}` 编译失败（P0，1.1.6 已
//     经 `CXX14_DETAIL_CONSTEXPR` 恢复，C++98/11 展开为空）；exception_ptr/
//     nested_exception/error_code/error_condition/system_error/throw 助手均
//     无 constexpr（标准与参考实现一致）。
//   * auto / 返回类型：三头无 auto / decltype(auto) / 尾置返回类型；返回类型
//     全部显式声明且与 C++14 标准及 GCC 6.4 一致：category 单例与
//     `error_code::category()` 返回 `const error_category&`、`code()` 返回
//     `const error_code&`、`message()` 返回 `::std::string`、`what()` 返回
//     `const char*`、`CXX14_EXCEPTION_TYPE_CXA()` 返回 `const ::std::type_info*`、
//     `current_exception()/make_exception_ptr()/nested_ptr()` 返回
//     `exception_ptr`、比较/`operator!`/安全 bool 转换返回 `bool`/成员指针载体、
//     `operator<<` 返回流引用、`__throw_*` 与 `rethrow_*`/`throw_with_nested`/
//     `rethrow_if_nested` 返回 `void`；无引用/void/代理返回错位。
//   * 派生 constexpr 类别的可观察边界：`error_category` 有虚析构，故
//     `is_literal_type` 为 false（与宿主 `std::error_category` 同值），不能
//     声明 constexpr 类别对象；本 TU 以「派生类别 constexpr 构造合法 + 编译期
//     可求值性」锁定 P0 修复，运行期对拍虚拟分派与比较语义。
//
// 本 TU 锁定上述结论：
//   * 编译期：派生 constexpr 类别构造（P0 证据）、trait 与 std 对拍、返回类型
//     精确断言、`decltype` 成员函数指针/调用表达式、`decltype(auto)` 与尾置
//     返回类型推导、`errc` 常量 constexpr 值。
//   * 运行期：以 auto / decltype(auto) 接收各结果并与宿主 std 逐值对拍；类别
//     默认实现（default_error_condition/equivalent/比较）、error_code/
//     error_condition、operator<<、system_error、exception_ptr/nested 族与
//     `__throw_*` 返回行为。
//
// 对拍口径：标准强制项与 std 同值；`message()` 文本（契约 #20 B）只做本库
// 自洽与非空断言，不跨实现比文本；`error_category::operator<` 的次序（契约
// #19 边界：指针序、标准 unspecified）只断言严格弱序，不比对具体方向；
// `system_category().default_error_condition` 恒 generic 属本库实现定义选择
// （契约 §7.6），只断言本库侧，不与宿主 std 对拍。
// 分类行来源：docs/test-contract/error.md §1（A/B 行 #11–#27 等）。
//
// 编译标准：-std=c++14（tests/CMakeLists.txt 对 `cxx14/*/*_test.cpp` 追加源文件级
// `-std=c++14`；旧编译器不注册本目录，见 tests/cxx14/README.md）。只经公开聚合头。

#include <cxx14/error/error.hpp>

#include <gtest/gtest.h>

#include <cerrno>
#include <exception>
#include <ostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <system_error>
#include <type_traits>
#include <typeinfo>
#include <utility>

namespace
{

// 标准档自检：本 TU 必须以 C++14 标准模式编译（tests/cxx14/README.md）。
namespace cxx14_std_mode_selfcheck
{
// 纯语言设施自检：decltype(auto) 保留引用类别为 C++14 新增，不依赖配置宏；
// 旧标准模式编译即失败。
constexpr decltype(auto) selfcheck_ref(int &value)
{
  return (value);
}
constexpr bool selfcheck()
{
  int local = 0;
  return &selfcheck_ref(local) == &local;
}
static_assert(selfcheck(), "必须以 C++14 标准模式编译（decltype(auto) 保留引用类别）");
} // namespace cxx14_std_mode_selfcheck

} // namespace

namespace error_test_enums
{

// 用户自定义枚举（驱动 is_error_*_enum 特化、模板转换与 ADL 工厂）。
enum cxx14_code
{
  cxx14_code_value = 42
};

enum cxx14_cond
{
  cxx14_cond_value = 43
};

} // namespace error_test_enums

namespace cxx14
{

template <>
struct is_error_code_enum<error_test_enums::cxx14_code> : public true_type
{
};

template <>
struct is_error_condition_enum<error_test_enums::cxx14_cond> : public true_type
{
};

} // namespace cxx14

namespace error_test_enums
{

// ADL 可见的工厂：只返回 cxx14 类型（与 tests/cxx14/error 既有测试同构）。
inline cxx14::error_code make_error_code(cxx14_code __e) noexcept
{
  return cxx14::error_code(static_cast<int>(__e), cxx14::generic_category());
}

inline cxx14::error_condition make_error_condition(cxx14_cond __e) noexcept
{
  return cxx14::error_condition(static_cast<int>(__e), cxx14::generic_category());
}

} // namespace error_test_enums

namespace
{

// 本库派生类别：`constexpr` 构造调用 `cxx14::error_category()`。
// 1.1.6 之前基类构造非 constexpr，此行在 g++/clang++ 均报
// "call to non-'constexpr' function"/"non-constexpr constructor"（P0 证据）；
// 修复后本 TU 编译通过即锁定该修复。显式 noexcept 使派生构造与宿主 std 侧
// 对拍（用户提供的空体构造默认非 noexcept，见 docs/验证/1.1.6/error.md）。
struct cxx14_constexpr_category : cxx14::error_category
{
  constexpr cxx14_constexpr_category() noexcept : cxx14::error_category() {}

  const char *name() const noexcept override { return "cxx14-constexpr-cat"; }

  ::std::string message(int __v) const override
  {
    return ::std::string("cxx14-constexpr-cat:") + ::std::to_string(__v);
  }
};

// 宿主 std 侧同构类别（对拍 constexpr 构造合法性与运行期语义）。
struct std_constexpr_category : ::std::error_category
{
  constexpr std_constexpr_category() noexcept : ::std::error_category() {}

  const char *name() const noexcept override { return "std-constexpr-cat"; }

  ::std::string message(int __v) const override
  {
    return ::std::string("std-constexpr-cat:") + ::std::to_string(__v);
  }
};

// ---------------------------------------------------------------------------
// 尾置返回类型探针：返回类型写成 `-> decltype(调用表达式)`（C++11/14 语法）。
// 每个探针的推导结果在下方 static_assert 中精确锁定。
// ---------------------------------------------------------------------------
auto trailing_category_name(const cxx14::error_category &__cat) -> decltype(__cat.name())
{
  return __cat.name();
}

auto trailing_code_value(const cxx14::error_code &__ec) -> decltype(__ec.value())
{
  return __ec.value();
}

auto trailing_code_category(const cxx14::error_code &__ec) -> decltype(__ec.category())
{
  return __ec.category();
}

auto trailing_code_message(const cxx14::error_code &__ec) -> decltype(__ec.message())
{
  return __ec.message();
}

auto trailing_code_default_condition(const cxx14::error_code &__ec)
  -> decltype(__ec.default_error_condition())
{
  return __ec.default_error_condition();
}

auto trailing_condition_value(const cxx14::error_condition &__ec) -> decltype(__ec.value())
{
  return __ec.value();
}

auto trailing_system_error_code(const cxx14::system_error &__se) -> decltype(__se.code())
{
  return __se.code();
}

auto trailing_system_error_what(const cxx14::system_error &__se) -> decltype(__se.what())
{
  return __se.what();
}

auto trailing_exception_ptr_empty(const cxx14::exception_ptr &__ep) -> decltype(!__ep)
{
  return !__ep;
}

auto trailing_exception_ptr_type(const cxx14::exception_ptr &__ep)
  -> decltype(__ep.CXX14_EXCEPTION_TYPE_CXA())
{
  return __ep.CXX14_EXCEPTION_TYPE_CXA();
}

auto trailing_nested_ptr(const cxx14::nested_exception &__ne) -> decltype(__ne.nested_ptr())
{
  return __ne.nested_ptr();
}

auto trailing_current_exception() -> decltype(cxx14::current_exception())
{
  return cxx14::current_exception();
}

auto trailing_make_exception_ptr(int __v) -> decltype(cxx14::make_exception_ptr(__v))
{
  return cxx14::make_exception_ptr(__v);
}

auto trailing_make_error_code(cxx14::errc::_enum __e) -> decltype(cxx14::make_error_code(__e))
{
  return cxx14::make_error_code(__e);
}

auto trailing_make_error_condition(cxx14::errc::_enum __e)
  -> decltype(cxx14::make_error_condition(__e))
{
  return cxx14::make_error_condition(__e);
}

// ---------------------------------------------------------------------------
// decltype(auto) 探针：C++14 新增推导（保留引用类别；带括号的表达式按
// [dcl.type.decltype] 规则推导：左值→T&、纯右值→T）。
// ---------------------------------------------------------------------------
decltype(auto) deduced_category_name(const cxx14::error_category &__cat)
{
  return (__cat.name());
}

decltype(auto) deduced_code_value(const cxx14::error_code &__ec)
{
  return (__ec.value());
}

decltype(auto) deduced_code_category(const cxx14::error_code &__ec)
{
  return (__ec.category());
}

decltype(auto) deduced_code_message(const cxx14::error_code &__ec)
{
  return (__ec.message());
}

decltype(auto) deduced_code_default_condition(const cxx14::error_code &__ec)
{
  return (__ec.default_error_condition());
}

decltype(auto) deduced_system_error_code(const cxx14::system_error &__se)
{
  return (__se.code());
}

decltype(auto) deduced_system_error_what(const cxx14::system_error &__se)
{
  return (__se.what());
}

decltype(auto) deduced_exception_ptr_empty(const cxx14::exception_ptr &__ep)
{
  return (!__ep);
}

decltype(auto) deduced_exception_ptr_type(const cxx14::exception_ptr &__ep)
{
  return (__ep.CXX14_EXCEPTION_TYPE_CXA());
}

decltype(auto) deduced_nested_ptr(const cxx14::nested_exception &__ne)
{
  return (__ne.nested_ptr());
}

decltype(auto) deduced_current_exception()
{
  return (cxx14::current_exception());
}

decltype(auto) deduced_make_exception_ptr(int __v)
{
  return (cxx14::make_exception_ptr(__v));
}

// ===========================================================================
// 编译期证据
// ===========================================================================

// ---- 1. constexpr 类别（P0 修复点）：派生 constexpr 构造可编译且与 std 对拍 ----
static_assert(::std::is_nothrow_default_constructible<cxx14_constexpr_category>::value,
              "派生 constexpr 类别（显式 noexcept）应可无抛默认构造");
static_assert(::std::is_nothrow_default_constructible<std_constexpr_category>::value,
              "std 侧派生 constexpr 类别（显式 noexcept）应可无抛默认构造");
static_assert(noexcept(cxx14_constexpr_category()) == noexcept(std_constexpr_category()),
              "派生类别构造的 noexcept 观察值须与 std 同值");
static_assert(noexcept(cxx14_constexpr_category()), "显式 noexcept 派生构造 + noexcept 基类析构应不抛");

// 类别非字面类型：有虚析构（与 std 同值）；故不能声明 constexpr 类别对象，
// 本 TU 只锁定「派生 constexpr 构造合法」这一标准可观察点。
static_assert(!::std::is_literal_type<cxx14::error_category>::value,
              "error_category 非字面类型（与 std 同值）");
static_assert(!::std::is_literal_type<::std::error_category>::value,
              "std::error_category 非字面类型（对拍基准）");
static_assert(!::std::is_literal_type<cxx14_constexpr_category>::value,
              "派生 constexpr 类别仍非字面类型");
static_assert(!::std::is_literal_type<std_constexpr_category>::value,
              "std 派生 constexpr 类别仍非字面类型");

// 抽象 / 不可拷贝（private 未定义声明 = C++98 载体，契约 #19 A 约束）。
static_assert(::std::is_abstract<cxx14::error_category>::value, "error_category 抽象");
static_assert(::std::is_abstract<::std::error_category>::value, "std::error_category 抽象");
static_assert(!::std::is_copy_constructible<cxx14_constexpr_category>::value,
              "error_category 不可拷贝（派生继承 private 拷贝）");
static_assert(!::std::is_copy_constructible<std_constexpr_category>::value,
              "std error_category 不可拷贝（对拍）");
static_assert(!::std::is_copy_assignable<cxx14_constexpr_category>::value,
              "error_category 不可拷贝赋值");
static_assert(!::std::is_copy_assignable<std_constexpr_category>::value,
              "std error_category 不可拷贝赋值（对拍）");
static_assert(::std::is_base_of<cxx14::error_category, cxx14_constexpr_category>::value,
              "派生类别继承 error_category");
static_assert(::std::is_nothrow_destructible<cxx14::error_category>::value,
              "error_category 虚析构不抛（契约 #19）");
static_assert(::std::is_nothrow_destructible<::std::error_category>::value,
              "std::error_category 虚析构不抛（对拍）");

// ---- 2. errc 常量 constexpr 值与 errno / std::errc 对拍（契约 #17 B）----
static_assert(static_cast<int>(cxx14::errc::invalid_argument) == EINVAL, "errc::invalid_argument == EINVAL");
static_assert(static_cast<int>(cxx14::errc::no_such_file_or_directory) == ENOENT,
              "errc::no_such_file_or_directory == ENOENT");
static_assert(static_cast<int>(cxx14::errc::operation_not_permitted) == EPERM,
              "errc::operation_not_permitted == EPERM");
static_assert(static_cast<int>(cxx14::errc::timed_out) == ETIMEDOUT, "errc::timed_out == ETIMEDOUT");
static_assert(static_cast<int>(cxx14::errc::invalid_argument) ==
                static_cast<int>(::std::errc::invalid_argument),
              "errc::invalid_argument 与 std::errc 同值");
static_assert(static_cast<int>(cxx14::errc::no_such_file_or_directory) ==
                static_cast<int>(::std::errc::no_such_file_or_directory),
              "errc::no_such_file_or_directory 与 std::errc 同值");

// is_error_*_enum 可观察值与 std 对拍（契约 #18）：errc 仅 condition 侧为 true。
static_assert(cxx14::is_error_code_enum<cxx14::errc>::value ==
                ::std::is_error_code_enum<::std::errc>::value,
              "is_error_code_enum<errc> 与 std 同值（均为 false）");
static_assert(cxx14::is_error_condition_enum<cxx14::errc>::value ==
                ::std::is_error_condition_enum<::std::errc>::value,
              "is_error_condition_enum<errc> 与 std 同值（均为 true）");
static_assert(cxx14::is_error_code_enum<error_test_enums::cxx14_code>::value,
              "用户枚举 code 侧特化生效");
static_assert(cxx14::is_error_condition_enum<error_test_enums::cxx14_cond>::value,
              "用户枚举 condition 侧特化生效");

// ---- 3. 返回类型：成员函数指针精确类型（契约 #19/#22/#23/#26/#7/#14）----
static_assert(::std::is_same<decltype(&cxx14::error_category::name),
                             const char *(cxx14::error_category::*)() const>::value,
              "error_category::name() → const char*");
static_assert(::std::is_same<decltype(&cxx14::error_category::message),
                             ::std::string (cxx14::error_category::*)(int) const>::value,
              "error_category::message(int) → std::string");
static_assert(::std::is_same<decltype(&cxx14::error_category::default_error_condition),
                             cxx14::error_condition (cxx14::error_category::*)(int) const>::value,
              "error_category::default_error_condition(int) → error_condition");
static_assert(::std::is_same<decltype(::std::declval<const cxx14::error_category &>().equivalent(
                               0, ::std::declval<const cxx14::error_condition &>())),
                             bool>::value,
              "error_category::equivalent(int, condition) → bool");
static_assert(::std::is_same<decltype(::std::declval<const cxx14::error_category &>().equivalent(
                               ::std::declval<const cxx14::error_code &>(), 0)),
                             bool>::value,
              "error_category::equivalent(code, int) → bool");
static_assert(::std::is_same<decltype(&cxx14::error_category::operator<),
                             bool (cxx14::error_category::*)(const cxx14::error_category &) const>::value,
              "error_category::operator< → bool");
static_assert(::std::is_same<decltype(&cxx14::error_category::operator==),
                             bool (cxx14::error_category::*)(const cxx14::error_category &) const>::value,
              "error_category::operator== → bool");
static_assert(::std::is_same<decltype(&cxx14::error_category::operator!=),
                             bool (cxx14::error_category::*)(const cxx14::error_category &) const>::value,
              "error_category::operator!= → bool");

static_assert(::std::is_same<decltype(&cxx14::error_code::value),
                             int (cxx14::error_code::*)() const>::value,
              "error_code::value() → int");
static_assert(::std::is_same<decltype(&cxx14::error_code::category),
                             const cxx14::error_category &(cxx14::error_code::*)() const>::value,
              "error_code::category() → const error_category&");
static_assert(::std::is_same<decltype(&cxx14::error_code::default_error_condition),
                             cxx14::error_condition (cxx14::error_code::*)() const>::value,
              "error_code::default_error_condition() → error_condition");
static_assert(::std::is_same<decltype(&cxx14::error_code::message),
                             ::std::string (cxx14::error_code::*)() const>::value,
              "error_code::message() → std::string");
static_assert(::std::is_same<decltype(&cxx14::error_code::assign),
                             void (cxx14::error_code::*)(int, const cxx14::error_category &)>::value,
              "error_code::assign(int, category) → void");
static_assert(::std::is_same<decltype(&cxx14::error_code::clear),
                             void (cxx14::error_code::*)()>::value,
              "error_code::clear() → void");

static_assert(::std::is_same<decltype(&cxx14::error_condition::value),
                             int (cxx14::error_condition::*)() const>::value,
              "error_condition::value() → int");
static_assert(::std::is_same<decltype(&cxx14::error_condition::category),
                             const cxx14::error_category &(cxx14::error_condition::*)() const>::value,
              "error_condition::category() → const error_category&");
static_assert(::std::is_same<decltype(&cxx14::error_condition::message),
                             ::std::string (cxx14::error_condition::*)() const>::value,
              "error_condition::message() → std::string");
static_assert(::std::is_same<decltype(&cxx14::error_condition::assign),
                             void (cxx14::error_condition::*)(int, const cxx14::error_category &)>::value,
              "error_condition::assign(int, category) → void");
static_assert(::std::is_same<decltype(&cxx14::error_condition::clear),
                             void (cxx14::error_condition::*)()>::value,
              "error_condition::clear() → void");

static_assert(::std::is_same<decltype(&cxx14::system_error::code),
                             const cxx14::error_code &(cxx14::system_error::*)() const>::value,
              "system_error::code() → const error_code&");
static_assert(::std::is_same<decltype(&cxx14::system_error::what),
                             const char *(cxx14::system_error::*)() const>::value,
              "system_error::what() → const char*");
static_assert(::std::is_base_of<::std::runtime_error, cxx14::system_error>::value,
              "system_error 派生 std::runtime_error");
static_assert(::std::is_base_of<::std::exception, cxx14::system_error>::value,
              "system_error 派生 std::exception");

static_assert(::std::is_same<decltype(&cxx14::exception_ptr::operator!),
                             bool (cxx14::exception_ptr::*)() const>::value,
              "exception_ptr::operator! → bool");
static_assert(::std::is_same<decltype(&cxx14::exception_ptr::swap),
                             void (cxx14::exception_ptr::*)(cxx14::exception_ptr &)>::value,
              "exception_ptr::swap → void");
static_assert(::std::is_same<decltype(&cxx14::exception_ptr::CXX14_EXCEPTION_TYPE_CXA),
                             const ::std::type_info *(cxx14::exception_ptr::*)() const>::value,
              "CXX14_EXCEPTION_TYPE_CXA() → const std::type_info*");
static_assert(::std::is_same<decltype(&cxx14::nested_exception::nested_ptr),
                             cxx14::exception_ptr (cxx14::nested_exception::*)() const>::value,
              "nested_exception::nested_ptr() → exception_ptr");
// rethrow_nested 带 [[noreturn]]，clang 把属性并入函数类型、gcc 不并入，
// 故按调用表达式（返回类型）锁定为 void，不做成员指针类型跨编译器比较。
static_assert(::std::is_same<decltype(::std::declval<const cxx14::nested_exception &>().rethrow_nested()),
                             void>::value,
              "nested_exception::rethrow_nested() → void");

// ---- 4. 返回类型：自由函数调用表达式 + 与 std 对拍 ----
static_assert(::std::is_same<decltype(cxx14::generic_category()), const cxx14::error_category &>::value,
              "generic_category() → const error_category&");
static_assert(::std::is_same<decltype(cxx14::system_category()), const cxx14::error_category &>::value,
              "system_category() → const error_category&");
static_assert(::std::is_same<decltype(::std::generic_category()), const ::std::error_category &>::value,
              "std::generic_category() → const std::error_category&（对拍形状）");
static_assert(::std::is_same<decltype(::std::system_category()), const ::std::error_category &>::value,
              "std::system_category() → const std::error_category&（对拍形状）");
static_assert(::std::is_same<decltype(cxx14::make_error_code(cxx14::errc::invalid_argument)),
                             cxx14::error_code>::value,
              "make_error_code(errc::_enum) → error_code");
static_assert(::std::is_same<decltype(cxx14::make_error_condition(cxx14::errc::invalid_argument)),
                             cxx14::error_condition>::value,
              "make_error_condition(errc::_enum) → error_condition");
static_assert(::std::is_same<decltype(::std::make_error_code(::std::errc::invalid_argument)),
                             ::std::error_code>::value,
              "std::make_error_code → std::error_code（对拍形状）");
static_assert(::std::is_same<decltype(::std::make_error_condition(::std::errc::invalid_argument)),
                             ::std::error_condition>::value,
              "std::make_error_condition → std::error_condition（对拍形状）");
static_assert(::std::is_same<decltype(cxx14::current_exception()), cxx14::exception_ptr>::value,
              "current_exception() → exception_ptr");
static_assert(::std::is_same<decltype(cxx14::make_exception_ptr(1)), cxx14::exception_ptr>::value,
              "make_exception_ptr(_Ex) → exception_ptr");
static_assert(::std::is_same<decltype(cxx14::rethrow_exception(::std::declval<cxx14::exception_ptr>())),
                             void>::value,
              "rethrow_exception(exception_ptr) → void");
static_assert(::std::is_same<decltype(cxx14::throw_with_nested(
                               ::std::declval<const ::std::runtime_error &>())),
                             void>::value,
              "throw_with_nested(const T&) → void");
static_assert(::std::is_same<decltype(cxx14::rethrow_if_nested(
                               ::std::declval<const ::std::runtime_error &>())),
                             void>::value,
              "rethrow_if_nested(const T&) → void");
static_assert(::std::is_same<decltype(cxx14::__throw_system_error(0)), void>::value,
              "__throw_system_error(int) → void");
static_assert(::std::is_same<decltype(cxx14::__throw_runtime_error("x")), void>::value,
              "__throw_runtime_error → void");
static_assert(::std::is_same<decltype(cxx14::__throw_invalid_argument("x")), void>::value,
              "__throw_invalid_argument → void");
static_assert(::std::is_same<decltype(cxx14::__throw_out_of_range("x")), void>::value,
              "__throw_out_of_range → void");
static_assert(::std::is_same<decltype(cxx14::__throw_logic_error("x")), void>::value,
              "__throw_logic_error → void");

// ---- 5. auto / decltype(auto) / 尾置返回类型：精确推导结果 ----
static_assert(::std::is_same<decltype(trailing_category_name(
                               ::std::declval<const cxx14::error_category &>())),
                             const char *>::value,
              "尾置 decltype(cat.name()) → const char*");
static_assert(::std::is_same<decltype(trailing_code_value(
                               ::std::declval<const cxx14::error_code &>())),
                             int>::value,
              "尾置 decltype(ec.value()) → int");
static_assert(::std::is_same<decltype(trailing_code_category(
                               ::std::declval<const cxx14::error_code &>())),
                             const cxx14::error_category &>::value,
              "尾置 decltype(ec.category()) → const error_category&");
static_assert(::std::is_same<decltype(trailing_code_message(
                               ::std::declval<const cxx14::error_code &>())),
                             ::std::string>::value,
              "尾置 decltype(ec.message()) → std::string");
static_assert(::std::is_same<decltype(trailing_code_default_condition(
                               ::std::declval<const cxx14::error_code &>())),
                             cxx14::error_condition>::value,
              "尾置 decltype(ec.default_error_condition()) → error_condition");
static_assert(::std::is_same<decltype(trailing_condition_value(
                               ::std::declval<const cxx14::error_condition &>())),
                             int>::value,
              "尾置 decltype(cond.value()) → int");
static_assert(::std::is_same<decltype(trailing_system_error_code(
                               ::std::declval<const cxx14::system_error &>())),
                             const cxx14::error_code &>::value,
              "尾置 decltype(se.code()) → const error_code&");
static_assert(::std::is_same<decltype(trailing_system_error_what(
                               ::std::declval<const cxx14::system_error &>())),
                             const char *>::value,
              "尾置 decltype(se.what()) → const char*");
static_assert(::std::is_same<decltype(trailing_exception_ptr_empty(
                               ::std::declval<const cxx14::exception_ptr &>())),
                             bool>::value,
              "尾置 decltype(!ep) → bool");
static_assert(::std::is_same<decltype(trailing_exception_ptr_type(
                               ::std::declval<const cxx14::exception_ptr &>())),
                             const ::std::type_info *>::value,
              "尾置 decltype(ep.CXX14_EXCEPTION_TYPE_CXA()) → const std::type_info*");
static_assert(::std::is_same<decltype(trailing_nested_ptr(
                               ::std::declval<const cxx14::nested_exception &>())),
                             cxx14::exception_ptr>::value,
              "尾置 decltype(ne.nested_ptr()) → exception_ptr");
static_assert(::std::is_same<decltype(trailing_current_exception()), cxx14::exception_ptr>::value,
              "尾置 decltype(current_exception()) → exception_ptr");
static_assert(::std::is_same<decltype(trailing_make_exception_ptr(0)), cxx14::exception_ptr>::value,
              "尾置 decltype(make_exception_ptr(0)) → exception_ptr");
static_assert(::std::is_same<decltype(trailing_make_error_code(cxx14::errc::invalid_argument)),
                             cxx14::error_code>::value,
              "尾置 decltype(make_error_code(errc)) → error_code");
static_assert(::std::is_same<decltype(trailing_make_error_condition(cxx14::errc::invalid_argument)),
                             cxx14::error_condition>::value,
              "尾置 decltype(make_error_condition(errc)) → error_condition");

static_assert(::std::is_same<decltype(deduced_category_name(
                               ::std::declval<const cxx14::error_category &>())),
                             const char *>::value,
              "decltype(auto) 类别名 → const char*");
static_assert(::std::is_same<decltype(deduced_code_value(
                               ::std::declval<const cxx14::error_code &>())),
                             int>::value,
              "decltype(auto) ec.value() → int");
static_assert(::std::is_same<decltype(deduced_code_category(
                               ::std::declval<const cxx14::error_code &>())),
                             const cxx14::error_category &>::value,
              "decltype(auto) ec.category() 保留 const 引用");
static_assert(::std::is_same<decltype(deduced_code_message(
                               ::std::declval<const cxx14::error_code &>())),
                             ::std::string>::value,
              "decltype(auto) ec.message() → std::string");
static_assert(::std::is_same<decltype(deduced_code_default_condition(
                               ::std::declval<const cxx14::error_code &>())),
                             cxx14::error_condition>::value,
              "decltype(auto) ec.default_error_condition() → error_condition");
static_assert(::std::is_same<decltype(deduced_system_error_code(
                               ::std::declval<const cxx14::system_error &>())),
                             const cxx14::error_code &>::value,
              "decltype(auto) se.code() 保留 const 引用");
static_assert(::std::is_same<decltype(deduced_system_error_what(
                               ::std::declval<const cxx14::system_error &>())),
                             const char *>::value,
              "decltype(auto) se.what() → const char*");
static_assert(::std::is_same<decltype(deduced_exception_ptr_empty(
                               ::std::declval<const cxx14::exception_ptr &>())),
                             bool>::value,
              "decltype(auto) !ep → bool");
static_assert(::std::is_same<decltype(deduced_exception_ptr_type(
                               ::std::declval<const cxx14::exception_ptr &>())),
                             const ::std::type_info *>::value,
              "decltype(auto) CXX14_EXCEPTION_TYPE_CXA() → const std::type_info*");
static_assert(::std::is_same<decltype(deduced_nested_ptr(
                               ::std::declval<const cxx14::nested_exception &>())),
                             cxx14::exception_ptr>::value,
              "decltype(auto) nested_ptr() → exception_ptr");
static_assert(::std::is_same<decltype(deduced_current_exception()), cxx14::exception_ptr>::value,
              "decltype(auto) current_exception() → exception_ptr");
static_assert(::std::is_same<decltype(deduced_make_exception_ptr(0)), cxx14::exception_ptr>::value,
              "decltype(auto) make_exception_ptr(0) → exception_ptr");

// ---- 6. 赋值运算符返回类型（含模板枚举赋值，契约 #22/#23 DR 804）----
static_assert(::std::is_same<decltype(::std::declval<cxx14::error_code &>() =
                               ::std::declval<const cxx14::error_code &>()),
                             cxx14::error_code &>::value,
              "error_code::operator=(const error_code&) → error_code&");
static_assert(::std::is_same<decltype(::std::declval<cxx14::error_code &>() =
                               error_test_enums::cxx14_code_value),
                             cxx14::error_code &>::value,
              "error_code::operator=(枚举) → error_code&");
static_assert(::std::is_same<decltype(::std::declval<cxx14::error_condition &>() =
                               ::std::declval<const cxx14::error_condition &>()),
                             cxx14::error_condition &>::value,
              "error_condition::operator=(const error_condition&) → error_condition&");
static_assert(::std::is_same<decltype(::std::declval<cxx14::error_condition &>() =
                               error_test_enums::cxx14_cond_value),
                             cxx14::error_condition &>::value,
              "error_condition::operator=(枚举) → error_condition&");

// ===========================================================================
// 运行期证据
// ===========================================================================

// 1.1.6 P0：error_category 默认构造 constexpr 后，派生类别可 constexpr 构造
// （本 TU 编译通过即证据）；运行期对拍虚拟分派、默认实现与比较语义。
// CONTRACT: error:19
// CONTRACT: error:20
TEST(ErrorConstexprReturnCxx14, ConstexprCategoryParityWithStd)
{
  cxx14_constexpr_category cxx14_cat;
  std_constexpr_category std_cat;

  EXPECT_STREQ("cxx14-constexpr-cat", cxx14_cat.name());
  EXPECT_STREQ("std-constexpr-cat", std_cat.name());
  EXPECT_EQ("cxx14-constexpr-cat:7", cxx14_cat.message(7));
  EXPECT_EQ("std-constexpr-cat:7", std_cat.message(7));

  // 基类默认实现：default_error_condition(i) = error_condition(i, *this)。
  cxx14::error_condition cxx14_cond = cxx14_cat.default_error_condition(7);
  ::std::error_condition std_cond = std_cat.default_error_condition(7);
  EXPECT_EQ(7, cxx14_cond.value());
  EXPECT_EQ(7, std_cond.value());
  EXPECT_TRUE(cxx14_cond.category() == cxx14_cat);
  EXPECT_TRUE(std_cond.category() == std_cat);

  // 基类默认实现：equivalent(int, condition) = default_error_condition(i) == cond。
  EXPECT_TRUE(cxx14_cat.equivalent(7, cxx14::error_condition(7, cxx14_cat)));
  EXPECT_FALSE(cxx14_cat.equivalent(7, cxx14::error_condition(8, cxx14_cat)));
  EXPECT_TRUE(std_cat.equivalent(7, ::std::error_condition(7, std_cat)));
  EXPECT_FALSE(std_cat.equivalent(7, ::std::error_condition(8, std_cat)));

  // 基类默认实现：equivalent(code, int) = *this == code.category() && code.value() == i。
  EXPECT_TRUE(cxx14_cat.equivalent(cxx14::error_code(7, cxx14_cat), 7));
  EXPECT_FALSE(cxx14_cat.equivalent(cxx14::error_code(7, cxx14::generic_category()), 7));
  EXPECT_FALSE(cxx14_cat.equivalent(cxx14::error_code(8, cxx14_cat), 7));
  EXPECT_TRUE(std_cat.equivalent(::std::error_code(7, std_cat), 7));
  EXPECT_FALSE(std_cat.equivalent(::std::error_code(7, ::std::generic_category()), 7));
  EXPECT_FALSE(std_cat.equivalent(::std::error_code(8, std_cat), 7));

  // 比较按对象地址；`operator<` 次序标准 unspecified（契约 #19 边界），只断言
  // 严格弱序（自反、非自反、反对称），不比对具体方向。
  cxx14_constexpr_category cxx14_cat_other;
  std_constexpr_category std_cat_other;
  const cxx14::error_category &cxx14_cat_ref = cxx14_cat;
  const ::std::error_category &std_cat_ref = std_cat;
  EXPECT_TRUE(cxx14_cat_ref == cxx14_cat);
  EXPECT_FALSE(cxx14_cat_ref != cxx14_cat);
  EXPECT_FALSE(cxx14_cat == cxx14_cat_other);
  EXPECT_TRUE(cxx14_cat != cxx14_cat_other);
  EXPECT_FALSE(cxx14_cat == cxx14::generic_category());
  EXPECT_TRUE(cxx14_cat != cxx14::generic_category());
  EXPECT_FALSE(cxx14_cat_ref < cxx14_cat);
  EXPECT_NE(cxx14_cat < cxx14_cat_other, cxx14_cat_other < cxx14_cat);
  EXPECT_NE(cxx14_cat < cxx14::generic_category(), cxx14::generic_category() < cxx14_cat);
  EXPECT_TRUE(std_cat_ref == std_cat);
  EXPECT_FALSE(std_cat == std_cat_other);
  EXPECT_FALSE(std_cat == ::std::generic_category());
  EXPECT_FALSE(std_cat_ref < std_cat);
  EXPECT_NE(std_cat < std_cat_other, std_cat_other < std_cat);
  EXPECT_NE(std_cat < ::std::generic_category(), ::std::generic_category() < std_cat);

  // 单例类别名标准固定为 "generic"/"system"（[syserr.errcat.objects]），可与 std 对拍；
  // 单例按地址恒等（标准要求每次调用返回同一对象）。
  const cxx14::error_category &cxx14_generic = cxx14::generic_category();
  const cxx14::error_category &cxx14_system = cxx14::system_category();
  const ::std::error_category &std_generic = ::std::generic_category();
  EXPECT_STREQ(std_generic.name(), cxx14_generic.name());
  EXPECT_STREQ(::std::system_category().name(), cxx14_system.name());
  EXPECT_EQ(&cxx14_generic, &cxx14::generic_category());
  EXPECT_EQ(&cxx14_system, &cxx14::system_category());
  EXPECT_FALSE(cxx14_generic == cxx14_system);
}

// 2. C++14 调用侧 auto / decltype(auto) / 尾置返回类型推导：类型由编译期
// static_assert 锁定，运行期验证值语义。
// CONTRACT: error:11
// CONTRACT: error:13
// CONTRACT: error:14
// CONTRACT: error:19
// CONTRACT: error:21
// CONTRACT: error:22
// CONTRACT: error:23
// CONTRACT: error:26
TEST(ErrorConstexprReturnCxx14, AutoDecltypeAutoAndTrailingReturnDeduction)
{
  cxx14_constexpr_category cxx14_cat;

  // auto 变量：按值/引用推导。
  auto ec = cxx14::make_error_code(cxx14::errc::invalid_argument);
  static_assert(::std::is_same<decltype(ec), cxx14::error_code>::value,
                "auto make_error_code(errc) → error_code");
  auto cond = cxx14::make_error_condition(cxx14::errc::invalid_argument);
  static_assert(::std::is_same<decltype(cond), cxx14::error_condition>::value,
                "auto make_error_condition(errc) → error_condition");
  auto &cat_ref = cxx14::generic_category();
  static_assert(::std::is_same<decltype(cat_ref), const cxx14::error_category &>::value,
                "auto& generic_category() → const error_category&");
  const auto &cat_cref = cxx14_cat;
  static_assert(::std::is_same<decltype(cat_cref), const cxx14_constexpr_category &>::value,
                "const auto& 派生类别 → const 派生&");

  // decltype(auto) 变量：保留引用类别 / 按值推导。
  decltype(auto) ec_value = ec.value();
  static_assert(::std::is_same<decltype(ec_value), int>::value, "decltype(auto) ec.value() → int");
  decltype(auto) ec_category = ec.category();
  static_assert(::std::is_same<decltype(ec_category), const cxx14::error_category &>::value,
                "decltype(auto) ec.category() 保留 const 引用");
  decltype(auto) ec_condition = ec.default_error_condition();
  static_assert(::std::is_same<decltype(ec_condition), cxx14::error_condition>::value,
                "decltype(auto) ec.default_error_condition() → error_condition");
  decltype(auto) ec_message = ec.message();
  static_assert(::std::is_same<decltype(ec_message), ::std::string>::value,
                "decltype(auto) ec.message() → std::string");

  // 尾置返回类型探针：值与类型同时核对。
  EXPECT_STREQ("cxx14-constexpr-cat", trailing_category_name(cxx14_cat));
  EXPECT_EQ(static_cast<int>(cxx14::errc::invalid_argument), trailing_code_value(ec));
  EXPECT_TRUE(&trailing_code_category(ec) == &cxx14::generic_category());
  EXPECT_EQ(ec.message(), trailing_code_message(ec));
  EXPECT_TRUE(trailing_code_default_condition(ec) ==
              cxx14::error_condition(EINVAL, cxx14::generic_category()));
  EXPECT_EQ(static_cast<int>(cxx14::errc::invalid_argument), trailing_condition_value(cond));
  EXPECT_EQ(static_cast<int>(cxx14::errc::invalid_argument),
            trailing_make_error_code(cxx14::errc::invalid_argument).value());
  EXPECT_EQ(static_cast<int>(cxx14::errc::invalid_argument),
            trailing_make_error_condition(cxx14::errc::invalid_argument).value());

  // decltype(auto) 探针：值与类型同时核对。
  EXPECT_STREQ("cxx14-constexpr-cat", deduced_category_name(cxx14_cat));
  EXPECT_EQ(static_cast<int>(cxx14::errc::invalid_argument), deduced_code_value(ec));
  EXPECT_TRUE(&deduced_code_category(ec) == &cxx14::generic_category());
  EXPECT_EQ(ec.message(), deduced_code_message(ec));
  EXPECT_TRUE(deduced_code_default_condition(ec) ==
              cxx14::error_condition(EINVAL, cxx14::generic_category()));

  // system_error：code()/what() 经 auto / decltype(auto) / 尾置返回类型接收。
  cxx14::system_error se(cxx14::make_error_code(cxx14::errc::invalid_argument), "ctx");
  auto &se_code = se.code();
  static_assert(::std::is_same<decltype(se_code), const cxx14::error_code &>::value,
                "auto& se.code() → const error_code&");
  auto se_what = se.what();
  static_assert(::std::is_same<decltype(se_what), const char *>::value,
                "auto se.what() → const char*");
  EXPECT_TRUE(&trailing_system_error_code(se) == &se.code());
  EXPECT_STREQ(se.what(), trailing_system_error_what(se));
  EXPECT_TRUE(&deduced_system_error_code(se) == &se.code());
  EXPECT_STREQ(se.what(), deduced_system_error_what(se));
  EXPECT_EQ(static_cast<int>(cxx14::errc::invalid_argument), se_code.value());

  // exception_ptr / nested_exception：auto / decltype(auto) / 尾置返回类型。
  cxx14::exception_ptr empty;
  auto ep_empty = trailing_exception_ptr_empty(empty);
  static_assert(::std::is_same<decltype(ep_empty), bool>::value, "auto !ep → bool");
  EXPECT_TRUE(ep_empty);
  EXPECT_TRUE(trailing_exception_ptr_type(empty) == nullptr);
  EXPECT_TRUE(deduced_exception_ptr_empty(empty));
  EXPECT_TRUE(deduced_exception_ptr_type(empty) == nullptr);

  try {
    throw ::std::runtime_error("deduction");
  } catch (...) {
    cxx14::exception_ptr ep = cxx14::current_exception();
    auto ep_deduced = deduced_current_exception();
    static_assert(::std::is_same<decltype(ep_deduced), cxx14::exception_ptr>::value,
                  "auto current_exception() → exception_ptr");
    cxx14::exception_ptr ep_trailing = trailing_current_exception();
    EXPECT_FALSE(!ep_trailing);
    EXPECT_FALSE(trailing_exception_ptr_empty(ep));
    EXPECT_FALSE(deduced_exception_ptr_empty(ep));
    ASSERT_TRUE(trailing_exception_ptr_type(ep) != nullptr);
    EXPECT_TRUE(*trailing_exception_ptr_type(ep) == typeid(::std::runtime_error));
    ASSERT_TRUE(deduced_exception_ptr_type(ep) != nullptr);
    EXPECT_TRUE(*deduced_exception_ptr_type(ep) == typeid(::std::runtime_error));
    EXPECT_FALSE(!ep_deduced);
  }

  cxx14::exception_ptr made = deduced_make_exception_ptr(5);
  EXPECT_FALSE(!made);
  ASSERT_TRUE(made.CXX14_EXCEPTION_TYPE_CXA() != nullptr);
  EXPECT_TRUE(*made.CXX14_EXCEPTION_TYPE_CXA() == typeid(int));
  cxx14::exception_ptr made_trailing = trailing_make_exception_ptr(5);
  EXPECT_FALSE(!made_trailing);
  ASSERT_TRUE(made_trailing.CXX14_EXCEPTION_TYPE_CXA() != nullptr);
  EXPECT_TRUE(*made_trailing.CXX14_EXCEPTION_TYPE_CXA() == typeid(int));

  try {
    throw ::std::runtime_error("outer");
  } catch (...) {
    cxx14::nested_exception ne;
    auto np = trailing_nested_ptr(ne);
    static_assert(::std::is_same<decltype(np), cxx14::exception_ptr>::value,
                  "auto nested_ptr() → exception_ptr");
    EXPECT_FALSE(!np);
    ASSERT_TRUE(np.CXX14_EXCEPTION_TYPE_CXA() != nullptr);
    EXPECT_TRUE(*np.CXX14_EXCEPTION_TYPE_CXA() == typeid(::std::runtime_error));
    EXPECT_FALSE(!deduced_nested_ptr(ne));
  }
}

// 3. 返回类型/值语义运行期对拍：error_code / error_condition / operator<< /
// system_error / 用户枚举转换（标准强制项与 std 同值；message 文本只自洽）。
// CONTRACT: error:18
// CONTRACT: error:21
// CONTRACT: error:22
// CONTRACT: error:23
// CONTRACT: error:24
// CONTRACT: error:25
// CONTRACT: error:26
TEST(ErrorConstexprReturnCxx14, ReturnTypeRuntimeParityWithStd)
{
  // errc → error_code / error_condition 与 std 逐值对拍。
  const cxx14::error_code cxx14_ec = cxx14::make_error_code(cxx14::errc::invalid_argument);
  const ::std::error_code std_ec = ::std::make_error_code(::std::errc::invalid_argument);
  EXPECT_EQ(EINVAL, cxx14_ec.value());
  EXPECT_EQ(std_ec.value(), cxx14_ec.value());
  EXPECT_STREQ(::std::generic_category().name(), cxx14_ec.category().name());
  // message() 文本属契约 #20 B 边界（实现定义文本），不跨实现比对；只断言
  // 本库自洽（与 system_error::what() 拼接一致、非空）。
  EXPECT_FALSE(cxx14_ec.message().empty());

  const cxx14::error_condition cxx14_cond =
    cxx14::make_error_condition(cxx14::errc::invalid_argument);
  const ::std::error_condition std_cond =
    ::std::make_error_condition(::std::errc::invalid_argument);
  EXPECT_EQ(EINVAL, cxx14_cond.value());
  EXPECT_EQ(std_cond.value(), cxx14_cond.value());
  EXPECT_STREQ(::std::generic_category().name(), cxx14_cond.category().name());

  // error_code 默认构造 = 0/system；clear() 归零并置 system（契约 #22）。
  cxx14::error_code default_code;
  EXPECT_EQ(0, default_code.value());
  EXPECT_TRUE(default_code.category() == cxx14::system_category());
  default_code = cxx14::make_error_code(cxx14::errc::operation_not_permitted);
  EXPECT_EQ(EPERM, default_code.value());
  default_code.clear();
  EXPECT_EQ(0, default_code.value());
  EXPECT_TRUE(default_code.category() == cxx14::system_category());
  // error_condition 默认构造 = 0/generic；clear() 归零并置 generic（契约 #23）。
  cxx14::error_condition default_cond;
  EXPECT_EQ(0, default_cond.value());
  EXPECT_TRUE(default_cond.category() == cxx14::generic_category());
  default_cond.assign(ENOENT, cxx14::system_category());
  EXPECT_EQ(ENOENT, default_cond.value());
  default_cond.clear();
  EXPECT_EQ(0, default_cond.value());
  EXPECT_TRUE(default_cond.category() == cxx14::generic_category());

  // default_error_condition：error_code 委托类别；system 类别恒 generic 映射
  // 属本库实现定义选择（契约 §7.6），只断言本库侧。
  EXPECT_TRUE(cxx14_ec.default_error_condition() ==
              cxx14::error_condition(EINVAL, cxx14::generic_category()));
  EXPECT_TRUE(cxx14::system_category().default_error_condition(ENOENT) ==
              cxx14::error_condition(ENOENT, cxx14::generic_category()));

  // 比较语义与 std 对拍（code↔code、code↔condition、condition↔code、cond↔cond）。
  EXPECT_TRUE(cxx14_ec == cxx14::error_code(EINVAL, cxx14::generic_category()));
  EXPECT_TRUE(cxx14_ec == cxx14_cond);
  EXPECT_TRUE(cxx14_cond == cxx14_ec);
  EXPECT_TRUE(cxx14_cond == cxx14::error_condition(EINVAL, cxx14::generic_category()));
  EXPECT_FALSE(cxx14_ec != cxx14_cond);
  // 同类别按 value 升序（EINVAL=22 < 23）；std 侧同值对拍。
  EXPECT_TRUE(cxx14_ec != cxx14::error_code(EINVAL + 1, cxx14::generic_category()));
  EXPECT_TRUE(cxx14_ec < cxx14::error_code(EINVAL + 1, cxx14::generic_category()));
  EXPECT_FALSE(cxx14::error_code(EINVAL + 1, cxx14::generic_category()) < cxx14_ec);
  EXPECT_TRUE(std_ec == std_cond);
  EXPECT_TRUE(std_ec < ::std::error_code(EINVAL + 1, ::std::generic_category()));
  EXPECT_EQ(std_ec < ::std::error_code(EINVAL + 1, ::std::generic_category()),
            cxx14_ec < cxx14::error_code(EINVAL + 1, cxx14::generic_category()));

  // operator<<：格式 `category:value` 与 std 同形。
  ::std::ostringstream cxx14_out;
  cxx14_out << cxx14_ec;
  ::std::ostringstream std_out;
  std_out << std_ec;
  EXPECT_EQ(std_out.str(), cxx14_out.str());
  EXPECT_EQ("generic:" + ::std::to_string(EINVAL), cxx14_out.str());

  // 用户枚举：is_error_code_enum 特化 + ADL 工厂 + 模板转换/赋值（契约 #18/#22/#23）。
  cxx14::error_code user_code = error_test_enums::cxx14_code_value;
  EXPECT_EQ(42, user_code.value());
  EXPECT_TRUE(user_code.category() == cxx14::generic_category());
  cxx14::error_code assigned_code;
  cxx14::error_code &assign_result = (assigned_code = error_test_enums::cxx14_code_value);
  EXPECT_TRUE(&assign_result == &assigned_code);
  EXPECT_EQ(42, assigned_code.value());
  cxx14::error_condition user_cond = error_test_enums::cxx14_cond_value;
  EXPECT_EQ(43, user_cond.value());
  EXPECT_TRUE(user_cond.category() == cxx14::generic_category());
  cxx14::error_condition assigned_cond;
  cxx14::error_condition &cond_assign_result =
    (assigned_cond = error_test_enums::cxx14_cond_value);
  EXPECT_TRUE(&cond_assign_result == &assigned_cond);
  EXPECT_EQ(43, assigned_cond.value());

  // system_error：code() 引用稳定、what() 文本结构、可被 std::runtime_error 捕获。
  cxx14::system_error se(cxx14::make_error_code(cxx14::errc::invalid_argument), "ctx");
  EXPECT_TRUE(&se.code() == &se.code());
  EXPECT_EQ(EINVAL, se.code().value());
  EXPECT_TRUE(se.code().category() == cxx14::generic_category());
  const ::std::string what_text = se.what();
  EXPECT_EQ(0u, what_text.find("ctx"));
  EXPECT_NE(::std::string::npos, what_text.find(cxx14_ec.message()));
  EXPECT_EQ("ctx: " + cxx14_ec.message(), what_text);
  try {
    throw se;
  } catch (const ::std::runtime_error &__caught) {
    EXPECT_EQ(what_text, ::std::string(__caught.what()));
  }
}

// 4. throw 助手 / exception_ptr / nested 族的返回行为（void / noreturn）。
// CONTRACT: error:11
// CONTRACT: error:12
// CONTRACT: error:13
// CONTRACT: error:14
// CONTRACT: error:15
// CONTRACT: error:16
// CONTRACT: error:27
TEST(ErrorConstexprReturnCxx14, ThrowHelperAndExceptionReturnBehavior)
{
  // current_exception + rethrow_exception：保留动态类型（契约 #11/#12）。
  cxx14::exception_ptr ep;
  try {
    throw ::std::runtime_error("rethrow-me");
  } catch (...) {
    ep = cxx14::current_exception();
  }
  ASSERT_TRUE(ep.CXX14_EXCEPTION_TYPE_CXA() != nullptr);
  EXPECT_TRUE(*ep.CXX14_EXCEPTION_TYPE_CXA() == typeid(::std::runtime_error));
  bool rethrown = false;
  try {
    cxx14::rethrow_exception(ep);
  } catch (const ::std::runtime_error &__caught) {
    rethrown = true;
    EXPECT_STREQ("rethrow-me", __caught.what());
  }
  EXPECT_TRUE(rethrown);

  // make_exception_ptr 返回 exception_ptr，动态类型为实参类型（契约 #13）。
  cxx14::exception_ptr made = cxx14::make_exception_ptr(::std::logic_error("made"));
  ASSERT_TRUE(made.CXX14_EXCEPTION_TYPE_CXA() != nullptr);
  EXPECT_TRUE(*made.CXX14_EXCEPTION_TYPE_CXA() == typeid(::std::logic_error));
  bool made_caught = false;
  try {
    cxx14::rethrow_exception(made);
  } catch (const ::std::logic_error &__caught) {
    made_caught = true;
    EXPECT_STREQ("made", __caught.what());
  }
  EXPECT_TRUE(made_caught);

  // nested_exception：默认构造捕获当前异常；nested_ptr() 返回 exception_ptr（契约 #14）。
  try {
    throw ::std::runtime_error("nested-outer");
  } catch (...) {
    cxx14::nested_exception ne;
    cxx14::exception_ptr nested = ne.nested_ptr();
    EXPECT_FALSE(!nested);
    ASSERT_TRUE(nested.CXX14_EXCEPTION_TYPE_CXA() != nullptr);
    EXPECT_TRUE(*nested.CXX14_EXCEPTION_TYPE_CXA() == typeid(::std::runtime_error));
    bool nested_rethrown = false;
    try {
      ne.rethrow_nested();
    } catch (const ::std::runtime_error &__caught) {
      nested_rethrown = true;
      EXPECT_STREQ("nested-outer", __caught.what());
    }
    EXPECT_TRUE(nested_rethrown);
  }

  // throw_with_nested（void/noreturn）+ rethrow_if_nested（void）：包装与重抛往返（#15/#16）。
  bool inner_rethrown = false;
  bool outer_is_nested = false;
  try {
    try {
      throw ::std::runtime_error("inner");
    } catch (...) {
      cxx14::throw_with_nested(::std::logic_error("outer"));
    }
  } catch (const ::std::logic_error &__outer) {
    outer_is_nested = (dynamic_cast<const cxx14::nested_exception *>(&__outer) != nullptr);
    try {
      cxx14::rethrow_if_nested(__outer);
    } catch (const ::std::runtime_error &__inner) {
      inner_rethrown = true;
      EXPECT_STREQ("inner", __inner.what());
    }
  }
  EXPECT_TRUE(outer_is_nested);
  EXPECT_TRUE(inner_rethrown);

  // throw 助手（契约 #27）：均抛对应标准异常类型，可被对应 catch 捕获。
  bool caught = false;
  try {
    cxx14::__throw_system_error(EINVAL);
  } catch (const cxx14::system_error &__se) {
    caught = true;
    EXPECT_EQ(EINVAL, __se.code().value());
    EXPECT_TRUE(__se.code().category() == cxx14::system_category());
  }
  EXPECT_TRUE(caught);

  caught = false;
  try {
    cxx14::__throw_runtime_error("helper-runtime");
  } catch (const ::std::runtime_error &__e) {
    caught = true;
    EXPECT_STREQ("helper-runtime", __e.what());
  }
  EXPECT_TRUE(caught);

  caught = false;
  try {
    cxx14::__throw_invalid_argument("helper-invalid");
  } catch (const ::std::invalid_argument &__e) {
    caught = true;
    EXPECT_STREQ("helper-invalid", __e.what());
  }
  EXPECT_TRUE(caught);

  caught = false;
  try {
    cxx14::__throw_out_of_range("helper-out-of-range");
  } catch (const ::std::out_of_range &__e) {
    caught = true;
    EXPECT_STREQ("helper-out-of-range", __e.what());
  }
  EXPECT_TRUE(caught);

  caught = false;
  try {
    cxx14::__throw_logic_error("helper-logic");
  } catch (const ::std::logic_error &__e) {
    caught = true;
    EXPECT_STREQ("helper-logic", __e.what());
  }
  EXPECT_TRUE(caught);
}

} // namespace
