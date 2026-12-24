// 版权与许可 —— 本文件改造自 GCC 6.4 libstdc++ bits/error_constants.h、<system_error>（third_party 只读参考），
// 属 GNU ISO C++ Library 的衍生作品，版权与许可随原文件：
//
// Copyright (C) 2001-2016 Free Software Foundation, Inc.
//
// This file is part of the GNU ISO C++ Library.  This library is free
// software; you can redistribute it and/or modify it under the terms of the
// GNU General Public License as published by the Free Software Foundation;
// either version 3, or (at your option) any later version.
//
// This library is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// Under Section 7 of GPL version 3, you are granted additional permissions
// described in the GCC Runtime Library Exception, version 3.1, as published
// by the Free Software Foundation.
//
// You should have received a copy of the GNU General Public License and
// a copy of the GCC Runtime Library Exception along with this program;
// see the files COPYING3 and COPYING.RUNTIME respectively.  If not, see
// <http://www.gnu.org/licenses/>.
//
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
//
// -*- C++ -*-
// <system_error> —— 由 GCC 6.4 libstdc++ C++14 分支改造。
//
// 参考源（只读，C++14 分支）：
//   third_party/gcc-6.4/include/c++/6/system_error
//   third_party/gcc-6.4/include/aarch64-linux-gnu/c++/6/bits/error_constants.h
//
// 改造口径：保留 error_category / error_code / error_condition / system_error 的
// 类名、成员名、函数名、参数名、注释与比较/虚函数控制流；C++11 设施 C++98 化：
//   - `enum class errc`→`struct errc { enum _enum { ... }; }`（保持 `errc::xxx` 拼写）；
//   - `noexcept`→`CXX14_DETAIL_NOEXCEPT`；`constexpr` 删除（1.1.6 例外：
//     `error_category()` 默认构造按 C++14 [syserr.errcat.overview]/1 恢复
//     `constexpr`，经 `CXX14_DETAIL_CONSTEXPR` 在 C++14+ 落成、C++98/11 为空）；
//     `= delete`→私有声明；`override`（1.1.7 对虚覆盖补齐）→
//     `CXX14_DETAIL_OVERRIDE`（C++14+ 展开 `override`，C++98/11 为空）；
//   - `explicit operator bool`→安全 bool 成员指针惯用法；
//   - `string`（COW/SSO ABI 分支）→C++98 `std::string` 单实现；
//   - `error_category` 的 `_M_message` ABI 双虚函数→单一 `message`；
//   - `hash<error_code>` 特化（C++11）跳过（本库暂无 <functional> 公共面）；
//   - `is_error_code_enum`/`is_error_condition_enum`→cxx14 布尔 traits。
//
// 消息串：GCC 的 `generic_category().message` 用 switch 表；本库 C++98 头内改为
// 宿主 `strerror`（对系统错误码等价，对 generic_category 取同一 errno 文本；MSVC
// 下改用 `strerror_s` 规避 C4996 告警），越界值的文本为实现定义差异（见
// docs/cxx14兼容说明.md）。
//
// `errc` 常量表逐项拷贝 bits/error_constants.h（保留条件编译项）；
// `-fno-exceptions`（CXX14_COMPILER_HAS_EXCEPTIONS==0）下 `__throw_system_error`
// 退化为 abort()，使 error 聚合头仍可编译。

#ifndef CXX14_ERROR_SYSTEM_ERROR_HPP
#define CXX14_ERROR_SYSTEM_ERROR_HPP 1


#include <cxx14/detail/platform/compiler/constexpr_spec.hpp>
#include <cxx14/detail/platform/compiler/noexcept_spec.hpp>

#include <cerrno>
#include <cstring>
#include <iosfwd>
#include <ostream>
#include <stdexcept>

#include <cxx14/detail/error/throw_helpers.hpp>
#include <string>

#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/detail/platform/platform.hpp>

