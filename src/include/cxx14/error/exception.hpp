// -*- C++ -*-
// <exception> 扩展（exception_ptr / nested_exception 族）—— 由 GCC 6.4
// libstdc++ C++14 分支改造。
//
// 参考源（只读，C++14 分支）：
//   src/third_party/gcc-6.4/include/c++/6/exception
//   src/third_party/gcc-6.4/include/c++/6/bits/exception_ptr.h
//   src/third_party/gcc-6.4/include/c++/6/bits/nested_exception.h
//   （实现体参考 libstdc++ libsupc++/eh_ptr.cc 的 C++14 语义）
//
// 改造口径（task-38 §0）：
//   * 保留 exception_ptr / nested_exception 的类名、成员名、函数名、注释与
//     控制流；C++11 设施 C++98 化：
//       - `noexcept`→`throw()`；`[[noreturn]]`→`__attribute__((__noreturn__))`；
//       - `explicit operator bool`→安全 bool 惯用法（`__safe_bool` 成员指针）；
//       - 移动构造/赋值→`cxx14::tag<exception_ptr>`/`cxx14::rvalue` 载体；
//       - `std::forward/_Tp&&`→按值/`const&` 拷贝语义（异常对象本身可拷贝）；
//       - `decay`/`is_base_of`/`is_polymorphic` 等→cxx14 type_traits；
//       - `initializer_list`/C++17 接口不实现。
//   * **异常对象捕获**：使用 Itanium C++ ABI 的 `__cxa_get_globals()` +
//     `__cxa_exception` 布局（与 libstdc++ 的 exception_ptr 相同的 ABI），
//     拿到当前 caught 异常对象并增加引用计数；rethrow 通过 `__cxa_throw`
//     重新抛出同一对象（所有权转移），不依赖 libstdc++ 的 dependent
//     exception 内部符号。**已知边界**：跨编译器/跨 C++ 运行时的
//     exception_ptr ABI 不承诺；本库只保证同一 libstdc++ ABI（el6
//     g++4.4/9、MinGW g++16）内有效，详见 docs。
//
// 该头是模块聚合头的一部分；消费者包含 <cxx14/error/error.hpp> 或伞头。

#ifndef _CXX14_ERROR_EXCEPTION_HPP
#define _CXX14_ERROR_EXCEPTION_HPP 1

#include <cstddef>
#include <cstdlib>
#include <exception>
#include <typeinfo>

#include <unwind.h>
#include <cxxabi.h>

#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/detail/concurrency/atomicity.hpp>

namespace cxx14
{

// 让 `cxx14::exception` 可直接用作 C++98 标准异常基类（对齐 GCC 的
// std::exception 公开面；不重复定义）。
using std::exception;
using std::bad_exception;
using std::terminate;
using std::uncaught_exception;
using std::terminate_handler;
using std::set_terminate;
using std::unexpected_handler;
using std::set_unexpected;
using std::unexpected;

// ---------------------------------------------------------------------------
// Itanium C++ ABI 布局（libsupc++/unwind-cxx.h 的 C++14 分支；仅取
// exception_ptr 需要的字段）。布局必须与运行库一致，故整体拷贝并标注来源。
// ---------------------------------------------------------------------------
namespace __cxxabiv1
{

struct __cxa_exception
{
  // Manage the exception object itself.
  std::type_info *exceptionType;
  void (*exceptionDestructor)(void *);

  // The C++ standard has entertaining rules wrt calling set_terminate
  // and set_unexpected in the middle of the exception cleanup process.
  std::unexpected_handler unexpectedHandler;
  std::terminate_handler terminateHandler;

  // The caught exception stack threads through here.
  __cxa_exception *nextException;

  // How many nested handlers have caught this exception.  A negated
  // value is a signal that this object has been rethrown.
  int handlerCount;

#ifdef __ARM_EABI_UNWINDER__
  // Stack of exceptions in cleanups.
  __cxa_exception* nextPropagatingException;

  // The nuber of active cleanup handlers for this exception.
  int propagationCount;
#else
  // Cache parsed handler data from the personality routine Phase 1
  // for Phase 2 and __cxa_call_unexpected.
  int handlerSwitchValue;
  const unsigned char *actionRecord;
  const unsigned char *languageSpecificData;
  _Unwind_Ptr catchTemp;
  void *adjustedPtr;
#endif

