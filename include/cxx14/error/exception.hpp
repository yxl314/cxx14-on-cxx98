// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#ifndef CXX14_ERROR_EXCEPTION_HPP
#define CXX14_ERROR_EXCEPTION_HPP 1


#include <cxx14/detail/platform/compiler/noexcept_spec.hpp>

#include <cstddef>
#include <cstdlib>
#include <exception>
#include <new>
#include <stdexcept>
#include <typeinfo>

#include <cxx14/detail/platform/platform.hpp>
#include <cxx14/iterator/iterator.hpp>
#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/detail/error/abi_eh_include.hpp>
CXX14_DIAGNOSTIC_PUSH_MSVC()
CXX14_DIAGNOSTIC_IGNORE_MSVC(4702)
CXX14_DIAGNOSTIC_IGNORE_MSVC(4244)
CXX14_DIAGNOSTIC_IGNORE_MSVC(4121)
CXX14_DIAGNOSTIC_IGNORE_MSVC(4290)

namespace cxx14
{

using ::std::exception;
using ::std::bad_exception;
using ::std::terminate;
using ::std::terminate_handler;
using ::std::set_terminate;

using ::std::bad_alloc;
using ::std::bad_cast;
using ::std::bad_typeid;
using ::std::domain_error;
using ::std::invalid_argument;
using ::std::length_error;
using ::std::logic_error;
using ::std::out_of_range;
using ::std::overflow_error;
using ::std::range_error;
using ::std::runtime_error;
using ::std::type_info;
using ::std::underflow_error;
using ::std::nothrow_t;
using ::std::nothrow;
using ::std::new_handler;
using ::std::set_new_handler;

#if CXX14_HAS_ITANIUM_EH || CXX14_HAS_MSVC_EH

namespace __exception_ptr
{
class exception_ptr;
}

using __exception_ptr::exception_ptr;

exception_ptr current_exception() CXX14_DETAIL_NOEXCEPT;

CXX14_NORETURN void rethrow_exception(exception_ptr);

namespace __exception_ptr
{

using cxx14::rethrow_exception;

class exception_ptr
{
  ::cxx14::detail::platform::exception_ptr_abi_storage _M_storage;

  typedef ::cxx14::detail::platform::exception_ptr_ops<CXX14_PLATFORM_ID>
    _M_ops;

  void _M_safe_bool_dummy() CXX14_DETAIL_NOEXCEPT { }

  friend exception_ptr cxx14::current_exception() CXX14_DETAIL_NOEXCEPT;
  friend void cxx14::rethrow_exception(exception_ptr);

 public:
  exception_ptr() CXX14_DETAIL_NOEXCEPT;

  exception_ptr(const exception_ptr &) CXX14_DETAIL_NOEXCEPT;

  exception_ptr(const cxx14::tag<exception_ptr> &__o) CXX14_DETAIL_NOEXCEPT;

  typedef void (exception_ptr::*__safe_bool)();

  exception_ptr(__safe_bool) CXX14_DETAIL_NOEXCEPT;

  exception_ptr &
  operator=(const exception_ptr &) CXX14_DETAIL_NOEXCEPT;

  exception_ptr &
  operator=(const cxx14::tag<exception_ptr> &__o) CXX14_DETAIL_NOEXCEPT;

  ~exception_ptr() CXX14_DETAIL_NOEXCEPT;

  void
  swap(exception_ptr &) CXX14_DETAIL_NOEXCEPT;

  bool operator!() const CXX14_DETAIL_NOEXCEPT CXX14_PURE;
  operator __safe_bool() const CXX14_DETAIL_NOEXCEPT;

  friend bool
  operator==(const exception_ptr &, const exception_ptr &) CXX14_DETAIL_NOEXCEPT
    CXX14_PURE;