namespace cxx14
{

/* 1.0.3 公开面收缩（extra-audit A2）：本库没有 <string> 模块，不把宿主
 * std::string 注入 cxx14；公开签名一律写 ::std::string（同类型，ABI 不变）。 */

struct error_code;
struct error_condition;
class system_error;

template <typename _Tp>
struct is_error_code_enum : public false_type
{
};

template <typename _Tp>
struct is_error_condition_enum : public false_type
{
};

// GCC: enum class errc（bits/error_constants.h，目标目录）；C++98 用
// struct + 未命名 enum 模拟 scoped enum 的 `errc::xxx` 拼写。
struct errc
{
  enum _enum
    {
      address_family_not_supported = 		EAFNOSUPPORT,
      address_in_use = 				EADDRINUSE,
      address_not_available = 			EADDRNOTAVAIL,
      already_connected = 			EISCONN,
      argument_list_too_long = 			E2BIG,
      argument_out_of_domain = 			EDOM,
      bad_address = 				EFAULT,
      bad_file_descriptor = 			EBADF,

#ifdef EBADMSG
      bad_message = 				EBADMSG,
#endif

      broken_pipe = 				EPIPE,
      connection_aborted = 			ECONNABORTED,
      connection_already_in_progress = 		EALREADY,
      connection_refused = 			ECONNREFUSED,
      connection_reset = 			ECONNRESET,
      cross_device_link = 			EXDEV,
      destination_address_required = 		EDESTADDRREQ,
      device_or_resource_busy = 		EBUSY,
      directory_not_empty = 			ENOTEMPTY,
      executable_format_error = 		ENOEXEC,
      file_exists = 	       			EEXIST,
      file_too_large = 				EFBIG,
      filename_too_long = 			ENAMETOOLONG,
      function_not_supported = 			ENOSYS,
      host_unreachable = 			EHOSTUNREACH,

#ifdef EIDRM
      identifier_removed = 			EIDRM,
#endif

      illegal_byte_sequence = 			EILSEQ,
      inappropriate_io_control_operation = 	ENOTTY,
      interrupted = 				EINTR,
      invalid_argument = 			EINVAL,
      invalid_seek = 				ESPIPE,
      io_error = 				EIO,
      is_a_directory = 				EISDIR,
      message_size = 				EMSGSIZE,
      network_down = 				ENETDOWN,
      network_reset = 				ENETRESET,
      network_unreachable = 			ENETUNREACH,
      no_buffer_space = 			ENOBUFS,
      no_child_process = 			ECHILD,

#ifdef ENOLINK
      no_link = 				ENOLINK,
#endif

      no_lock_available = 			ENOLCK,

#ifdef ENODATA
      no_message_available = 			ENODATA, 
#endif

      no_message = 				ENOMSG, 
      no_protocol_option = 			ENOPROTOOPT,
      no_space_on_device = 			ENOSPC,

#ifdef ENOSR
      no_stream_resources = 			ENOSR,
#endif

      no_such_device_or_address = 		ENXIO,
      no_such_device = 				ENODEV,
      no_such_file_or_directory = 		ENOENT,
      no_such_process = 			ESRCH,
      not_a_directory = 			ENOTDIR,
      not_a_socket = 				ENOTSOCK,

#ifdef ENOSTR
      not_a_stream = 				ENOSTR,
#endif

      not_connected = 				ENOTCONN,
      not_enough_memory = 			ENOMEM,

#ifdef ENOTSUP
      not_supported = 				ENOTSUP,
#endif

#if defined(ECANCELED)
      operation_canceled = 			ECANCELED,
#endif

      operation_in_progress = 			EINPROGRESS,
      operation_not_permitted = 		EPERM,
      operation_not_supported = 		EOPNOTSUPP,
      operation_would_block = 			EWOULDBLOCK,

#if defined(EOWNERDEAD)
      owner_dead = 				EOWNERDEAD,
#endif

      permission_denied = 			EACCES,

#if defined(EPROTO)
      protocol_error = 				EPROTO,
#endif

      protocol_not_supported = 			EPROTONOSUPPORT,
      read_only_file_system = 			EROFS,
      resource_deadlock_would_occur = 		EDEADLK,
      resource_unavailable_try_again = 		EAGAIN,
      result_out_of_range = 			ERANGE,

#if defined(ENOTRECOVERABLE)
      state_not_recoverable = 			ENOTRECOVERABLE,
#endif

#ifdef ETIME
      stream_timeout = 				ETIME,
#endif

#ifdef ETXTBSY
      text_file_busy = 				ETXTBSY,
#endif

      timed_out = 				ETIMEDOUT,
      too_many_files_open_in_system = 		ENFILE,
      too_many_files_open = 			EMFILE,
      too_many_links = 				EMLINK,
      too_many_symbolic_link_levels = 		ELOOP,

#ifdef EOVERFLOW
      value_too_large = 			EOVERFLOW,
#endif

