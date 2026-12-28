// 版权与许可 —— 本文件改造自 GCC 6.4 libstdc++ bits/cxxabi_init_exception.h / cxxabi.h 的 ABI 声明模板；ABI 布局与接口名属 Itanium C++ ABI 规范事实，注释与声明编排改造自 GCC 6.4 ABI 头（third_party 只读参考），
// 属 GNU ISO C++ Library 的衍生作品，版权与许可随原文件：
//
// Copyright (C) 2008-2016 Free Software Foundation, Inc.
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

#ifndef CXX14_DETAIL_PLATFORM_ABI_ITANIUM_HPP
#define CXX14_DETAIL_PLATFORM_ABI_ITANIUM_HPP 1


#include <cxx14/detail/platform/compiler/noexcept_spec.hpp>

#if defined(__GNUC__)
# pragma GCC system_header
#endif

#include <cxx14/detail/platform/abi/select.hpp>
#include <cxx14/detail/platform/abi/symbols.hpp>

#if CXX14_HAS_ITANIUM_EH

#include <cstddef>
#include <cstdlib>
#include <exception>
#include <typeinfo>

#if defined(__MINGW32__) && !defined(__x86_64__)
# define CXX14_DETAIL_ABI_CDTOR_CALL __attribute__((__thiscall__))
#else
# define CXX14_DETAIL_ABI_CDTOR_CALL
#endif

namespace __cxxabiv1
{

struct __cxa_eh_globals;

extern "C"
{
  void *
  __cxa_allocate_exception(::std::size_t) CXX14_DETAIL_NOEXCEPT;

  void
  __cxa_free_exception(void *) CXX14_DETAIL_NOEXCEPT;

  void
  __cxa_throw(void *, ::std::type_info *,
              void (CXX14_DETAIL_ABI_CDTOR_CALL *) (void *))
    __attribute__ ((__noreturn__));

  __cxa_eh_globals *
  __cxa_get_globals() CXX14_DETAIL_NOEXCEPT __attribute__ ((__const__));

#if CXX14_EP_BACKEND_ID == CXX14_EP_BACKEND_LIBCXXABI
  void __cxa_increment_exception_refcount(void *) CXX14_DETAIL_NOEXCEPT;
  void __cxa_decrement_exception_refcount(void *) CXX14_DETAIL_NOEXCEPT;
  void __cxa_rethrow_primary_exception(void *);
  void *__cxa_current_primary_exception() CXX14_DETAIL_NOEXCEPT;
#endif
}

}

namespace cxx14
{
namespace detail
{
namespace exception
{

#if defined(__SIZEOF_POINTER__) && (__SIZEOF_POINTER__ == 8)
__extension__ typedef unsigned long long _Unwind_Word;
__extension__ typedef unsigned long long _Unwind_Ptr;
#else
typedef unsigned int _Unwind_Word;
typedef unsigned int _Unwind_Ptr;
#endif
__extension__ typedef unsigned long long _Unwind_Exception_Class;

typedef enum
{
  _URC_NO_REASON = 0,
  _URC_FOREIGN_EXCEPTION_CAUGHT = 1,
  _URC_FATAL_PHASE2_ERROR = 2,
  _URC_FATAL_PHASE1_ERROR = 3,
  _URC_NORMAL_STOP = 4,
  _URC_END_OF_STACK = 5,
  _URC_HANDLER_FOUND = 6,
  _URC_INSTALL_CONTEXT = 7,
  _URC_CONTINUE_UNWIND = 8
} _Unwind_Reason_Code;

struct _Unwind_Exception;

typedef void (*_Unwind_Exception_Cleanup_Fn) (_Unwind_Reason_Code,
					      struct _Unwind_Exception *);

struct _Unwind_Exception
{
  _Unwind_Exception_Class exception_class;
  _Unwind_Exception_Cleanup_Fn exception_cleanup;

#if !defined (__USING_SJLJ_EXCEPTIONS__) && defined (__SEH__)
  _Unwind_Word private_[6];
#else
  _Unwind_Word private_1;
  _Unwind_Word private_2;
#endif

} __attribute__ ((__aligned__));

struct __cxa_exception
{
#if CXX14_EP_BACKEND_ID == CXX14_EP_BACKEND_LIBCXXABI
# if defined(__LP64__) || defined(_WIN64) || defined(_LIBCXXABI_ARM_EHABI)
  void *reserve;
  ::std::size_t referenceCount;
# endif
#endif
  ::std::type_info *exceptionType;
  void (CXX14_DETAIL_ABI_CDTOR_CALL *exceptionDestructor)(void *);