  // The generic exception header.  Must be last.
  _Unwind_Exception unwindHeader;
};

struct __cxa_refcounted_exception
{
  // Manage this header.
  _Atomic_word referenceCount;
  // __cxa_exception must be last, and no padding can be after it.
  __cxa_exception exc;
};

struct __cxa_eh_globals
{
  __cxa_exception *caughtExceptions;
  unsigned int uncaughtExceptions;
#ifdef __ARM_EABI_UNWINDER__
  __cxa_exception* propagatingExceptions;
#endif
};

extern "C" __cxa_eh_globals *
__cxa_get_globals() throw() __attribute__ ((__const__));

extern "C" void *
__cxa_allocate_exception(std::size_t) throw();

extern "C" void
__cxa_free_exception(void *) throw();

extern "C" void
__cxa_throw(void *, std::type_info *, void (*) (void *))
  __attribute__ ((__noreturn__));

// Acquire the C++ exception header from the C++ object.
static inline __cxa_exception *
__get_exception_header_from_obj (void *ptr)
{
  return reinterpret_cast<__cxa_exception *>(ptr) - 1;
}

// Acquire the C++ refcounted exception header from the C++ object.
static inline __cxa_refcounted_exception *
__get_refcounted_exception_header_from_obj (void *ptr)
{
  return reinterpret_cast<__cxa_refcounted_exception *>(ptr) - 1;
}

static inline void *
__get_object_from_ue(_Unwind_Exception *eo) throw()
{
  return eo + 1;
}

static inline void *
__get_object_from_ambiguous_exception(__cxa_exception *p_or_d) throw()
{
  return __get_object_from_ue (&p_or_d->unwindHeader);
}

// This is the primary exception class we report -- "GNUCC++\0".
const _Unwind_Exception_Class __gxx_primary_exception_class
= ((((((((_Unwind_Exception_Class) 'G'
	 << 8 | (_Unwind_Exception_Class) 'N')
	<< 8 | (_Unwind_Exception_Class) 'U')
       << 8 | (_Unwind_Exception_Class) 'C')
      << 8 | (_Unwind_Exception_Class) 'C')
     << 8 | (_Unwind_Exception_Class) '+')
    << 8 | (_Unwind_Exception_Class) '+')
   << 8 | (_Unwind_Exception_Class) '\0');

static inline bool
__is_gxx_exception_class(_Unwind_Exception_Class c)
{
  return c == __gxx_primary_exception_class;
}

} // namespace __cxxabiv1

// ---------------------------------------------------------------------------
// exception_ptr（GCC: bits/exception_ptr.h 的 C++14 分支）
// ---------------------------------------------------------------------------
namespace __exception_ptr
{
class exception_ptr;
} // namespace __exception_ptr

using __exception_ptr::exception_ptr;

/** Obtain an exception_ptr to the currently handled exception. If there
 *  is none, or the currently handled exception is foreign, return the null
 *  value.
 */
exception_ptr current_exception() throw();

/// Throw the object pointed to by the exception_ptr.
void rethrow_exception(exception_ptr)
  __attribute__ ((__noreturn__));

namespace __exception_ptr
{

using cxx14::rethrow_exception;

/**
 *  @brief An opaque pointer to an arbitrary exception.
 *  @ingroup exceptions
 */
class exception_ptr
{
  void *_M_exception_object;

  explicit exception_ptr(void *__e) throw();

  void _M_addref() throw();
  void _M_release() throw();

  void *_M_get() const throw() __attribute__ ((__pure__));

  void _M_safe_bool_dummy() throw() { }

  friend exception_ptr cxx14::current_exception() throw();
  friend void cxx14::rethrow_exception(exception_ptr);

 public:
  exception_ptr() throw();

  exception_ptr(const exception_ptr &) throw();

  exception_ptr(cxx14::rvalue<exception_ptr> __o) throw();

  typedef void (exception_ptr::*__safe_bool)();

  // For construction from nullptr or 0.
  exception_ptr(__safe_bool) throw();

  exception_ptr &
  operator=(const exception_ptr &) throw();

  exception_ptr &
  operator=(cxx14::rvalue<exception_ptr> __o) throw();

  ~exception_ptr() throw();

  void
  swap(exception_ptr &) throw();

  bool operator!() const throw() __attribute__ ((__pure__));
  operator __safe_bool() const throw();

  friend bool
  operator==(const exception_ptr &, const exception_ptr &) throw()
    __attribute__ ((__pure__));

