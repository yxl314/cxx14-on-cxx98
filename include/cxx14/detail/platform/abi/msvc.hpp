// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#ifndef CXX14_DETAIL_PLATFORM_ABI_MSVC_HPP
#define CXX14_DETAIL_PLATFORM_ABI_MSVC_HPP 1


#include <cxx14/detail/platform/compiler/noexcept_spec.hpp>

#if defined(_MSC_VER) && (_MSC_VER < 1900)
# error "cxx14 MSVC exception_ptr 后端要求 VS2015（_MSC_VER >= 1900）的 std::exception_ptr/vcruntime ABI"
#endif

#if defined(_MSC_VER) && !defined(_CPPUNWIND)
# error "cxx14 MSVC exception_ptr 后端要求开启 C++ 异常（/EHsc 等；_CPPUNWIND 未定义）"
#endif

#include <cxx14/detail/platform/abi/select.hpp>

#if CXX14_HAS_MSVC_EH

#if CXX14_HAS_ITANIUM_EH
# error "cxx14/detail/platform/abi/msvc.hpp 与 Itanium ABI 分支互斥（CXX14_HAS_ITANIUM_EH 被覆盖为 1？）"
#endif

#include <cstddef>
#include <cstring>
#include <exception>
#include <typeinfo>
#include <utility>

#include <cxx14/detail/platform/select/exception_ops.hpp>

