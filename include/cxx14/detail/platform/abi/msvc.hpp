// -*- C++ -*-
// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
// cxx14/detail/platform/abi/msvc.hpp —— MSVC（MS ABI / SEH）异常 ABI 后端。
//
// 本文件是 MSVC EH 的 ABI 收拢点，只保留 ABI 解码与原语（唯一公开壳在
// <cxx14/error/exception.hpp>）：
//   * MS EH（SEH）只读 ABI 布局：EXCEPTION_RECORD 前缀、_ThrowInfo /
//     _CatchableTypeArray / _CatchableType（x64 image-relative 偏移、x86 绝对指针两套）；
//   * CXX14_EXCEPTION_TYPE_CXA() 的 MSVC 实现（只读解码 vcruntime 的 EH 布局）；
//   * exception_ptr ABI 原语（委托宿主 vcruntime 的 __ExceptionPtr* 稳定 ABI 入口）；
//   * exception_ptr_abi_storage = 宿主 std::exception_ptr（x64 16B/x86 8B）。
// 选择边界：由 <cxx14/detail/platform/abi/eh.hpp> 在 CXX14_HAS_MSVC_EH==1 时 include。
// 限制：需要 VS2015+（_MSC_VER >= 1900）与 /EH 开档；与 GNU 路径不承诺 exception_ptr 二进制互通；
// 跨 DLL 时与 &typeid(T) 的指针相等不成立（type_info::operator== 按修饰名值比较成立）。
// 该头是 detail 内部实现，只允许库头包含（check_layout L5）。

#ifndef CXX14_DETAIL_PLATFORM_ABI_MSVC_HPP
#define CXX14_DETAIL_PLATFORM_ABI_MSVC_HPP 1


#include <cxx14/detail/platform/compiler/noexcept_spec.hpp>

// 平台守卫：先做「直接包含」时的明确诊断（公共路径不会在这种情况下选本头），
// 再决定是否展开实现。
#if defined(_MSC_VER) && (_MSC_VER < 1900)
# error "cxx14 MSVC exception_ptr 后端要求 VS2015（_MSC_VER >= 1900）的 std::exception_ptr/vcruntime ABI"
#endif

#if defined(_MSC_VER) && !defined(_CPPUNWIND)
# error "cxx14 MSVC exception_ptr 后端要求开启 C++ 异常（/EHsc 等；_CPPUNWIND 未定义）"
#endif

#include <cxx14/detail/platform/abi/select.hpp>

#if CXX14_HAS_MSVC_EH

/* 与 Itanium 分支互斥：防止用户 -DCXX14_HAS_ITANIUM_EH=1 覆盖后两个 EH
 * 后端同时展开（与迁移前的互斥断言一致）。 */
#if CXX14_HAS_ITANIUM_EH
# error "cxx14/detail/platform/abi/msvc.hpp 与 Itanium ABI 分支互斥（CXX14_HAS_ITANIUM_EH 被覆盖为 1？）"
#endif

#include <cstddef>
#include <cstring>
#include <exception>
#include <typeinfo>
#include <utility>

/* 1.1.9：exception_ptr 原语声明/定义在本后端头；exception_ptr_ops 转发体与
 * 特化在 abi/eh.hpp（include 本头之后）。这里显式 include select/exception_ops.hpp
 * 仅为保留 exception_ptr_ops 模板前置声明（与 platform.hpp 路径一致）。 */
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


// 一、宿主 std::exception_ptr 存储镜像（<exception> 的 _Data1/_Data2）：只做
// “按 void* 传址”的只读视图（vcruntime 的 __ExceptionPtr* 入口是 void* 形参）；
// 生命周期/引用计数由宿主 std::exception_ptr 负责，本库不写该存储。
struct host_exception_ptr
{
  void *data1; // vcruntime：EXCEPTION_RECORD*（非空时）
  void *data2; // vcruntime：记录块的附加字段（本库不读）
};

typedef char host_exception_ptr_size_check[
  sizeof(host_exception_ptr) == sizeof(::std::exception_ptr) ? 1 : -1];

// 二、MSVC EH 只读布局（来源：MSVC 随附的 <ehdata_values.h>/<ehdata.h>/
// <ehdata_forceinclude.h>/<rttidata.h>/<winnt.h>，逐字对照）：只声明解码需要的字段；
// x64（含 ARM64）用 image-relative 偏移，x86 用绝对指针。

