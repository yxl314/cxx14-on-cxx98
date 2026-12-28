// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#ifndef CXX14_DETAIL_PLATFORM_ABI_EH_HPP
#define CXX14_DETAIL_PLATFORM_ABI_EH_HPP 1

#include <cxx14/detail/platform/abi/select.hpp>
#include <cxx14/detail/platform/select/platform_id.hpp>

#if CXX14_HAS_ITANIUM_EH

#include <cxx14/detail/platform/abi/itanium.hpp>

#elif CXX14_HAS_MSVC_EH

#include <cxx14/detail/platform/abi/msvc.hpp>

#endif

#if CXX14_HAS_ITANIUM_EH || CXX14_HAS_MSVC_EH

namespace cxx14
{
namespace detail
{
namespace platform
{

struct exception_ptr_ops_abi_forward
{
  static void create(void *__storage) CXX14_DETAIL_NOEXCEPT
  { exception_ptr_abi_create(__storage); }

  static void copy(void *__dst, const void *__src) CXX14_DETAIL_NOEXCEPT
  { exception_ptr_abi_copy(__dst, __src); }

  static void assign(void *__dst, const void *__src) CXX14_DETAIL_NOEXCEPT
  { exception_ptr_abi_assign(__dst, __src); }

  static void move(void *__dst, const void *__src) CXX14_DETAIL_NOEXCEPT
  { exception_ptr_abi_move(__dst, __src); }

  static void destroy(void *__storage) CXX14_DETAIL_NOEXCEPT
  { exception_ptr_abi_destroy(__storage); }

  static void swap(void *__lhs, void *__rhs) CXX14_DETAIL_NOEXCEPT
  { exception_ptr_abi_swap(__lhs, __rhs); }

  static bool equal(const void *__lhs, const void *__rhs) CXX14_DETAIL_NOEXCEPT
  { return exception_ptr_abi_equal(__lhs, __rhs); }

  static bool to_bool(const void *__storage) CXX14_DETAIL_NOEXCEPT
  { return exception_ptr_abi_to_bool(__storage); }

  static void current(void *__storage) CXX14_DETAIL_NOEXCEPT
  { exception_ptr_abi_current(__storage); }

  static void rethrow(const void *__storage)
  { exception_ptr_abi_rethrow(__storage); }

  static const void *type(const void *__storage) CXX14_DETAIL_NOEXCEPT
  { return exception_ptr_abi_type(__storage); }
};

template<platform_id P>
struct exception_ptr_ops;

template<>
struct exception_ptr_ops<id_posix> : exception_ptr_ops_abi_forward
{
};

template<>
struct exception_ptr_ops<id_win32> : exception_ptr_ops_abi_forward
{
};

template<>
struct exception_ptr_ops<id_single> : exception_ptr_ops_abi_forward
{
};

}
}
}

#endif

#endif
