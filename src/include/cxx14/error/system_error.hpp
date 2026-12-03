// -*- C++ -*-
// <system_error> —— 由 GCC 6.4 libstdc++ C++14 分支改造。
//
// 参考源（只读，C++14 分支）：
//   src/third_party/gcc-6.4/include/c++/6/system_error
//   src/third_party/gcc-6.4/include/aarch64-linux-gnu/c++/6/bits/error_constants.h
//
// 改造口径（task-38 §0）：
//   * 保留 error_category / error_code / error_condition / system_error 的
//     类名、成员名、函数名、参数名、注释与比较/虚函数控制流；
//   * C++11 设施 C++98 化：
//       - `enum class errc`→`struct errc { enum _enum { ... }; }`（C++98 无
//         scoped enum；保持 `errc::xxx` 拼写）；
//       - `noexcept`→`throw()`；`constexpr` 删除；`= delete`→私有声明；
//       - `explicit operator bool`→安全 bool 成员指针惯用法；
//       - `string`（COW/SSO ABI 分支）→C++98 `std::string` 单实现；
//       - `error_category` 的 `_M_message` ABI 双虚函数→单一 `message`；
//       - `hash<error_code>` 特化（C++11）→跳过（本库暂无 <functional> 公共面）；
//       - `is_error_code_enum`/`is_error_condition_enum`→cxx14 布尔 traits；
//   * 消息串：GCC 的 `generic_category().message` 在 libstdc++ 编译单元里用
//     switch 表；本库 C++98 头内改为宿主 `strerror`（对系统错误码等价，对
//     generic_category 取同一 errno 文本；MSVC 下改用推荐写法 `strerror_s`，
//     规避 C4996 告警——BUG-ERROR-008），越界值的文本为实现定义差异，见
//     docs/cxx14兼容说明.md 的记录；
//   * `errc` 常量表逐项拷贝 bits/error_constants.h（保留条件编译项）；
//   * `-fno-exceptions`（CXX14_COMPILER_HAS_EXCEPTIONS==0）下 `__throw_system_error`
//     退化为 abort()，使 error 聚合头仍可编译（BUG-ERROR-007）。

#ifndef _CXX14_ERROR_SYSTEM_ERROR_HPP
#define _CXX14_ERROR_SYSTEM_ERROR_HPP 1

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

using ::std::string;  // 宿主 std（ext_shim 的 cxx14::std 不引入 <string>）

struct error_code;
struct error_condition;
class system_error;

/// is_error_code_enum
template <typename _Tp>
struct is_error_code_enum : public false_type
{
};

/// is_error_condition_enum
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

template <>
struct is_error_condition_enum<errc::_enum> : public true_type
{
};

/// error_category
class error_category
{
 public:
  error_category() throw() { }

  virtual ~error_category() throw() { }

  virtual const char *
  name() const throw() = 0;

  virtual string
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
  // GCC: error_category(const error_category&) = delete;
  error_category(const error_category &);
  error_category &operator=(const error_category &);
};

// DR 890.
const error_category &system_category() throw();
const error_category &generic_category() throw();

error_code make_error_code(errc::_enum) throw();

/// error_code
// Implementation-specific error identification
struct error_code
{
  error_code() throw()
    : _M_value(0), _M_cat(&system_category()) { }

  error_code(int __v, const error_category &__cat) throw()
    : _M_value(__v), _M_cat(&__cat) { }

  template <typename _ErrorCodeEnum>
  error_code(_ErrorCodeEnum __e,
	     typename cxx14::enable_if<
	       is_error_code_enum<_ErrorCodeEnum>::value>::type * = 0) throw()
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

  // DR 804.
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

  string
  message() const
  { return category().message(value()); }

  // C++11 explicit operator bool → C++98 安全 bool。
  typedef void (error_code::*_Bool_type)() const;
  void _Bool_dummy() const throw() { }
  operator _Bool_type() const throw()
  { return _M_value != 0 ? &error_code::_Bool_dummy : 0; }

 private:
  int            		_M_value;
  const error_category* 	_M_cat;
};

// 19.4.2.6 non-member functions
inline error_code
make_error_code(errc::_enum __e) throw()
{ return error_code(static_cast<int>(__e), generic_category()); }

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

/// error_condition
// Portable error identification
struct error_condition
{
  error_condition() throw()
    : _M_value(0), _M_cat(&generic_category()) { }

  error_condition(int __v, const error_category &__cat) throw()
    : _M_value(__v), _M_cat(&__cat) { }

  template <typename _ErrorConditionEnum>
  error_condition(_ErrorConditionEnum __e,
		  typename cxx14::enable_if<
		    is_error_condition_enum<_ErrorConditionEnum>::value>::type * = 0) throw()
  { *this = make_error_condition(__e); }

  void
  assign(int __v, const error_category &__cat) throw()
  {
    _M_value = __v;
    _M_cat = &__cat;
  }

  // DR 804.
  template <typename _ErrorConditionEnum>
  typename cxx14::enable_if<is_error_condition_enum<
			      _ErrorConditionEnum>::value, error_condition &>::type
  operator=(_ErrorConditionEnum __e) throw()
  { return *this = make_error_condition(__e); }

  void
  clear() throw()
  { assign(0, generic_category()); }

  // 19.4.3.4 observers
  int
  value() const throw() { return _M_value; }