      wrong_protocol_type = 			EPROTOTYPE
    };
};

// 1.0.5 B-UP1（task-27）：GCC 6.4 的 `<system_error>` 只对 `errc` 本身特化
// `is_error_condition_enum`（std 里 errc 是 enum class，特化对象就是 `errc`）。
// 本库 errc 是 `struct errc { enum _enum {...}; }` 的 scoped enum 模拟，枚举值
// 的静态类型是 `errc::_enum`；为同时保持 `error_condition ec = errc::x;` 可用
// （特化 `_enum`）与 libstdc++ 的 trait 可观察值（特化 `errc`），这里**双特化**。
// 边界：`errc` 是 struct 而非 enum（kind 仍是模拟），`is_error_code_enum<errc>`
// 仍为 false（与 GCC 6.4 一致）。
template <>
struct is_error_condition_enum<errc> : public true_type
{
};

template <>
struct is_error_condition_enum<errc::_enum> : public true_type
{
};

class error_category
{
 public:
  // 1.1.6（P0）：C++14 [syserr.errcat.overview]/1 与 GCC 6.4 基线把默认构造
  // 声明为 `constexpr error_category() noexcept;`；C++14 模式恢复 constexpr
  // （C++98/11 展开为空，登记 B 类边界）。
  CXX14_DETAIL_CONSTEXPR error_category() CXX14_DETAIL_NOEXCEPT { }

  virtual ~error_category() CXX14_DETAIL_NOEXCEPT { }

  virtual const char *
  name() const CXX14_DETAIL_NOEXCEPT = 0;

  virtual ::std::string
  message(int) const = 0;

  virtual error_condition
  default_error_condition(int __i) const CXX14_DETAIL_NOEXCEPT;

  virtual bool
  equivalent(int __i, const error_condition &__cond) const CXX14_DETAIL_NOEXCEPT;

  virtual bool
  equivalent(const error_code &__code, int __i) const CXX14_DETAIL_NOEXCEPT;

  bool
  operator<(const error_category &__other) const CXX14_DETAIL_NOEXCEPT
  { return this < &__other; }

  bool
  operator==(const error_category &__other) const CXX14_DETAIL_NOEXCEPT
  { return this == &__other; }

  bool
  operator!=(const error_category &__other) const CXX14_DETAIL_NOEXCEPT
  { return this != &__other; }

 private:
  // GCC: error_category(const error_category&) = delete;
  error_category(const error_category &);
  error_category &operator=(const error_category &);
};

// DR 890.
const error_category &system_category() CXX14_DETAIL_NOEXCEPT;
const error_category &generic_category() CXX14_DETAIL_NOEXCEPT;

error_code make_error_code(errc::_enum) CXX14_DETAIL_NOEXCEPT;

/* 1.1.10（P0）：GCC 6.4 `<system_error>:131/196` 提供的是 `make_error_code(errc)`
   （实参是 scoped enum 类型本身；C++14 的 `errc{}`/`errc()` 值初始化为 0）。
   本库 `errc` 为 `struct errc { enum _enum {...}; }` 模拟，`errc{}` 是合法聚合
   值初始化；只提供 `errc::_enum` 重载会使模板构造/赋值体内的
   `make_error_condition(__e)`/`make_error_code(__e)` 在 `_ErrorConditionEnum = errc`
   时硬错（`error_condition ec = errc{};`、`ec = errc{}`、`make_error_condition(errc{})`、
   `make_error_code(errc{})` 全部无法编译），比 GCC 6.4/std 严格。补同形 `errc` 重载：
   `errc` 为空聚合，唯一可构造值对应参考实现的 `static_cast<int>(errc{}) == 0`，
   故返回 `(0, generic_category())`。`is_error_code_enum<errc>` 保持 false，
   `error_code ec = errc{}`/`error_code(errc{})` 仍被拒（与 GCC 6.4/std 一致）。 */
error_code make_error_code(errc) CXX14_DETAIL_NOEXCEPT;

namespace detail
{
namespace error
{

/* 1.1.9：C++98 模板构造 SFINAE 的默认实参防护（与 tuple 1.1.3 的
   __tuple_ctor_pass、pair 1.1.4 的 __pair_ctor_pass、chrono 1.1.3 的
   __chrono_ctor_pass 同因同治）。
   GCC 6.4 把 error_code / error_condition 的枚举模板构造约束写在**模板默认
   实参**上（`template<typename _E, typename = enable_if<is_error_*_enum<_E>::value>::type>`，
   C++11 特性，C++98 不可写）；本库改用「enable_if 形参」。若该形参写成
   `enable_if<..., void>::type * = 0`，默认值 0 是空指针常量，会让 C++14 明确
   禁止的多参调用（`error_condition(errc::x, 0)`、已特化 trait 的用户枚举
   `error_code(user_errc::x, 0)`，以及 `nullptr` 同形）静默可编译——比 GCC 6.4
   和宿主 std 宽松。改为**类类型默认实参**后：合法单参调用由默认实参
   __error_ctor_pass() 填充；越权调用里的 0/指针/整数不能转换为空类 ->
   重载不可行（与 GCC 6.4/std 同样拒绝）；约束不满足时
   enable_if<false, ...>::type 仍缺失，在模板实参替换阶段 SFINAE 掉。
   默认构造声明为私有、仅对 error_code/error_condition 友元开放，使
   `error_condition(errc::x, {})`、`error_code(user_errc::x, {})` 这类空
   花括号实参也不能借默认构造越权（std/GCC 6.4 拒绝）；公开调用仍只用
   省略第二实参或写完整合法实参。拷贝构造保持公开：AppleClang 17 严格
   C++98 要求按值传递默认实参的临时量具有可访问拷贝构造
   （`-Wbind-to-temporary-copy`）；公开拷贝构造不开放 `{}` 越权（仍受
   私有默认构造约束）。 */
struct __error_ctor_pass
{
  __error_ctor_pass(const __error_ctor_pass &) CXX14_DETAIL_NOEXCEPT { }