  void (*unexpectedHandler)();
  ::std::terminate_handler terminateHandler;

  __cxa_exception *nextException;

  int handlerCount;

#ifdef __ARM_EABI_UNWINDER__
  __cxa_exception* nextPropagatingException;

  int propagationCount;
#else
  int handlerSwitchValue;
  const unsigned char *actionRecord;
  const unsigned char *languageSpecificData;
  _Unwind_Ptr catchTemp;
  void *adjustedPtr;
#endif

#if CXX14_EP_BACKEND_ID == CXX14_EP_BACKEND_LIBCXXABI
# if !defined(__LP64__) && !defined(_WIN64) && !defined(_LIBCXXABI_ARM_EHABI)
  ::std::size_t referenceCount;
# endif
#endif

  _Unwind_Exception unwindHeader;
};

struct __cxa_eh_globals
{
  __cxa_exception *caughtExceptions;
  unsigned int uncaughtExceptions;
#ifdef __ARM_EABI_UNWINDER__
  __cxa_exception* propagatingExceptions;
#endif
};

static inline __cxa_exception *
__get_exception_header_from_obj (void *ptr)
{
  return reinterpret_cast<__cxa_exception *>(ptr) - 1;
}

static inline void *
__get_object_from_ue(_Unwind_Exception *eo) CXX14_DETAIL_NOEXCEPT
{
  return eo + 1;
}

static inline void *
__get_object_from_ambiguous_exception(__cxa_exception *p_or_d) CXX14_DETAIL_NOEXCEPT
{
  return __get_object_from_ue (&p_or_d->unwindHeader);
}

#if CXX14_EP_BACKEND_ID == CXX14_EP_BACKEND_LIBCXXABI
inline void
__exception_refcount_addref(void *__obj) CXX14_DETAIL_NOEXCEPT
{
  ::__cxxabiv1::__cxa_increment_exception_refcount(__obj);
}

inline bool
__exception_refcount_release(void *__obj) CXX14_DETAIL_NOEXCEPT
{
  ::__cxxabiv1::__cxa_decrement_exception_refcount(__obj);
  return false;
}
#endif

inline ::std::type_info *
__exception_type_of(void *__obj) CXX14_DETAIL_NOEXCEPT
{
  return __get_exception_header_from_obj (__obj)->exceptionType;
}

const _Unwind_Exception_Class __clang_primary_exception_class
= ((((((((_Unwind_Exception_Class) 'C'
	 << 8 | (_Unwind_Exception_Class) 'L')
	<< 8 | (_Unwind_Exception_Class) 'N')
       << 8 | (_Unwind_Exception_Class) 'G')
      << 8 | (_Unwind_Exception_Class) 'C')
     << 8 | (_Unwind_Exception_Class) '+')
    << 8 | (_Unwind_Exception_Class) '+')
   << 8 | (_Unwind_Exception_Class) '\0');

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
  return c == __gxx_primary_exception_class
      || c == __clang_primary_exception_class;
}

#if CXX14_EP_BACKEND_ID == CXX14_EP_BACKEND_LIBCXXABI
extern "C" {
# if CXX14_EP_LIBCXX_ABI_ID == CXX14_EP_LIBCXX_ABI_NEW
void _ZSt17rethrow_exceptionSt13exception_ptr(void *);
# else
void _ZSt17rethrow_exceptionNSt15__exception_ptr13exception_ptrE(void *);
# endif
}

#endif

#if CXX14_EP_BACKEND_ID == CXX14_EP_BACKEND_HOST_LIBSTDCXX
#if defined(__aarch64__)
struct __host_exception_ptr_return
{
  void *__ptr;
  __host_exception_ptr_return() : __ptr(0) { }
  __host_exception_ptr_return(const __host_exception_ptr_return& __o)
      : __ptr(__o.__ptr) { }
  ~__host_exception_ptr_return() { }
};
__host_exception_ptr_return
__host_current_exception()
  __asm__(CXX14_DETAIL_ABI_ASM_SYMBOL("_ZSt17current_exceptionv"));
#else
#if defined(__i386__) && !defined(_WIN32) && (defined(__GNUC__) || defined(__clang__))
CXX14_DETAIL_ABI_SRET_CALLEE_POPS
#endif
void
__host_current_exception(void *__ret)
  __asm__(CXX14_DETAIL_ABI_ASM_SYMBOL("_ZSt17current_exceptionv"));
#endif

void
__host_rethrow_exception(void *__ep)
  __asm__(CXX14_DETAIL_ABI_ASM_SYMBOL("_ZSt17rethrow_exceptionNSt15__exception_ptr13exception_ptrE"));

CXX14_DETAIL_ABI_THIS_CALL
void
__host_exception_ptr_copy_construct(void *__this, const void *__src)
  __asm__(CXX14_DETAIL_ABI_ASM_SYMBOL("_ZNSt15__exception_ptr13exception_ptrC1ERKS0_"));

CXX14_DETAIL_ABI_THIS_CALL
void
__host_exception_ptr_destroy(void *__this)
  __asm__(CXX14_DETAIL_ABI_ASM_SYMBOL("_ZNSt15__exception_ptr13exception_ptrD1Ev"));

CXX14_DETAIL_ABI_THIS_CALL
const ::std::type_info *
__host_exception_ptr_type(const void *__this)
  __asm__(CXX14_DETAIL_ABI_ASM_SYMBOL("_ZNKSt15__exception_ptr13exception_ptr20__cxa_exception_typeEv"));
#endif

}
}