  const class std::type_info *
  __cxa_exception_type() const throw() __attribute__ ((__pure__));
};

bool
operator==(const exception_ptr &, const exception_ptr &) throw()
  __attribute__ ((__pure__));

bool
operator!=(const exception_ptr &, const exception_ptr &) throw()
  __attribute__ ((__pure__));

inline void
swap(exception_ptr &__lhs, exception_ptr &__rhs)
{ __lhs.swap(__rhs); }

} // namespace __exception_ptr

// ---------------------------------------------------------------------------
// out-of-line 定义（GCC: libsupc++/eh_ptr.cc 的 C++14 语义；全部 inline 以
// 保持本库 header-only 纪律）
// ---------------------------------------------------------------------------
inline
__exception_ptr::exception_ptr::exception_ptr() throw()
  : _M_exception_object(0)
{
}

inline
__exception_ptr::exception_ptr::exception_ptr(void *obj) throw()
  : _M_exception_object(obj)
{
  _M_addref();
}

inline
__exception_ptr::exception_ptr::exception_ptr(cxx14::rvalue<exception_ptr> __o) throw()
  : _M_exception_object(__o.get()._M_exception_object)
{
  __o.get()._M_exception_object = 0;
}

inline
__exception_ptr::exception_ptr::exception_ptr(__safe_bool) throw()
  : _M_exception_object(0)
{
}

inline
__exception_ptr::exception_ptr::exception_ptr(
  const exception_ptr &other) throw()
  : _M_exception_object(other._M_exception_object)
{
  _M_addref();
}

inline
__exception_ptr::exception_ptr::~exception_ptr() throw()
{
  _M_release();
}

inline
__exception_ptr::exception_ptr &
__exception_ptr::exception_ptr::operator=(
  const exception_ptr &other) throw()
{
  exception_ptr(other).swap(*this);
  return *this;
}

inline
__exception_ptr::exception_ptr &
__exception_ptr::exception_ptr::operator=(cxx14::rvalue<exception_ptr> __o) throw()
{
  exception_ptr(cxx14::move(__o.get())).swap(*this);
  return *this;
}

inline void
__exception_ptr::exception_ptr::_M_addref() throw()
{
  if (_M_exception_object)
    {
      __cxxabiv1::__cxa_refcounted_exception *eh =
	__cxxabiv1::__get_refcounted_exception_header_from_obj (_M_exception_object);
      __sync_add_and_fetch (&eh->referenceCount, 1);
    }
}

inline void
__exception_ptr::exception_ptr::_M_release() throw()
{
  if (_M_exception_object)
    {
      __cxxabiv1::__cxa_refcounted_exception *eh =
	__cxxabiv1::__get_refcounted_exception_header_from_obj (_M_exception_object);
      if (__sync_sub_and_fetch (&eh->referenceCount, 1) == 0)
	{
	  if (eh->exc.exceptionDestructor)
	    eh->exc.exceptionDestructor (_M_exception_object);

	  __cxxabiv1::__cxa_free_exception (_M_exception_object);
	  _M_exception_object = 0;
	}
    }
}

inline void *
__exception_ptr::exception_ptr::_M_get() const throw()
{
  return _M_exception_object;
}

inline void
__exception_ptr::exception_ptr::swap(exception_ptr &other) throw()
{
  void *tmp = _M_exception_object;
  _M_exception_object = other._M_exception_object;
  other._M_exception_object = tmp;
}

// Retained for compatibility with CXXABI_1.3.
inline bool
__exception_ptr::exception_ptr::operator!() const throw()
{
  return _M_exception_object == 0;
}

// Retained for compatibility with CXXABI_1.3.
inline
__exception_ptr::exception_ptr::operator __safe_bool() const throw()
{
  return _M_exception_object ? &exception_ptr::_M_safe_bool_dummy : 0;
}

inline
const std::type_info *
__exception_ptr::exception_ptr::__cxa_exception_type() const throw()
{
  __cxxabiv1::__cxa_exception *eh =
    __cxxabiv1::__get_exception_header_from_obj (_M_exception_object);
  return eh->exceptionType;
}

inline bool
__exception_ptr::operator==(const exception_ptr &lhs,
			    const exception_ptr &rhs) throw()
{
  return lhs._M_exception_object == rhs._M_exception_object;
}

inline bool
__exception_ptr::operator!=(const exception_ptr &lhs,
			    const exception_ptr &rhs) throw()
{
  return !(lhs == rhs);
}

inline exception_ptr
current_exception() throw()
{
  __cxxabiv1::__cxa_eh_globals *globals = __cxxabiv1::__cxa_get_globals ();
  __cxxabiv1::__cxa_exception *header = globals->caughtExceptions;

  if (!header)
    return exception_ptr();

  // Since foreign exceptions can't be counted, we can't return them.
  if (!__cxxabiv1::__is_gxx_exception_class (
	header->unwindHeader.exception_class))
    return exception_ptr();

  return exception_ptr(
    __cxxabiv1::__get_object_from_ambiguous_exception (header));
}

inline void
rethrow_exception(exception_ptr ep)
{
  void *obj = ep._M_get();
  __cxxabiv1::__cxa_exception *eh =
    __cxxabiv1::__get_exception_header_from_obj (obj);

  // 直接重新抛出 primary 异常对象（与 libstdc++ 的 dependent exception
  // 不同，避免依赖未导出的 __cxa_*_dependent_exception 符号）。所有权转移：
  // ep 不再释放对象，由 __cxa_end_catch 的清理路径负责最终释放。
  ep._M_exception_object = 0;

  __cxxabiv1::__cxa_throw (obj, eh->exceptionType,
			   eh->exceptionDestructor);
}

/// Obtain an exception_ptr pointing to a copy of the supplied object.
template <typename _Ex>
exception_ptr
make_exception_ptr(_Ex __ex) throw()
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

// _GLIBCXX_RESOLVE_LIB_DEFECTS
// 1130. copy_exception name misleading
/// Obtain an exception_ptr pointing to a copy of the supplied object.
/// This function is deprecated, use std::make_exception_ptr instead.
template <typename _Ex>
exception_ptr
copy_exception(_Ex __ex) throw()
{ return make_exception_ptr<_Ex>(__ex); }

// ---------------------------------------------------------------------------
// nested_exception（GCC: bits/nested_exception.h 的 C++14 分支）
// ---------------------------------------------------------------------------
/// Exception class with exception_ptr data member.
class nested_exception
{
  exception_ptr _M_ptr;