 private:
  __error_ctor_pass() CXX14_DETAIL_NOEXCEPT { }
  friend struct ::cxx14::error_code;
  friend struct ::cxx14::error_condition;
};

} // namespace error
} // namespace detail

// Implementation-specific error identification
struct error_code
{
  error_code() CXX14_DETAIL_NOEXCEPT
    : _M_value(0), _M_cat(&system_category()) { }

  error_code(int __v, const error_category &__cat) CXX14_DETAIL_NOEXCEPT
    : _M_value(__v), _M_cat(&__cat) { }

  template <typename _ErrorCodeEnum>
  error_code(_ErrorCodeEnum __e,
	     typename cxx14::enable_if<
	       is_error_code_enum<_ErrorCodeEnum>::value,
	       detail::error::__error_ctor_pass>::type
	       = detail::error::__error_ctor_pass()) CXX14_DETAIL_NOEXCEPT
  { *this = make_error_code(__e); }

  void
  assign(int __v, const error_category &__cat) CXX14_DETAIL_NOEXCEPT
  {
    _M_value = __v;
    _M_cat = &__cat;
  }

  void
  clear() CXX14_DETAIL_NOEXCEPT
  { assign(0, system_category()); }

  // DR 804.
  template <typename _ErrorCodeEnum>
  typename cxx14::enable_if<is_error_code_enum<_ErrorCodeEnum>::value,
			    error_code &>::type
  operator=(_ErrorCodeEnum __e) CXX14_DETAIL_NOEXCEPT
  { return *this = make_error_code(__e); }

  int
  value() const CXX14_DETAIL_NOEXCEPT { return _M_value; }

  const error_category &
  category() const CXX14_DETAIL_NOEXCEPT { return *_M_cat; }

  error_condition
  default_error_condition() const CXX14_DETAIL_NOEXCEPT;

  ::std::string
  message() const
  { return category().message(value()); }

  // C++11 explicit operator bool → C++98 安全 bool。
  typedef void (error_code::*_Bool_type)() const;
  void _Bool_dummy() const CXX14_DETAIL_NOEXCEPT { }
  operator _Bool_type() const CXX14_DETAIL_NOEXCEPT
  { return _M_value != 0 ? &error_code::_Bool_dummy : 0; }

