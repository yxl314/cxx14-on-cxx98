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

#ifndef CXX14_ERROR_SYSTEM_ERROR_HPP
#define CXX14_ERROR_SYSTEM_ERROR_HPP 1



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

// 2.0.0 v17（w7 mingw-w64 4.5.4-era 宿主头实测）：errno 宏按宿主能力可选提供——
// 老 mingw-w64 头无网络族映射（EADDRINUSE 等 24 宏缺失即编译墙）。errc 枚举成员
// 统一 #ifdef 守卫（原 EBADMSG/EPROTO/ETIME 等 10 项先例的推广）：宏存在的主机
// 枚举集合与修复前逐位一致（零行为漂移），缺宏主机该成员不提供=能力子集降级，
// 与 std 对宿主可选错误码的处理语义一致。枚举项文本与顺序保持不动。
struct errc
{
  enum _enum
    {
#ifdef EAFNOSUPPORT
      address_family_not_supported = 		EAFNOSUPPORT,
#endif
#ifdef EADDRINUSE
      address_in_use = 				EADDRINUSE,
#endif
#ifdef EADDRNOTAVAIL
      address_not_available = 			EADDRNOTAVAIL,
#endif
#ifdef EISCONN
      already_connected = 			EISCONN,
#endif
#ifdef E2BIG
      argument_list_too_long = 			E2BIG,
#endif
#ifdef EDOM
      argument_out_of_domain = 			EDOM,
#endif
#ifdef EFAULT
      bad_address = 				EFAULT,
#endif
#ifdef EBADF
      bad_file_descriptor = 			EBADF,
#endif

#ifdef EBADMSG
      bad_message = 				EBADMSG,
#endif

#ifdef EPIPE
      broken_pipe = 				EPIPE,
#endif
#ifdef ECONNABORTED
      connection_aborted = 			ECONNABORTED,
#endif
#ifdef EALREADY
      connection_already_in_progress = 		EALREADY,
#endif
#ifdef ECONNREFUSED
      connection_refused = 			ECONNREFUSED,
#endif
#ifdef ECONNRESET
      connection_reset = 			ECONNRESET,
#endif
#ifdef EXDEV
      cross_device_link = 			EXDEV,
#endif
#ifdef EDESTADDRREQ
      destination_address_required = 		EDESTADDRREQ,
#endif
#ifdef EBUSY
      device_or_resource_busy = 		EBUSY,
#endif
#ifdef ENOTEMPTY
      directory_not_empty = 			ENOTEMPTY,
#endif
#ifdef ENOEXEC
      executable_format_error = 		ENOEXEC,
#endif
#ifdef EEXIST
      file_exists = 	       			EEXIST,
#endif
#ifdef EFBIG
      file_too_large = 				EFBIG,
#endif
#ifdef ENAMETOOLONG
      filename_too_long = 			ENAMETOOLONG,
#endif
#ifdef ENOSYS
      function_not_supported = 			ENOSYS,
#endif
#ifdef EHOSTUNREACH
      host_unreachable = 			EHOSTUNREACH,
#endif

#ifdef EIDRM
      identifier_removed = 			EIDRM,
#endif

#ifdef EILSEQ
      illegal_byte_sequence = 			EILSEQ,
#endif
#ifdef ENOTTY
      inappropriate_io_control_operation = 	ENOTTY,
#endif
#ifdef EINTR
      interrupted = 				EINTR,
#endif
#ifdef EINVAL
      invalid_argument = 			EINVAL,
#endif
#ifdef ESPIPE
      invalid_seek = 				ESPIPE,
#endif
#ifdef EIO
      io_error = 				EIO,
#endif
#ifdef EISDIR
      is_a_directory = 				EISDIR,
#endif
#ifdef EMSGSIZE
      message_size = 				EMSGSIZE,
#endif
#ifdef ENETDOWN
      network_down = 				ENETDOWN,
#endif
#ifdef ENETRESET
      network_reset = 				ENETRESET,
#endif
#ifdef ENETUNREACH
      network_unreachable = 			ENETUNREACH,
#endif
#ifdef ENOBUFS
      no_buffer_space = 			ENOBUFS,
#endif
#ifdef ECHILD
      no_child_process = 			ECHILD,
#endif

#ifdef ENOLINK
      no_link = 				ENOLINK,
#endif

#ifdef ENOLCK
      no_lock_available = 			ENOLCK,
#endif

#ifdef ENODATA
      no_message_available = 			ENODATA, 
#endif

#ifdef ENOMSG
      no_message = 				ENOMSG, 
#endif
#ifdef ENOPROTOOPT
      no_protocol_option = 			ENOPROTOOPT,
#endif
#ifdef ENOSPC
      no_space_on_device = 			ENOSPC,
#endif

#ifdef ENOSR
      no_stream_resources = 			ENOSR,
#endif

#ifdef ENXIO
      no_such_device_or_address = 		ENXIO,
#endif
#ifdef ENODEV
      no_such_device = 				ENODEV,
#endif
#ifdef ENOENT
      no_such_file_or_directory = 		ENOENT,
#endif
#ifdef ESRCH
      no_such_process = 			ESRCH,
#endif
#ifdef ENOTDIR
      not_a_directory = 			ENOTDIR,
#endif
#ifdef ENOTSOCK
      not_a_socket = 				ENOTSOCK,
#endif

#ifdef ENOSTR
      not_a_stream = 				ENOSTR,
#endif

#ifdef ENOTCONN
      not_connected = 				ENOTCONN,
#endif
#ifdef ENOMEM
      not_enough_memory = 			ENOMEM,
#endif

#ifdef ENOTSUP
      not_supported = 				ENOTSUP,
#endif

#if defined(ECANCELED)
      operation_canceled = 			ECANCELED,
#endif

#ifdef EINPROGRESS
      operation_in_progress = 			EINPROGRESS,
#endif
#ifdef EPERM
      operation_not_permitted = 		EPERM,
#endif
#ifdef EOPNOTSUPP
      operation_not_supported = 		EOPNOTSUPP,
#endif
#ifdef EWOULDBLOCK
      operation_would_block = 			EWOULDBLOCK,
#endif

#if defined(EOWNERDEAD)
      owner_dead = 				EOWNERDEAD,
#endif

#ifdef EACCES
      permission_denied = 			EACCES,
#endif

#if defined(EPROTO)
      protocol_error = 				EPROTO,
#endif

#ifdef EPROTONOSUPPORT
      protocol_not_supported = 			EPROTONOSUPPORT,
#endif
#ifdef EROFS
      read_only_file_system = 			EROFS,
#endif
#ifdef EDEADLK
      resource_deadlock_would_occur = 		EDEADLK,
#endif
#ifdef EAGAIN
      resource_unavailable_try_again = 		EAGAIN,
#endif
#ifdef ERANGE
      result_out_of_range = 			ERANGE,
#endif

#if defined(ENOTRECOVERABLE)
      state_not_recoverable = 			ENOTRECOVERABLE,
#endif

#ifdef ETIME
      stream_timeout = 				ETIME,
#endif

#ifdef ETXTBSY
      text_file_busy = 				ETXTBSY,
#endif

#ifdef ETIMEDOUT
      timed_out = 				ETIMEDOUT,
#endif
#ifdef ENFILE
      too_many_files_open_in_system = 		ENFILE,
#endif
#ifdef EMFILE
      too_many_files_open = 			EMFILE,
#endif
#ifdef EMLINK
      too_many_links = 				EMLINK,
#endif
#ifdef ELOOP
      too_many_symbolic_link_levels = 		ELOOP,
#endif

#ifdef EOVERFLOW
      value_too_large = 			EOVERFLOW,
#endif

#ifdef EPROTOTYPE
      wrong_protocol_type = 			EPROTOTYPE,
#endif
      // v18：全部 errno 宏缺失的最小宿主下保证枚举非空（空枚举为 UB）。
      // 原末项 EPROTOTYPE 尾逗号补齐（守卫化后枚举末项可变，尾逗号恒在=合法且必需）。
      __cxx14_errc_no_host_errno_values = 0
    };
};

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
  error_category() throw() { }

  virtual ~error_category() throw() { }

  virtual const char *
  name() const throw() = 0;

  virtual ::std::string
  message(int) const = 0;

  virtual error_condition
  default_error_condition(int __i) const throw();

  virtual bool
  equivalent(int __i, const error_condition &__cond) const throw();

  virtual bool
  equivalent(const error_code &__code, int __i) const throw();

  bool
  operator<(const error_category &__other) const throw()
  { return this < &__other; }

  bool
  operator==(const error_category &__other) const throw()
  { return this == &__other; }

  bool
  operator!=(const error_category &__other) const throw()
  { return this != &__other; }

 private:
  error_category(const error_category &);
  error_category &operator=(const error_category &);
};