 public:
  nested_exception() throw() : _M_ptr(current_exception()) { }

  nested_exception(const nested_exception &__o) throw()
    : _M_ptr(__o._M_ptr) { }

  nested_exception &operator=(const nested_exception &__o) throw()
  { _M_ptr = __o._M_ptr; return *this; }

  virtual ~nested_exception() throw() { }

  __attribute__ ((__noreturn__)) void
  rethrow_nested() const
  {
    if (_M_ptr)
      rethrow_exception(_M_ptr);
    terminate();
  }

  exception_ptr
  nested_ptr() const throw()
  { return _M_ptr; }
};

template <typename _Except>
struct _Nested_exception : public _Except, public nested_exception
{
  explicit _Nested_exception(const _Except &__ex)
    : _Except(__ex)
  { }
};

// [except.nested]/8
// Throw an exception of unspecified type that is publicly derived from
// both remove_reference_t<_Tp> and nested_exception.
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

/// If @p __t is derived from nested_exception, throws @p __t.
/// Else, throws an implementation-defined object derived from both.
template <typename _Tp>
__attribute__ ((__noreturn__)) inline void
throw_with_nested(const _Tp &__t)
{
  __throw_with_nested_impl(
    __t, cxx14::bool_constant<
	   cxx14::is_base_of<nested_exception, _Tp>::value>());
  terminate();
}

// Determine if dynamic_cast<const nested_exception&> would be well-formed.
template <typename _Ex>
inline void
__rethrow_if_nested_impl(const _Ex *__ptr)
{
  const nested_exception *__ne_ptr =
    dynamic_cast<const nested_exception *>(__ptr);
  if (__ne_ptr)
    __ne_ptr->rethrow_nested();
}

// Otherwise, no effects.
inline void
__rethrow_if_nested_impl(const void *)
{ }

/// If @p __ex is derived from nested_exception, @p __ex.rethrow_nested().
template <typename _Ex>
inline void
rethrow_if_nested(const _Ex &__ex)
{
  __rethrow_if_nested_impl(
    reinterpret_cast<const _Ex *>(
      const_cast<char *>(reinterpret_cast<const volatile char *>(&__ex))));
}

} // namespace cxx14

#endif // _CXX14_ERROR_EXCEPTION_HPP