namespace detail
{
namespace platform
{

typedef void *exception_ptr_abi_storage;

inline void exception_ptr_abi_create(void *__storage) CXX14_DETAIL_NOEXCEPT;
inline void exception_ptr_abi_copy(void *__dst, const void *__src) CXX14_DETAIL_NOEXCEPT;
inline void exception_ptr_abi_assign(void *__dst, const void *__src) CXX14_DETAIL_NOEXCEPT;
inline void exception_ptr_abi_move(void *__dst, const void *__src) CXX14_DETAIL_NOEXCEPT;
inline void exception_ptr_abi_destroy(void *__storage) CXX14_DETAIL_NOEXCEPT;
inline void exception_ptr_abi_swap(void *__lhs, void *__rhs) CXX14_DETAIL_NOEXCEPT;
inline bool exception_ptr_abi_equal(const void *__lhs, const void *__rhs) CXX14_DETAIL_NOEXCEPT;
inline bool exception_ptr_abi_to_bool(const void *__storage) CXX14_DETAIL_NOEXCEPT;
inline void exception_ptr_abi_current(void *__storage) CXX14_DETAIL_NOEXCEPT;
inline void exception_ptr_abi_rethrow(const void *__storage);
inline const void *exception_ptr_abi_type(const void *__storage) CXX14_DETAIL_NOEXCEPT;

inline void
exception_ptr_abi_create(void *__storage) CXX14_DETAIL_NOEXCEPT
{
  *static_cast<void **>(__storage) = 0;
}

inline void
exception_ptr_abi_copy(void *__dst, const void *__src) CXX14_DETAIL_NOEXCEPT
{
#if CXX14_EP_BACKEND_ID == CXX14_EP_BACKEND_HOST_LIBSTDCXX
  ::cxx14::detail::exception::__host_exception_ptr_copy_construct(__dst, __src);
#else
  void *__obj = *static_cast<void *const *>(__src);
  *static_cast<void **>(__dst) = __obj;
  if (__obj)
    ::cxx14::detail::exception::__exception_refcount_addref(__obj);
#endif
}

inline void
exception_ptr_abi_assign(void *__dst, const void *__src) CXX14_DETAIL_NOEXCEPT
{
  if (__dst == __src)
    return;
  exception_ptr_abi_destroy(__dst);
  exception_ptr_abi_copy(__dst, __src);
}

inline void
exception_ptr_abi_move(void *__dst, const void *__src) CXX14_DETAIL_NOEXCEPT
{
  *static_cast<void **>(__dst) = *static_cast<void *const *>(__src);
  *static_cast<void **>(const_cast<void *>(__src)) = 0;
}

inline void
exception_ptr_abi_destroy(void *__storage) CXX14_DETAIL_NOEXCEPT
{
  void *__obj = *static_cast<void *const *>(__storage);
  if (!__obj)
    return;
#if CXX14_EP_BACKEND_ID == CXX14_EP_BACKEND_HOST_LIBSTDCXX
  ::cxx14::detail::exception::__host_exception_ptr_destroy(__storage);
#else
  ::cxx14::detail::exception::__exception_refcount_release(__obj);
#endif
  *static_cast<void **>(__storage) = 0;
}

inline void
exception_ptr_abi_swap(void *__lhs, void *__rhs) CXX14_DETAIL_NOEXCEPT
{
  void *__tmp = *static_cast<void **>(__lhs);
  *static_cast<void **>(__lhs) = *static_cast<void **>(__rhs);
  *static_cast<void **>(__rhs) = __tmp;
}

inline bool
exception_ptr_abi_equal(const void *__lhs, const void *__rhs) CXX14_DETAIL_NOEXCEPT
{
  return *static_cast<void *const *>(__lhs)
         == *static_cast<void *const *>(__rhs);
}

inline bool
exception_ptr_abi_to_bool(const void *__storage) CXX14_DETAIL_NOEXCEPT
{
  return *static_cast<void *const *>(__storage) != 0;
}

inline void
exception_ptr_abi_current(void *__storage) CXX14_DETAIL_NOEXCEPT
{
#if CXX14_EP_BACKEND_ID == CXX14_EP_BACKEND_LIBCXXABI
  *static_cast<void **>(__storage) =
    ::__cxxabiv1::__cxa_current_primary_exception();
#else
#if defined(__aarch64__)
  ::cxx14::detail::exception::__host_exception_ptr_return __ret =
    ::cxx14::detail::exception::__host_current_exception();
  *static_cast<void **>(__storage) = __ret.__ptr;
#else
  ::cxx14::detail::exception::__host_current_exception(__storage);
#endif
#endif
}

inline void
exception_ptr_abi_rethrow(const void *__storage)
{
#if CXX14_EP_BACKEND_ID == CXX14_EP_BACKEND_LIBCXXABI
# if CXX14_EP_LIBCXX_ABI_ID == CXX14_EP_LIBCXX_ABI_NEW
  ::cxx14::detail::exception::_ZSt17rethrow_exceptionSt13exception_ptr(
    const_cast<void *>(__storage));
# else
  ::cxx14::detail::exception::
    _ZSt17rethrow_exceptionNSt15__exception_ptr13exception_ptrE(
      const_cast<void *>(__storage));
# endif
  ::abort();
#else
  ::cxx14::detail::exception::__host_rethrow_exception(
    const_cast<void *>(__storage));
  ::abort();
#endif
}

inline const void *
exception_ptr_abi_type(const void *__storage) CXX14_DETAIL_NOEXCEPT
{
  if (!*static_cast<void *const *>(__storage))
    return 0;
#if CXX14_EP_BACKEND_ID == CXX14_EP_BACKEND_HOST_LIBSTDCXX
  return ::cxx14::detail::exception::__host_exception_ptr_type(__storage);
#else
  return ::cxx14::detail::exception::__exception_type_of(
    *static_cast<void *const *>(__storage));
#endif
}

}
}

}

#undef CXX14_DETAIL_ABI_CDTOR_CALL

#endif

#endif