  const class ::std::type_info *
  CXX14_EXCEPTION_TYPE_CXA() const CXX14_DETAIL_NOEXCEPT CXX14_PURE;
};

bool
operator==(const exception_ptr &, const exception_ptr &) CXX14_DETAIL_NOEXCEPT
  CXX14_PURE;

bool
operator!=(const exception_ptr &, const exception_ptr &) CXX14_DETAIL_NOEXCEPT
  CXX14_PURE;

bool
operator==(const exception_ptr &, void *) CXX14_DETAIL_NOEXCEPT
  CXX14_PURE;

bool
operator==(void *, const exception_ptr &) CXX14_DETAIL_NOEXCEPT
  CXX14_PURE;

bool
operator!=(const exception_ptr &, void *) CXX14_DETAIL_NOEXCEPT
  CXX14_PURE;

bool
operator!=(void *, const exception_ptr &) CXX14_DETAIL_NOEXCEPT
  CXX14_PURE;

inline void
swap(exception_ptr &__lhs, exception_ptr &__rhs)
{ __lhs.swap(__rhs); }

}

inline
__exception_ptr::exception_ptr::exception_ptr() CXX14_DETAIL_NOEXCEPT
{
  _M_ops::create(static_cast<void *>(&_M_storage));
}

inline
__exception_ptr::exception_ptr::exception_ptr(
  const exception_ptr &__other) CXX14_DETAIL_NOEXCEPT
{
  _M_ops::copy(static_cast<void *>(&_M_storage),
               static_cast<const void *>(&__other._M_storage));
}

inline
__exception_ptr::exception_ptr::exception_ptr(
  const cxx14::tag<exception_ptr> &__o) CXX14_DETAIL_NOEXCEPT
{
  _M_ops::move(static_cast<void *>(&_M_storage),
               static_cast<const void *>(&__o.get()._M_storage));
}

inline
__exception_ptr::exception_ptr::exception_ptr(__safe_bool) CXX14_DETAIL_NOEXCEPT
{
  _M_ops::create(static_cast<void *>(&_M_storage));
}

inline
__exception_ptr::exception_ptr::~exception_ptr() CXX14_DETAIL_NOEXCEPT
{
  _M_ops::destroy(static_cast<void *>(&_M_storage));
}

inline
__exception_ptr::exception_ptr &
__exception_ptr::exception_ptr::operator=(
  const exception_ptr &__other) CXX14_DETAIL_NOEXCEPT
{
  _M_ops::assign(static_cast<void *>(&_M_storage),
                 static_cast<const void *>(&__other._M_storage));
  return *this;
}

inline
__exception_ptr::exception_ptr &
__exception_ptr::exception_ptr::operator=(
  const cxx14::tag<exception_ptr> &__o) CXX14_DETAIL_NOEXCEPT
{
  exception_ptr(__o).swap(*this);
  return *this;
}

inline void
__exception_ptr::exception_ptr::swap(exception_ptr &__other) CXX14_DETAIL_NOEXCEPT
{
  _M_ops::swap(static_cast<void *>(&_M_storage),
               static_cast<void *>(&__other._M_storage));
}

inline bool
__exception_ptr::exception_ptr::operator!() const CXX14_DETAIL_NOEXCEPT
{
  return !_M_ops::to_bool(static_cast<const void *>(&_M_storage));
}

inline
__exception_ptr::exception_ptr::operator __safe_bool() const CXX14_DETAIL_NOEXCEPT
{
  return _M_ops::to_bool(static_cast<const void *>(&_M_storage))
           ? &exception_ptr::_M_safe_bool_dummy : 0;
}

inline
const ::std::type_info *
__exception_ptr::exception_ptr::CXX14_EXCEPTION_TYPE_CXA() const CXX14_DETAIL_NOEXCEPT
{
  return static_cast<const ::std::type_info *>(
    _M_ops::type(static_cast<const void *>(&_M_storage)));
}

inline bool
__exception_ptr::operator==(const exception_ptr &__lhs,
			    const exception_ptr &__rhs) CXX14_DETAIL_NOEXCEPT
{
  return ::cxx14::detail::platform::exception_ptr_ops<CXX14_PLATFORM_ID>
    ::equal(static_cast<const void *>(&__lhs._M_storage),
            static_cast<const void *>(&__rhs._M_storage));
}

inline bool
__exception_ptr::operator!=(const exception_ptr &__lhs,
			    const exception_ptr &__rhs) CXX14_DETAIL_NOEXCEPT
{
  return !(__lhs == __rhs);
}

inline bool
__exception_ptr::operator==(const exception_ptr &__lhs, void *__rhs) CXX14_DETAIL_NOEXCEPT
{
  return __rhs == 0 && !__lhs;
}

inline bool
__exception_ptr::operator==(void *__lhs, const exception_ptr &__rhs) CXX14_DETAIL_NOEXCEPT
{
  return __lhs == 0 && !__rhs;
}

inline bool
__exception_ptr::operator!=(const exception_ptr &__lhs, void *__rhs) CXX14_DETAIL_NOEXCEPT
{
  return !(__lhs == __rhs);
}

inline bool
__exception_ptr::operator!=(void *__lhs, const exception_ptr &__rhs) CXX14_DETAIL_NOEXCEPT
{
  return !(__lhs == __rhs);
}

inline exception_ptr
current_exception() CXX14_DETAIL_NOEXCEPT
{
  exception_ptr __ret;
  ::cxx14::detail::platform::exception_ptr_ops<CXX14_PLATFORM_ID>::current(
    static_cast<void *>(&__ret._M_storage));
  return __ret;
}

inline void
rethrow_exception(exception_ptr __ep)
{
  ::cxx14::detail::platform::exception_ptr_ops<CXX14_PLATFORM_ID>::rethrow(
    static_cast<const void *>(&__ep._M_storage));
  CXX14_BUILTIN_ABORT();
}

#if CXX14_COMPILER_KNOWN
# if defined(__has_warning)
#  if __has_warning("-Wunderaligned-exception-object")
#   pragma clang diagnostic push
#   pragma clang diagnostic ignored "-Wunderaligned-exception-object"
#  endif
# endif
#endif

template <typename _Ex>
exception_ptr
make_exception_ptr(_Ex __ex) CXX14_DETAIL_NOEXCEPT
{
  try
    {
      throw __ex;
    }
  catch (...)
    {
      return current_exception();
    }
}

class nested_exception
{
  exception_ptr _M_ptr;

