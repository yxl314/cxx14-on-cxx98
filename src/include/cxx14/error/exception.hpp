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

#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/move/move.hpp>
// Itanium C++ ABI 的自包含最小声明（_Unwind_Exception 布局 + __cxa_* 原型 +
// 特性宏 CXX14_HAS_ITANIUM_EH）。本头不再包含 libgcc 的 unwinder 头、
// libstdc++ 的 C++ ABI 头；详见该头注释与 docs/cxx14差分-02-STL.md。
#include <cxx14/detail/exception/abi.hpp>
// MSVC（MS ABI / SEH）后端：exception_ptr / nested_exception 族委托宿主
// MSVC STL 的 std::exception_ptr（与 GNU 路径委托宿主 libstdc++ 的 C++11
// ABI 入口同一分层；不在 C++98 里重写 SEH）。只在 /EH 开档时接入；无异常
// （/EHs-）时保持诚实降级。详见该头注释。
#if !CXX14_HAS_ITANIUM_EH && defined(_MSC_VER) && defined(_CPPUNWIND)
# include <cxx14/detail/exception/msvc_exception.hpp>
#endif

namespace cxx14
{

// 让 `cxx14::exception` 可直接用作 C++98 标准异常基类（对齐 GCC 的
// std::exception 公开面；不重复定义）。
//
// D 类（不提供，P6 红线）：`uncaught_exception()`（C++17 废弃/C++20 移除）、
// `unexpected` / `unexpected_handler` / `set_unexpected`（C++11 废弃/C++17
// 移除）一律不实现、不转发、不 using —— 负向测试
// neg_exception_uncaught_exception.cpp / neg_exception_unexpected.cpp 覆盖。
// 库内部（如 concurrency/condition_variable.hpp 的 GCC 原文）需要判断栈展开时
// 直接调用宿主标准库的 `::std::uncaught_exception()`，不经由 cxx14 公共面。
using ::std::exception;
using ::std::bad_exception;
using ::std::terminate;
using ::std::terminate_handler;
using ::std::set_terminate;

// ---------------------------------------------------------------------------
// Itanium C++ ABI 布局与运行库原型
//
// 已整体移入 <cxx14/detail/exception/abi.hpp>（自包含声明，按 Itanium C++ ABI
// 与 libgcc/libsupc++ 的布局逐字对照；不再包含 libgcc 的 unwinder 头/libstdc++ 的 C++ ABI 头）。
// 该头在本文件顶部 include，并在 cxx14::__cxxabiv1 中提供历史代码一致的别名
// （__cxa_exception / __cxa_refcounted_exception / __cxa_eh_globals /
// __get_* / __gxx_primary_exception_class / __is_gxx_exception_class /
// __cxa_allocate_exception / __cxa_free_exception / __cxa_throw /
// __cxa_get_globals）。
// ---------------------------------------------------------------------------

#if CXX14_HAS_ITANIUM_EH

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

  exception_ptr(const cxx14::tag<exception_ptr> &__o) throw();

  typedef void (exception_ptr::*__safe_bool)();

  // For construction from nullptr or 0.
  exception_ptr(__safe_bool) throw();

  exception_ptr &
  operator=(const exception_ptr &) throw();

  exception_ptr &
  operator=(const cxx14::tag<exception_ptr> &__o) throw();

  ~exception_ptr() throw();

  void
  swap(exception_ptr &) throw();

  bool operator!() const throw() __attribute__ ((__pure__));
  operator __safe_bool() const throw();

  friend bool
  operator==(const exception_ptr &, const exception_ptr &) throw()
    __attribute__ ((__pure__));

  const class ::std::type_info *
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
#if !CXX14_ABI_LIBCXXABI && CXX14_ABI_GNU_HOST_EP
  // 托管模式：本 ctor 仅供 library 内部旧路径使用，current_exception 已委托宿主；
  // 不能对任意裸指针自管引用计数（宿主对象语义），故此处不 _M_addref。
#else
  _M_addref();
#endif
}