 private:
  int            		_M_value;
  const error_category* 	_M_cat;
};

// 19.4.2.6 non-member functions
inline error_code
make_error_code(errc::_enum __e) CXX14_DETAIL_NOEXCEPT
{ return error_code(static_cast<int>(__e), generic_category()); }

/* 1.1.10（P0）见前向声明处注释：补 GCC 6.4 `<system_error>:196-197` 的 `errc`
   重载；`errc` 是空聚合，值初始化值 0。 */
inline error_code
make_error_code(errc) CXX14_DETAIL_NOEXCEPT
{ return error_code(0, generic_category()); }

inline bool
operator<(const error_code &__lhs, const error_code &__rhs) CXX14_DETAIL_NOEXCEPT
{
  return (__lhs.category() < __rhs.category()
	  || (__lhs.category() == __rhs.category()
	      && __lhs.value() < __rhs.value()));
}

template <typename _CharT, typename _Traits>
::std::basic_ostream<_CharT, _Traits> &
operator<<(::std::basic_ostream<_CharT, _Traits> &__os, const error_code &__e)
{ return (__os << __e.category().name() << ':' << __e.value()); }

error_condition make_error_condition(errc::_enum) CXX14_DETAIL_NOEXCEPT;

/* 1.1.10（P0）：与 make_error_code(errc) 同因；GCC 6.4 `<system_error>:212/270`。 */
error_condition make_error_condition(errc) CXX14_DETAIL_NOEXCEPT;

// Portable error identification
struct error_condition
{
  error_condition() CXX14_DETAIL_NOEXCEPT
    : _M_value(0), _M_cat(&generic_category()) { }

  error_condition(int __v, const error_category &__cat) CXX14_DETAIL_NOEXCEPT
    : _M_value(__v), _M_cat(&__cat) { }

  template <typename _ErrorConditionEnum>
  error_condition(_ErrorConditionEnum __e,
		  typename cxx14::enable_if<
		    is_error_condition_enum<_ErrorConditionEnum>::value,
		    detail::error::__error_ctor_pass>::type
		    = detail::error::__error_ctor_pass()) CXX14_DETAIL_NOEXCEPT
  { *this = make_error_condition(__e); }

  void
  assign(int __v, const error_category &__cat) CXX14_DETAIL_NOEXCEPT
  {
    _M_value = __v;
    _M_cat = &__cat;
  }

  // DR 804.
  template <typename _ErrorConditionEnum>
  typename cxx14::enable_if<is_error_condition_enum<
			      _ErrorConditionEnum>::value, error_condition &>::type
  operator=(_ErrorConditionEnum __e) CXX14_DETAIL_NOEXCEPT
  { return *this = make_error_condition(__e); }

  void
  clear() CXX14_DETAIL_NOEXCEPT
  { assign(0, generic_category()); }

  // 19.4.3.4 observers
  int
  value() const CXX14_DETAIL_NOEXCEPT { return _M_value; }

  const error_category &
  category() const CXX14_DETAIL_NOEXCEPT { return *_M_cat; }

  ::std::string
  message() const
  { return category().message(value()); }

  // C++11 explicit operator bool → C++98 安全 bool。
  typedef void (error_condition::*_Bool_type)() const;
  void _Bool_dummy() const CXX14_DETAIL_NOEXCEPT { }
  operator _Bool_type() const CXX14_DETAIL_NOEXCEPT
  { return _M_value != 0 ? &error_condition::_Bool_dummy : 0; }