 public:
  nested_exception() CXX14_DETAIL_NOEXCEPT : _M_ptr(current_exception()) { }

  nested_exception(const nested_exception &__o) CXX14_DETAIL_NOEXCEPT
    : _M_ptr(__o._M_ptr) { }

  nested_exception &operator=(const nested_exception &__o) CXX14_DETAIL_NOEXCEPT
  { _M_ptr = __o._M_ptr; return *this; }

  virtual ~nested_exception() CXX14_DETAIL_NOEXCEPT { }

  CXX14_NORETURN void
  rethrow_nested() const
  {
    if (_M_ptr)
      rethrow_exception(_M_ptr);
    terminate();
  }

  exception_ptr
  nested_ptr() const CXX14_DETAIL_NOEXCEPT
  { return _M_ptr; }
};

template <typename _Except>
struct _Nested_exception : public _Except, public nested_exception
{
  explicit _Nested_exception(const _Except &__ex)
    : _Except(__ex)
  { }

  ~_Nested_exception() CXX14_DETAIL_NOEXCEPT CXX14_DETAIL_OVERRIDE { }
};

template <typename _Tp>
inline void
__throw_with_nested_impl(const _Tp &__t, cxx14::true_type)
{
  throw __t;
}

template <typename _Tp>
inline void
__throw_with_nested_impl(const _Tp &__t, cxx14::false_type)
{
  throw _Nested_exception<_Tp>(__t);
}

template <typename _Tp>
CXX14_NORETURN inline void
throw_with_nested(const _Tp &__t)
{
  __throw_with_nested_impl(
    __t, cxx14::integral_constant<bool,
	   !cxx14::is_class<_Tp>::value
	   || cxx14::is_base_of<nested_exception, _Tp>::value
	   || CXX14_DETAIL_IS_FINAL(_Tp)>());
  terminate();
}

#if CXX14_COMPILER_KNOWN
# if defined(__has_warning)
#  if __has_warning("-Wunderaligned-exception-object")
#   pragma clang diagnostic pop
#  endif
# endif
#endif

template <typename _Ex, bool = cxx14::is_polymorphic<_Ex>::value>
struct __rethrow_if_nested_cond : cxx14::false_type
{
};

template <typename _Ex>
struct __rethrow_if_nested_cond<_Ex, true>
  : cxx14::integral_constant<bool,
      !cxx14::is_base_of<nested_exception, _Ex>::value
      || cxx14::is_convertible<_Ex *, nested_exception *>::value>
{
};

template <typename _Ex>
inline typename cxx14::enable_if<__rethrow_if_nested_cond<_Ex>::value>::type
__rethrow_if_nested_impl(const _Ex *__ptr)
{
  const nested_exception *__ne_ptr =
    dynamic_cast<const nested_exception *>(__ptr);
  if (__ne_ptr)
    __ne_ptr->rethrow_nested();
}

inline void
__rethrow_if_nested_impl(const void *)
{ }

template <typename _Ex>
inline void
rethrow_if_nested(const _Ex &__ex)
{
  __rethrow_if_nested_impl(::cxx14::addressof(__ex));
}

#else

#endif

}

CXX14_DIAGNOSTIC_POP_MSVC()
#endif