  const error_category &
  category() const throw() { return *_M_cat; }

  string
  message() const
  { return category().message(value()); }

  // C++11 explicit operator bool → C++98 安全 bool。
  typedef void (error_condition::*_Bool_type)() const;
  void _Bool_dummy() const throw() { }
  operator _Bool_type() const throw()
  { return _M_value != 0 ? &error_condition::_Bool_dummy : 0; }

 private:
  int 			_M_value;
  const error_category* 	_M_cat;
};

// 19.4.3.6 non-member functions
inline error_condition
make_error_condition(errc::_enum __e) throw()
{ return error_condition(static_cast<int>(__e), generic_category()); }

inline bool
operator<(const error_condition &__lhs,
	  const error_condition &__rhs) throw()
{
  return (__lhs.category() < __rhs.category()
	  || (__lhs.category() == __rhs.category()
	      && __lhs.value() < __rhs.value()));
}

// 19.4.4 Comparison operators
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

  system_error(error_code __ec, const string &__what)
    : runtime_error(__what + ": " + __ec.message()), _M_code(__ec) { }

  system_error(error_code __ec, const char *__what)
    : runtime_error(__what + (": " + __ec.message())), _M_code(__ec) { }

  system_error(int __v, const error_category &__ecat, const char *__what)
    : runtime_error(__what + (": " + error_code(__v, __ecat).message())),
      _M_code(__v, __ecat) { }

  system_error(int __v, const error_category &__ecat)
    : runtime_error(error_code(__v, __ecat).message()),
      _M_code(__v, __ecat) { }

  system_error(int __v, const error_category &__ecat, const string &__what)
    : runtime_error(__what + ": " + error_code(__v, __ecat).message()),
      _M_code(__v, __ecat) { }

  virtual ~system_error() throw() { }

  const error_code &
  code() const throw() { return _M_code; }
};

// ---------------------------------------------------------------------------
// 实现（GCC: libstdc++ src/c++11/system_error.cc 的 C++14 语义；inline）
// ---------------------------------------------------------------------------
namespace __detail_system_error
{

/* errno → 文本。GCC 原文在 libstdc++ 编译单元里用 switch 表/strerror；
 * 本库 C++98 头内取宿主 strerror 文本（见文件头注释的文档化差异）。
 *
 * cxx14 适配（BUG-ERROR-008）：MSVC CRT 把 ::std::strerror 标记为 deprecated
 * （C4996，/W3 起告警）且业务头不写 pragma；MSVC 下改用 UCRT 推荐的
 * strerror_s（同一错误文本表，语义等价），非 MSVC 平台保持 std::strerror。 */
inline string
__errno_message(int __i)
{
#if CXX14_COMPILER_MSVC
  char __buf[128];
  if (::strerror_s(__buf, sizeof(__buf), __i) == 0)
    return string(__buf);
  return string("Unknown error");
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

  virtual string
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

  virtual string
  message(int __i) const
  { return __errno_message(__i); }

  virtual error_condition
  default_error_condition(int __i) const throw()
  { return error_condition(__i, generic_category()); }

  virtual bool
  equivalent(int __i, const error_condition &__cond) const throw()
  {
    /* [syserr.errcat.virtuals]/8：system_category 把 errno 值先经
     * default_error_condition 转成 generic 条件再比较；不再 OR 基类默认
     * 实现（基类默认会把 system 条件的 error_condition 也判等，与 std 不符）。 */
    return default_error_condition(__i) == __cond;
  }

  virtual bool
  equivalent(const error_code &__code, int __i) const throw()
  {
    /* [syserr.errcat.virtuals]/7 默认行为：类别必须相同且值相等。
     * 修复 BUG-ERROR-009：原实现多了 `default_error_condition(__i) == __code`
     * 操作数，导致 system_category().equivalent(error_code(ENOENT, generic),
     * ENOENT) 返回 true（std C++14 为 false）—— 这是把 code↔condition 的
     * 等价方向搞混了。 */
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

// ---------------------------------------------------------------------------
// 私有异常助手（GCC: bits/functexcept.h 的 __throw_system_error 等）
// ---------------------------------------------------------------------------
CXX14_NORETURN inline void
__throw_system_error(int __ev)
{
  // cxx14 适配（BUG-ERROR-007）：-fno-exceptions 下无 throw 语法；本助手是
  // "抛 system_error"的唯一入口，无法诚实抛出时退化为 abort()（保持
  // CXX14_NORETURN 契约，且使 <cxx14/error/error.hpp> 在该开关下可编译）。
#if CXX14_COMPILER_HAS_EXCEPTIONS
  throw system_error(error_code(__ev, system_category()));
#else
  (void)__ev;
  CXX14_BUILTIN_ABORT();
#endif
}

// P22（D4）：runtime_error/invalid_argument/out_of_range/logic_error 的唯一实现
// 见 <detail/error/throw_helpers.hpp>，这里只做 using 转发；
// __throw_system_error 依赖 cxx14::system_error 类型，保留在本头。
using detail::error::__throw_runtime_error;
using detail::error::__throw_invalid_argument;
using detail::error::__throw_out_of_range;
using detail::error::__throw_logic_error;

} // namespace cxx14

#endif // _CXX14_ERROR_SYSTEM_ERROR_HPP