 private:
  int 			_M_value;
  const error_category* 	_M_cat;
};

// 19.4.3.6 non-member functions
inline error_condition
make_error_condition(errc::_enum __e) CXX14_DETAIL_NOEXCEPT
{ return error_condition(static_cast<int>(__e), generic_category()); }

/* 1.1.10（P0）见前向声明处注释：补 GCC 6.4 `<system_error>:270-271` 的 `errc`
   重载；`errc` 是空聚合，值初始化值 0。 */
inline error_condition
make_error_condition(errc) CXX14_DETAIL_NOEXCEPT
{ return error_condition(0, generic_category()); }

inline bool
operator<(const error_condition &__lhs,
	  const error_condition &__rhs) CXX14_DETAIL_NOEXCEPT
{
  return (__lhs.category() < __rhs.category()
	  || (__lhs.category() == __rhs.category()
	      && __lhs.value() < __rhs.value()));
}

// 19.4.4 Comparison operators
inline bool
operator==(const error_code &__lhs, const error_code &__rhs) CXX14_DETAIL_NOEXCEPT
{ return (__lhs.category() == __rhs.category()
	  && __lhs.value() == __rhs.value()); }

inline bool
operator==(const error_code &__lhs, const error_condition &__rhs) CXX14_DETAIL_NOEXCEPT
{
  return (__lhs.category().equivalent(__lhs.value(), __rhs)
	  || __rhs.category().equivalent(__lhs, __rhs.value()));
}

inline bool
operator==(const error_condition &__lhs, const error_code &__rhs) CXX14_DETAIL_NOEXCEPT
{
  return (__rhs.category().equivalent(__rhs.value(), __lhs)
	  || __lhs.category().equivalent(__rhs, __lhs.value()));
}

inline bool
operator==(const error_condition &__lhs,
	   const error_condition &__rhs) CXX14_DETAIL_NOEXCEPT
{
  return (__lhs.category() == __rhs.category()
	  && __lhs.value() == __rhs.value());
}

inline bool
operator!=(const error_code &__lhs, const error_code &__rhs) CXX14_DETAIL_NOEXCEPT
{ return !(__lhs == __rhs); }

inline bool
operator!=(const error_code &__lhs, const error_condition &__rhs) CXX14_DETAIL_NOEXCEPT
{ return !(__lhs == __rhs); }

inline bool
operator!=(const error_condition &__lhs, const error_code &__rhs) CXX14_DETAIL_NOEXCEPT
{ return !(__lhs == __rhs); }

inline bool
operator!=(const error_condition &__lhs,
	   const error_condition &__rhs) CXX14_DETAIL_NOEXCEPT
{ return !(__lhs == __rhs); }

/**
 *  @brief Thrown to indicate error code of underlying system.
 *
 *  @ingroup exceptions
 */
class system_error : public ::std::runtime_error
{
 private:
  error_code 	_M_code;

 public:
  system_error(error_code __ec = error_code())
    : runtime_error(__ec.message()), _M_code(__ec) { }

  system_error(error_code __ec, const ::std::string &__what)
    : runtime_error(__what + ": " + __ec.message()), _M_code(__ec) { }

  system_error(error_code __ec, const char *__what)
    : runtime_error(__what + (": " + __ec.message())), _M_code(__ec) { }

  system_error(int __v, const error_category &__ecat, const char *__what)
    : runtime_error(__what + (": " + error_code(__v, __ecat).message())),
      _M_code(__v, __ecat) { }

  system_error(int __v, const error_category &__ecat)
    : runtime_error(error_code(__v, __ecat).message()),
      _M_code(__v, __ecat) { }

  system_error(int __v, const error_category &__ecat, const ::std::string &__what)
    : runtime_error(__what + ": " + error_code(__v, __ecat).message()),
      _M_code(__v, __ecat) { }

  virtual ~system_error() CXX14_DETAIL_NOEXCEPT { }

  const error_code &
  code() const CXX14_DETAIL_NOEXCEPT { return _M_code; }

  // C++14 [syserr.syserr.members] 要求 system_error::what() 为 noexcept；
  // 宿主 std::runtime_error 的 what() 异常规范在部分实现（如 MSVC STL）
  // 并非无条件不抛，故显式覆写并返回宿主 runtime_error 的文本。
  // 1.1.7：补 CXX14_DETAIL_OVERRIDE，C++14 档由编译器校验覆盖的签名/返回型/
  // 异常规范与 std::runtime_error::what() 一致（C++98/11 宏展开为空）。
  const char *
  what() const CXX14_DETAIL_NOEXCEPT CXX14_DETAIL_OVERRIDE
  { return ::std::runtime_error::what(); }
};

// 实现（GCC: libstdc++ src/c++11/system_error.cc 的 C++14 语义；inline）
namespace __detail_system_error
{

/* errno → 文本。GCC 原文在 libstdc++ 编译单元里用 switch 表/strerror；
 * 本库 C++98 头内取宿主 strerror 文本（见文件头注释的文档化差异）。
 *
 * cxx14 适配：MSVC CRT 把 ::std::strerror 标记为 deprecated
 * （C4996，/W3 起告警）且业务头不写 pragma；MSVC 下改用 UCRT 推荐的
 * strerror_s（同一错误文本表，语义等价），非 MSVC 平台保持 std::strerror。 */
inline ::std::string
__errno_message(int __i)
{
#if CXX14_COMPILER_HAS_STRERROR_S
  char __buf[128];
  if (::strerror_s(__buf, sizeof(__buf), __i) == 0)
    return ::std::string(__buf);
  return ::std::string("Unknown error");
#else
  return ::std::strerror(__i);
#endif
}

class _Generic_error_category : public error_category
{
 public:
  virtual const char *
  name() const CXX14_DETAIL_NOEXCEPT CXX14_DETAIL_OVERRIDE
  { return "generic"; }