// winnt.h：EXCEPTION_RECORD.ExceptionCode（'msc' | 0xE0000000）
static const unsigned long eh_exception_number = 0xE06D7363UL;
// ehdata_values.h：EH_MAGIC_NUMBER1/2/3（ExceptionInformation[0]）
static const unsigned long eh_magic_number_1 = 0x19930520UL;
static const unsigned long eh_magic_number_2 = 0x19930521UL;
static const unsigned long eh_magic_number_3 = 0x19930522UL;
// ehdata_values.h：EH_EXCEPTION_PARAMETERS（x64 含 pThrowImageBase 为 4，x86 为 3）
#if defined(_M_X64) || defined(_M_ARM64)
enum { eh_exception_parameters = 4 };
typedef unsigned long long eh_info_word;
#else
enum { eh_exception_parameters = 3 };
typedef unsigned long eh_info_word;
#endif

#if defined(_M_X64) || defined(_M_ARM64)

// winnt.h EXCEPTION_RECORD 前缀（x64：字段 8 字节对齐；只用到前 4 个
// ExceptionInformation，实际数组 15 个，读前缀合法）。
struct exception_record
{
  unsigned long exception_code;
  unsigned long exception_flags;
  void *exception_record;
  void *exception_address;
  unsigned long number_parameters;
  unsigned long reserved; // 8 字节对齐填充
  eh_info_word information[4];
};

// ehdata_forceinclude.h _ThrowInfo（_EH_RELATIVE_TYPEINFO=1：PMFN=int，
// pForwardCompat/pCatchableTypeArray 均为 image-relative int 偏移）。
struct throw_info
{
  unsigned int attributes;
  int pmfn_unwind;
  int forward_compat;
  int catchable_type_array;
};

// ehdata_forceinclude.h _CatchableType（image-relative pType）。
struct catchable_type
{
  unsigned int properties;
  int type_descriptor;    // image-relative offset of _TypeDescriptor
  int this_displacement[3]; // PMD
  int size_or_offset;
  int copy_function;
};

// ehdata_forceinclude.h _CatchableTypeArray（变长，n 个 image-relative int）。
struct catchable_type_array
{
  int count;
  int array[1];
};

#else // x86 / 其它 32 位 Windows：_EH_RELATIVE_TYPEINFO=0（绝对指针）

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
  // _TypeDescriptor* 与 std::type_info 布局同构（vftable + spare/未修饰名 +
  // 修饰名；见 rttidata.h / vcruntime_typeinfo.h），直接以 type_info* 视之。
  const ::std::type_info *type_descriptor;
  int this_displacement[3]; // PMD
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

#endif // _M_X64 || _M_ARM64

// 异常对象的动态类型（std::type_info*）；无法识别时返回 0。
//
// 只读：记录由 vcruntime 持有（本函数调用时宿主 exception_ptr 形参仍存活），
// 校验失败（非 C++ 异常 / magic 不符 / 参数数不符 / 首 CatchableType 缺失）
// 一律返回 0，绝不读未验证的偏移。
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

} // namespace msvc
} // namespace abi

/* 公开壳的 ABI 存储适配类型（MSVC：= 宿主 std::exception_ptr；x64 16B/x86 8B）。
 * exception_ptr_ops 的 storage 契约见 select/exception_ops.hpp。 */
typedef ::std::exception_ptr exception_ptr_abi_storage;

// 三、exception_ptr ABI 原语（MSVC EH 实现）
//
// 1.1.9 起原语声明与 inline 定义只在本后端头（及 abi/eh.hpp 的转发体）可见；
// select/exception_ops.hpp 仅保留 exception_ptr_ops 模板前置声明。先集中前置
// 声明（原语间互相调用），随后逐个 inline 定义。
// 存储契约：storage 指向公开壳的 exception_ptr_abi_storage（= 宿主 std::exception_ptr）；
// 生命周期/引用计数/重抛全部委托 vcruntime，本库不碰 SEH 内部状态。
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

/* 移动语义：把 __src 的所有权转移给 __dst（__src 置空，引用计数不变）。
 * 宿主 std::exception_ptr 移动 = 两指针搬运 + 源清空；用拷贝赋值 + 源置空
 * 表达同一语义（不依赖 std::move）。 */
inline void
exception_ptr_abi_move(void *__dst, const void *__src) CXX14_DETAIL_NOEXCEPT
{
  *static_cast< ::std::exception_ptr *>(__dst)
    = *static_cast<const ::std::exception_ptr *>(__src);
  *static_cast< ::std::exception_ptr *>(const_cast<void *>(__src))
    = ::std::exception_ptr();
}

/* 释放所持引用并把存储置空（等价于 std::exception_ptr 析构 + 空值；成员本体
 * 的自动析构仍由公开壳负责，故这里不真正销毁对象）。 */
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

} // namespace platform
} // namespace detail
} // namespace cxx14

#endif // CXX14_HAS_MSVC_EH

#endif // CXX14_DETAIL_PLATFORM_ABI_MSVC_HPP