const error_category &system_category() throw();
const error_category &generic_category() throw();

error_code make_error_code(errc::_enum) throw();

error_code make_error_code(errc) throw();

namespace detail
{
namespace error
{

struct __error_ctor_pass
{
  __error_ctor_pass(const __error_ctor_pass &) throw() { }

 private:
  __error_ctor_pass() throw() { }
  friend struct ::cxx14::error_code;
  friend struct ::cxx14::error_condition;
};

}
}

struct error_code
{
  error_code() throw()
    : _M_value(0), _M_cat(&system_category()) { }

  error_code(int __v, const error_category &__cat) throw()
    : _M_value(__v), _M_cat(&__cat) { }

  template <typename _ErrorCodeEnum>
  error_code(_ErrorCodeEnum __e,
	     typename cxx14::enable_if<
	       is_error_code_enum<_ErrorCodeEnum>::value,
	       detail::error::__error_ctor_pass>::type
	       = detail::error::__error_ctor_pass()) throw()
  { *this = make_error_code(__e); }

  void
  assign(int __v, const error_category &__cat) throw()
  {
    _M_value = __v;
    _M_cat = &__cat;
  }

  void
  clear() throw()
  { assign(0, system_category()); }

  template <typename _ErrorCodeEnum>
  typename cxx14::enable_if<is_error_code_enum<_ErrorCodeEnum>::value,
			    error_code &>::type
  operator=(_ErrorCodeEnum __e) throw()
  { return *this = make_error_code(__e); }