inline
__exception_ptr::exception_ptr::exception_ptr(
  const cxx14::tag<exception_ptr> &__o) throw()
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
#if !CXX14_ABI_LIBCXXABI && CXX14_ABI_GNU_HOST_EP
  // 委托宿主运行库做引用计数：在 this 的存储上执行宿主 exception_ptr 拷贝构造。
  __cxxabiv1::__host_exception_ptr_copy_construct(
      static_cast<void *>(this), static_cast<const void *>(&other));
#else
  _M_addref();
#endif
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
__exception_ptr::exception_ptr::operator=(
  const cxx14::tag<exception_ptr> &__o) throw()
{
  exception_ptr(__o).swap(*this);
  return *this;
}

inline void
__exception_ptr::exception_ptr::_M_addref() throw()
{
#if !CXX14_ABI_LIBCXXABI && CXX14_ABI_GNU_HOST_EP
  // 托管模式：引用计数完全交给宿主 exception_ptr 对象生命周期（拷贝构造/析构），
  // 这里不再直接操作引用计数（裸指针 ctor 不被使用）。
#else
  if (_M_exception_object)
    __cxxabiv1::__exception_refcount_addref (_M_exception_object);
#endif
}

inline void
__exception_ptr::exception_ptr::_M_release() throw()
{
  if (_M_exception_object)
    {
#if !CXX14_ABI_LIBCXXABI && CXX14_ABI_GNU_HOST_EP
      // 托管模式：由宿主 exception_ptr 析构函数释放本次引用（并由运行库
      // 在归零时处理异常对象析构/释放）。
      __cxxabiv1::__host_exception_ptr_destroy(static_cast<void *>(this));
#else
      // GNU ABI：归零时由本函数析构/释放；libc++abi：由运行库归零释放。
      __cxxabiv1::__exception_refcount_release (_M_exception_object);
#endif
      _M_exception_object = 0;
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
const ::std::type_info *
__exception_ptr::exception_ptr::__cxa_exception_type() const throw()
{
#if !CXX14_ABI_LIBCXXABI && CXX14_ABI_GNU_HOST_EP
  if (!_M_exception_object)
    return 0;
  return __cxxabiv1::__host_exception_ptr_type(
      static_cast<const void *>(this));
#else
  return __cxxabiv1::__exception_type_of (_M_exception_object);
#endif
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
#if !CXX14_ABI_LIBCXXABI && CXX14_ABI_GNU_HOST_EP
  // 托管模式：直接调用宿主 libstdc++ 的 std::current_exception（sret 入口）。
  // 宿主自行读取它的 __cxa_eh_globals 布局并建立引用计数，本库不碰内布局。
  exception_ptr __ret;
  __cxxabiv1::__host_current_exception(static_cast<void *>(&__ret));
  return __ret;
#else
  // 运行库的 ::__cxxabiv1::__cxa_get_globals() 只以 ABI 前置声明
  // （::__cxxabiv1::__cxa_eh_globals，不完整类型）暴露；本库内部同名 struct
  // 与 ABI 布局逐字一致，故做布局等价的指针转换后读取（GCC 与 clang 同一
  // 路径，不再需要 C++ ABI 头的 using 分支）。
  __cxxabiv1::__cxa_eh_globals *globals =
    reinterpret_cast<__cxxabiv1::__cxa_eh_globals *>(
      static_cast<void *>(::__cxxabiv1::__cxa_get_globals ()));
  __cxxabiv1::__cxa_exception *header = globals->caughtExceptions;

  if (!header)
    return exception_ptr();

  // Since foreign exceptions can't be counted, we can't return them.
  if (!__cxxabiv1::__is_gxx_exception_class (
	header->unwindHeader.exception_class))
    return exception_ptr();

  return exception_ptr(
    __cxxabiv1::__get_object_from_ambiguous_exception (header));
#endif
}

inline void
rethrow_exception(exception_ptr ep)
{
#if !CXX14_ABI_LIBCXXABI && CXX14_ABI_GNU_HOST_EP
  // 托管模式：调用宿主 libstdc++ 的 std::rethrow_exception。按 Itanium ABI，
  // 按值传递的 non-trivial 形参由**调用方**负责销毁：宿主只读取该 exception_ptr
  // （是否需要额外引用由运行库内部 dependent-exception 机制处理），异常展开时
  // 本函数形参 ep 的析构会正常释放其持有的引用（valgrind 实测宿主不析构该
  // 实参，若把引用“移交”给无析构缓冲反而泄漏）。
  __cxxabiv1::__host_rethrow_exception(static_cast<void *>(&ep));
  __builtin_abort(); // 不会到达（宿主原语不返回）
#else
  void *obj = ep._M_get();

# if CXX14_ABI_LIBCXXABI
  // libc++abi 提供 __cxa_rethrow_primary_exception：按 Itanium ABI 语义
  // 增加引用计数并重抛（内部构造 dependent 异常、catch 结束时清理由运行库
  // 负责）。ep 自身持有的引用由它的析构正常释放。
  ::__cxxabiv1::__cxa_rethrow_primary_exception (obj);
  __builtin_abort(); // 不会到达（原语不返回）
# else
  // GNU 运行库（libsupc++/libstdc++）未导出 dependent-exception 符号：
  // 直接重抛 primary 异常对象并转移所有权（ep 不再释放；catch/end_catch
  // 清理路径负责最终释放）。这是既有文档化的 ABI 边界。
  __cxxabiv1::__cxa_exception *eh =
    __cxxabiv1::__get_exception_header_from_obj (obj);
  ep._M_exception_object = 0;
  __cxxabiv1::__cxa_throw (obj, eh->exceptionType,
			   eh->exceptionDestructor);
# endif
#endif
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
    __t, cxx14::integral_constant<bool, 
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

#else // !CXX14_HAS_ITANIUM_EH

// ---------------------------------------------------------------------------
// 非 Itanium ABI 平台（CXX14_HAS_ITANIUM_EH == 0）
//
//   * MSVC（MS ABI / SEH，_MSC_VER 且 /EH 开档）：exception_ptr 族与
//     nested_exception 族由 <cxx14/detail/exception/msvc_exception.hpp> 提供
//     ——**委托宿主 MSVC STL 的 std::exception_ptr**（vcruntime 的
//     __ExceptionPtr* 稳定 ABI 入口）。这与 GNU 路径委托宿主 libstdc++ 的
//     C++11 ABI 入口是同一宿主依赖分层：后端依赖宿主运行库，而不是在 C++98
//     里重写 SEH 的 _Exception/_CatchInfo 机制。类型查询
//     __cxa_exception_type() 通过只读解码 vcruntime 的 EXCEPTION_RECORD/
//     _ThrowInfo 实现（可用 -DCXX14_ABI_MSVC_EP_TYPEINFO=0 关闭该依赖）。
//
//   * 其它非 Itanium 平台（无 __cxa_* 异常 ABI 且非 MSVC，或 MSVC /EHs-）：
//     本扩展不提供 exception_ptr / nested_exception 族。原因：exception_ptr
//     的引用计数与重抛直接建立在 Itanium C++ ABI 的 __cxa_exception 头部
//     布局与 __cxa_get_globals/__cxa_throw 运行库之上；这些平台既没有这族
//     ABI 符号，也没有可依赖的宿主 C++11 exception_ptr。本平台上的
//     <cxx14/error/error.hpp> 仍可用（system_error/error_code 等不依赖异常
//     传播 ABI）；<cxx14/concurrency/future.hpp> 会以 #error 明确拒绝。
//
// C++98 本身没有 exception_ptr（C++11 起才有），本族是 libstdc++ C++14 的
// 扩展接口；不提供即为诚实降级，不做伪实现。
// ---------------------------------------------------------------------------

#endif // CXX14_HAS_ITANIUM_EH

} // namespace cxx14

#endif // _CXX14_ERROR_EXCEPTION_HPP
