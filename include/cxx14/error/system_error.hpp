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
  error_category(const error_category &);
  error_category &operator=(const error_category &);
};

const error_category &system_category() CXX14_DETAIL_NOEXCEPT;
const error_category &generic_category() CXX14_DETAIL_NOEXCEPT;

error_code make_error_code(errc::_enum) CXX14_DETAIL_NOEXCEPT;

error_code make_error_code(errc) CXX14_DETAIL_NOEXCEPT;

namespace detail
{
namespace error
{

struct __error_ctor_pass
{
  __error_ctor_pass(const __error_ctor_pass &) CXX14_DETAIL_NOEXCEPT { }

 private:
  __error_ctor_pass() CXX14_DETAIL_NOEXCEPT { }
  friend struct ::cxx14::error_code;
  friend struct ::cxx14::error_condition;
};

}
}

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

  typedef void (error_code::*_Bool_type)() const;
  void _Bool_dummy() const CXX14_DETAIL_NOEXCEPT { }
  operator _Bool_type() const CXX14_DETAIL_NOEXCEPT
  { return _M_value != 0 ? &error_code::_Bool_dummy : 0; }

 private:
  int            		_M_value;
  const error_category* 	_M_cat;
};

inline error_code
make_error_code(errc::_enum __e) CXX14_DETAIL_NOEXCEPT
{ return error_code(static_cast<int>(__e), generic_category()); }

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

error_condition make_error_condition(errc) CXX14_DETAIL_NOEXCEPT;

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

  template <typename _ErrorConditionEnum>
  typename cxx14::enable_if<is_error_condition_enum<
			      _ErrorConditionEnum>::value, error_condition &>::type
  operator=(_ErrorConditionEnum __e) CXX14_DETAIL_NOEXCEPT
  { return *this = make_error_condition(__e); }

  void
  clear() CXX14_DETAIL_NOEXCEPT
  { assign(0, generic_category()); }

  int
  value() const CXX14_DETAIL_NOEXCEPT { return _M_value; }

  const error_category &
  category() const CXX14_DETAIL_NOEXCEPT { return *_M_cat; }

  ::std::string
  message() const
  { return category().message(value()); }

  typedef void (error_condition::*_Bool_type)() const;
  void _Bool_dummy() const CXX14_DETAIL_NOEXCEPT { }
  operator _Bool_type() const CXX14_DETAIL_NOEXCEPT
  { return _M_value != 0 ? &error_condition::_Bool_dummy : 0; }

 private:
  int 			_M_value;
  const error_category* 	_M_cat;
};

inline error_condition
make_error_condition(errc::_enum __e) CXX14_DETAIL_NOEXCEPT
{ return error_condition(static_cast<int>(__e), generic_category()); }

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

  const char *
  what() const CXX14_DETAIL_NOEXCEPT CXX14_DETAIL_OVERRIDE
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
    return default_error_condition(__i) == __cond;
  }

  virtual bool
  equivalent(const error_code &__code, int __i) const CXX14_DETAIL_NOEXCEPT
  CXX14_DETAIL_OVERRIDE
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