  int
  value() const throw() { return _M_value; }

  const error_category &
  category() const throw() { return *_M_cat; }

  error_condition
  default_error_condition() const throw();

  ::std::string
  message() const
  { return category().message(value()); }

  typedef void (error_code::*_Bool_type)() const;
  void _Bool_dummy() const throw() { }
  operator _Bool_type() const throw()
  { return _M_value != 0 ? &error_code::_Bool_dummy : 0; }

 private:
  int            		_M_value;
  const error_category* 	_M_cat;
};

inline error_code
make_error_code(errc::_enum __e) throw()
{ return error_code(static_cast<int>(__e), generic_category()); }

inline error_code
make_error_code(errc) throw()
{ return error_code(0, generic_category()); }

inline bool
operator<(const error_code &__lhs, const error_code &__rhs) throw()
{
  return (__lhs.category() < __rhs.category()
	  || (__lhs.category() == __rhs.category()
	      && __lhs.value() < __rhs.value()));
}

template <typename _CharT, typename _Traits>
::std::basic_ostream<_CharT, _Traits> &
operator<<(::std::basic_ostream<_CharT, _Traits> &__os, const error_code &__e)
{ return (__os << __e.category().name() << ':' << __e.value()); }

error_condition make_error_condition(errc::_enum) throw();

error_condition make_error_condition(errc) throw();

struct error_condition
{
  error_condition() throw()
    : _M_value(0), _M_cat(&generic_category()) { }

  error_condition(int __v, const error_category &__cat) throw()
    : _M_value(__v), _M_cat(&__cat) { }

  template <typename _ErrorConditionEnum>
  error_condition(_ErrorConditionEnum __e,
		  typename cxx14::enable_if<
		    is_error_condition_enum<_ErrorConditionEnum>::value,
		    detail::error::__error_ctor_pass>::type
		    = detail::error::__error_ctor_pass()) throw()
  { *this = make_error_condition(__e); }

  void
  assign(int __v, const error_category &__cat) throw()
  {
    _M_value = __v;
    _M_cat = &__cat;
  }

  template <typename _ErrorConditionEnum>
  typename cxx14::enable_if<is_error_condition_enum<
			      _ErrorConditionEnum>::value, error_condition &>::type
  operator=(_ErrorConditionEnum __e) throw()
  { return *this = make_error_condition(__e); }

  void
  clear() throw()
  { assign(0, generic_category()); }

  int
  value() const throw() { return _M_value; }

  const error_category &
  category() const throw() { return *_M_cat; }

  ::std::string
  message() const
  { return category().message(value()); }