  virtual ::std::string
  message(int __i) const CXX14_DETAIL_OVERRIDE
  { return __errno_message(__i); }

  virtual error_condition
  default_error_condition(int __i) const CXX14_DETAIL_NOEXCEPT CXX14_DETAIL_OVERRIDE
  { return error_condition(__i, *this); }
};

class _System_error_category : public error_category
{
 public:
  virtual const char *
  name() const CXX14_DETAIL_NOEXCEPT CXX14_DETAIL_OVERRIDE
  { return "system"; }

  virtual ::std::string
  message(int __i) const CXX14_DETAIL_OVERRIDE
  { return __errno_message(__i); }

  virtual error_condition
  default_error_condition(int __i) const CXX14_DETAIL_NOEXCEPT CXX14_DETAIL_OVERRIDE
  { return error_condition(__i, generic_category()); }

  virtual bool
  equivalent(int __i, const error_condition &__cond) const CXX14_DETAIL_NOEXCEPT
  CXX14_DETAIL_OVERRIDE
  {
    /* [syserr.errcat.virtuals]/8：system_category 把 errno 值先经
     * default_error_condition 转成 generic 条件再比较；不再 OR 基类默认
     * 实现（基类默认会把 system 条件的 error_condition 也判等，与 std 不符）。 */
    return default_error_condition(__i) == __cond;
  }

  virtual bool
  equivalent(const error_code &__code, int __i) const CXX14_DETAIL_NOEXCEPT
  CXX14_DETAIL_OVERRIDE
  {
    /* [syserr.errcat.virtuals]/7 默认行为：类别必须相同且值相等。
     * 不能再用 `default_error_condition(__i) == __code` 作为附加操作数，否则
     * system_category().equivalent(error_code(ENOENT, generic), ENOENT) 会返回
     * true（std C++14 为 false）——那会把 code↔condition 的等价方向搞混。 */
    return *this == __code.category() && __code.value() == __i;
  }
};

inline const error_category &
__generic_category_singleton()
{
  static _Generic_error_category __cat;
  return __cat;
}

inline const error_category &
__system_category_singleton()
{
  static _System_error_category __cat;
  return __cat;
}

} // namespace __detail_system_error

inline const error_category &
generic_category() CXX14_DETAIL_NOEXCEPT
{ return __detail_system_error::__generic_category_singleton(); }

inline const error_category &
system_category() CXX14_DETAIL_NOEXCEPT
{ return __detail_system_error::__system_category_singleton(); }

inline error_condition
error_category::default_error_condition(int __i) const CXX14_DETAIL_NOEXCEPT
{ return error_condition(__i, *this); }

inline bool
error_category::equivalent(int __i, const error_condition &__cond) const CXX14_DETAIL_NOEXCEPT
{ return default_error_condition(__i) == __cond; }

inline bool
error_category::equivalent(const error_code &__code, int __i) const CXX14_DETAIL_NOEXCEPT
{ return *this == __code.category() && __code.value() == __i; }

inline error_condition
error_code::default_error_condition() const CXX14_DETAIL_NOEXCEPT
{ return category().default_error_condition(value()); }

// 私有异常助手（GCC: bits/functexcept.h 的 __throw_system_error 等）
CXX14_NORETURN inline void
__throw_system_error(int __ev)
{
  // cxx14 适配：-fno-exceptions 下无 throw 语法；本助手是
  // "抛 system_error"的唯一入口，无法诚实抛出时退化为 abort()（保持
  // CXX14_NORETURN 契约，且使 <cxx14/error/error.hpp> 在该开关下可编译）。
#if CXX14_COMPILER_HAS_EXCEPTIONS
  throw system_error(error_code(__ev, system_category()));
#else
  (void)__ev;
  CXX14_BUILTIN_ABORT();
#endif
}

// runtime_error/invalid_argument/out_of_range/logic_error 的唯一实现
// 见 <detail/error/throw_helpers.hpp>，这里只做 using 转发；
// __throw_system_error 依赖 cxx14::system_error 类型，保留在本头。
using detail::error::__throw_runtime_error;
using detail::error::__throw_invalid_argument;
using detail::error::__throw_out_of_range;
using detail::error::__throw_logic_error;

} // namespace cxx14

#endif // CXX14_ERROR_SYSTEM_ERROR_HPP