namespace cxx14
{
namespace detail
{
namespace platform
{
namespace abi
{
namespace msvc
{


struct host_exception_ptr
{
  void *data1;
  void *data2;
};

typedef char host_exception_ptr_size_check[
  sizeof(host_exception_ptr) == sizeof(::std::exception_ptr) ? 1 : -1];

static const unsigned long eh_exception_number = 0xE06D7363UL;
static const unsigned long eh_magic_number_1 = 0x19930520UL;
static const unsigned long eh_magic_number_2 = 0x19930521UL;
static const unsigned long eh_magic_number_3 = 0x19930522UL;
#if defined(_M_X64) || defined(_M_ARM64)
enum { eh_exception_parameters = 4 };
typedef unsigned long long eh_info_word;
#else
enum { eh_exception_parameters = 3 };
typedef unsigned long eh_info_word;
#endif

#if defined(_M_X64) || defined(_M_ARM64)

struct exception_record
{
  unsigned long exception_code;
  unsigned long exception_flags;
  void *exception_record;
  void *exception_address;
  unsigned long number_parameters;
  unsigned long reserved;
  eh_info_word information[4];
};

struct throw_info
{
  unsigned int attributes;
  int pmfn_unwind;
  int forward_compat;
  int catchable_type_array;
};

struct catchable_type
{
  unsigned int properties;
  int type_descriptor;
  int this_displacement[3];
  int size_or_offset;
  int copy_function;
};

struct catchable_type_array
{
  int count;
  int array[1];
};

#else

struct exception_record
{
  unsigned long exception_code;
  unsigned long exception_flags;
  void *exception_record;
  void *exception_address;
  unsigned long number_parameters;
  eh_info_word information[3];
};

struct catchable_type
{
  unsigned int properties;
  const ::std::type_info *type_descriptor;
  int this_displacement[3];
  int size_or_offset;
  void (__cdecl *copy_function)(void *);
};

struct catchable_type_array
{
  int count;
  const catchable_type *array[1];
};

struct throw_info
{
  unsigned int attributes;
  void (__cdecl *pmfn_unwind)(void *);
  int (__cdecl *forward_compat)(...);
  const catchable_type_array *catchable_type_array;
};

#endif

inline const ::std::type_info *
exception_type_of(const ::std::exception_ptr &__ep) CXX14_DETAIL_NOEXCEPT
{
  if (!__ep)
    return 0;

  host_exception_ptr __raw;
  ::std::memset(&__raw, 0, sizeof __raw);
  ::std::memcpy(&__raw, &__ep, sizeof __raw);
  if (!__raw.data1)
    return 0;

  const exception_record *__record =
    static_cast<const exception_record *>(__raw.data1);
  if (__record->exception_code != eh_exception_number)
    return 0;
  if (__record->number_parameters != eh_exception_parameters)
    return 0;

  const unsigned long __magic =
    static_cast<unsigned long>(__record->information[0]);
  if (__magic != eh_magic_number_1 && __magic != eh_magic_number_2
      && __magic != eh_magic_number_3)
    return 0;

#if defined(_M_X64) || defined(_M_ARM64)
  const void *__throw_info_raw =
    reinterpret_cast<const void *>(
      static_cast<eh_info_word>(__record->information[2]));
  const char *__image_base =
    reinterpret_cast<const char *>(
      static_cast<eh_info_word>(__record->information[3]));
  if (!__throw_info_raw || !__image_base)
    return 0;

  const throw_info *__throw_info =
    static_cast<const throw_info *>(__throw_info_raw);
  if (!__throw_info->catchable_type_array)
    return 0;

  const catchable_type_array *__types =
    reinterpret_cast<const catchable_type_array *>(
      __image_base + __throw_info->catchable_type_array);
  if (__types->count < 1 || __types->count > 64)
    return 0;

  const catchable_type *__type =
    reinterpret_cast<const catchable_type *>(
      __image_base + __types->array[0]);
  if (!__type || !__type->type_descriptor)
    return 0;
  return reinterpret_cast<const ::std::type_info *>(
    __image_base + __type->type_descriptor);
#else
  const throw_info *__throw_info =
    static_cast<const throw_info *>(
      reinterpret_cast<const void *>(
        static_cast<eh_info_word>(__record->information[2])));
  if (!__throw_info || !__throw_info->catchable_type_array)
    return 0;

  const catchable_type_array *__types = __throw_info->catchable_type_array;
  if (__types->count < 1 || __types->count > 64)
    return 0;

  const catchable_type *__type = __types->array[0];
  if (!__type || !__type->type_descriptor)
    return 0;
  return __type->type_descriptor;
#endif
}

}
}

typedef ::std::exception_ptr exception_ptr_abi_storage;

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
  *static_cast< ::std::exception_ptr *>(__storage) = ::std::exception_ptr();
}

inline void
exception_ptr_abi_copy(void *__dst, const void *__src) CXX14_DETAIL_NOEXCEPT
{
  *static_cast< ::std::exception_ptr *>(__dst)
    = *static_cast<const ::std::exception_ptr *>(__src);
}

inline void
exception_ptr_abi_assign(void *__dst, const void *__src) CXX14_DETAIL_NOEXCEPT
{
  if (__dst == __src)
    return;
  *static_cast< ::std::exception_ptr *>(__dst)
    = *static_cast<const ::std::exception_ptr *>(__src);
}

inline void
exception_ptr_abi_move(void *__dst, const void *__src) CXX14_DETAIL_NOEXCEPT
{
  *static_cast< ::std::exception_ptr *>(__dst)
    = *static_cast<const ::std::exception_ptr *>(__src);
  *static_cast< ::std::exception_ptr *>(const_cast<void *>(__src))
    = ::std::exception_ptr();
}

inline void
exception_ptr_abi_destroy(void *__storage) CXX14_DETAIL_NOEXCEPT
{
  *static_cast< ::std::exception_ptr *>(__storage) = ::std::exception_ptr();
}

inline void
exception_ptr_abi_swap(void *__lhs, void *__rhs) CXX14_DETAIL_NOEXCEPT
{
  ::std::swap(*static_cast< ::std::exception_ptr *>(__lhs),
              *static_cast< ::std::exception_ptr *>(__rhs));
}

inline bool
exception_ptr_abi_equal(const void *__lhs, const void *__rhs) CXX14_DETAIL_NOEXCEPT
{
  return *static_cast<const ::std::exception_ptr *>(__lhs)
         == *static_cast<const ::std::exception_ptr *>(__rhs);
}

inline bool
exception_ptr_abi_to_bool(const void *__storage) CXX14_DETAIL_NOEXCEPT
{
  return static_cast<bool>(
    *static_cast<const ::std::exception_ptr *>(__storage));
}

inline void
exception_ptr_abi_current(void *__storage) CXX14_DETAIL_NOEXCEPT
{
  *static_cast< ::std::exception_ptr *>(__storage) = ::std::current_exception();
}

inline void
exception_ptr_abi_rethrow(const void *__storage)
{
  ::std::rethrow_exception(
    *static_cast<const ::std::exception_ptr *>(__storage));
}

inline const void *
exception_ptr_abi_type(const void *__storage) CXX14_DETAIL_NOEXCEPT
{
  return ::cxx14::detail::platform::abi::msvc::exception_type_of(
    *static_cast<const ::std::exception_ptr *>(__storage));
}

}
}
}

#endif

#endif
