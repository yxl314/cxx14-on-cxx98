// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#ifndef CXX14_DETAIL_PLATFORM_SELECT_TRAITS_HPP
#define CXX14_DETAIL_PLATFORM_SELECT_TRAITS_HPP 1

#include <cxx14/detail/platform/select/platform_id.hpp>

namespace cxx14
{
namespace detail
{
namespace platform
{

template<platform_id P>
struct platform_traits;

template<>
struct platform_traits<id_posix>
{
  enum
  {
    has_pthread = 1,
    has_futex = CXX14_PLATFORM_HAS_FUTEX,
    has_clock_gettime = CXX14_PLATFORM_HAS_CLOCK_GETTIME,
    has_syscall = CXX14_PLATFORM_HAS_SYSCALL,
    has_win32 = 0,
    has_single = 0
  };
};

template<>
struct platform_traits<id_win32>
{
  enum
  {
    has_pthread = 0,
    has_futex = 0,
    has_clock_gettime = 0,
    has_syscall = 0,
    has_win32 = 1,
    has_single = 0
  };
};

template<>
struct platform_traits<id_single>
{
  enum
  {
    has_pthread = 0,
    has_futex = 0,
    has_clock_gettime = CXX14_PLATFORM_HAS_CLOCK_GETTIME,
    has_syscall = 0,
    has_win32 = 0,
    has_single = 1
  };
};

}
}
}

#endif