  typedef void (error_condition::*_Bool_type)() const;
  void _Bool_dummy() const throw() { }
  operator _Bool_type() const throw()
  { return _M_value != 0 ? &error_condition::_Bool_dummy : 0; }

 private:
  int 			_M_value;
  const error_category* 	_M_cat;
};

inline error_condition
make_error_condition(errc::_enum __e) throw()
{ return error_condition(static_cast<int>(__e), generic_category()); }

inline error_condition
make_error_condition(errc) throw()
{ return error_condition(0, generic_category()); }

inline bool
operator<(const error_condition &__lhs,
	  const error_condition &__rhs) throw()
{
  return (__lhs.category() < __rhs.category()
	  || (__lhs.category() == __rhs.category()
	      && __lhs.value() < __rhs.value()));
}

inline bool
operator==(const error_code &__lhs, const error_code &__rhs) throw()
{ return (__lhs.category() == __rhs.category()
	  && __lhs.value() == __rhs.value()); }

inline bool
operator==(const error_code &__lhs, const error_condition &__rhs) throw()
{
  return (__lhs.category().equivalent(__lhs.value(), __rhs)
	  || __rhs.category().equivalent(__lhs, __rhs.value()));
}

inline bool
operator==(const error_condition &__lhs, const error_code &__rhs) throw()
{
  return (__rhs.category().equivalent(__rhs.value(), __lhs)
	  || __lhs.category().equivalent(__rhs, __lhs.value()));
}

inline bool
operator==(const error_condition &__lhs,
	   const error_condition &__rhs) throw()
{
  return (__lhs.category() == __rhs.category()
	  && __lhs.value() == __rhs.value());
}

inline bool
operator!=(const error_code &__lhs, const error_code &__rhs) throw()
{ return !(__lhs == __rhs); }

inline bool
operator!=(const error_code &__lhs, const error_condition &__rhs) throw()
{ return !(__lhs == __rhs); }

inline bool
operator!=(const error_condition &__lhs, const error_code &__rhs) throw()
{ return !(__lhs == __rhs); }

inline bool
operator!=(const error_condition &__lhs,
	   const error_condition &__rhs) throw()
{ return !(__lhs == __rhs); }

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

  virtual ~system_error() throw() { }

  const error_code &
  code() const throw() { return _M_code; }

  const char *
  what() const throw()
  { return ::std::runtime_error::what(); }
};

namespace __detail_system_error
{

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
  name() const throw()
  { return "generic"; }

  virtual ::std::string
  message(int __i) const
  { return __errno_message(__i); }

  virtual error_condition
  default_error_condition(int __i) const throw()
  { return error_condition(__i, *this); }
};

class _System_error_category : public error_category
{
 public:
  virtual const char *
  name() const throw()
  { return "system"; }

  virtual ::std::string
  message(int __i) const
  { return __errno_message(__i); }

  virtual error_condition
  default_error_condition(int __i) const throw()
  { return error_condition(__i, generic_category()); }

  virtual bool
  equivalent(int __i, const error_condition &__cond) const throw()
 
  {
    return default_error_condition(__i) == __cond;
  }

  virtual bool
  equivalent(const error_code &__code, int __i) const throw()
 
  {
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

}

inline const error_category &
generic_category() throw()
{ return __detail_system_error::__generic_category_singleton(); }

inline const error_category &
system_category() throw()
{ return __detail_system_error::__system_category_singleton(); }

inline error_condition
error_category::default_error_condition(int __i) const throw()
{ return error_condition(__i, *this); }

inline bool
error_category::equivalent(int __i, const error_condition &__cond) const throw()
{ return default_error_condition(__i) == __cond; }

inline bool
error_category::equivalent(const error_code &__code, int __i) const throw()
{ return *this == __code.category() && __code.value() == __i; }

inline error_condition
error_code::default_error_condition() const throw()
{ return category().default_error_condition(value()); }

CXX14_NORETURN inline void
__throw_system_error(int __ev)
{
#if CXX14_COMPILER_HAS_EXCEPTIONS
  throw system_error(error_code(__ev, system_category()));
#else
  (void)__ev;
  CXX14_BUILTIN_ABORT();
#endif
}

using detail::error::__throw_runtime_error;
using detail::error::__throw_invalid_argument;
using detail::error::__throw_out_of_range;
using detail::error::__throw_logic_error;

}

#endif
