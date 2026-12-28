// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#ifndef CXX14_DETAIL_PLATFORM_SELECT_BACKEND_HPP
#define CXX14_DETAIL_PLATFORM_SELECT_BACKEND_HPP 1

#include <cxx14/detail/platform/select/platform_id.hpp>

namespace cxx14
{
namespace detail
{
namespace platform
{

struct os_posix_backend_tag
{
};

struct os_win32_backend_tag
{
};

struct os_single_backend_tag
{
};

struct concurrency_ops;

namespace posix
{
struct clock;
struct wait_address;
}

namespace win32
{
struct clock;
struct wait_address;
}

namespace single
{
struct clock;
struct wait_address;
}

template<platform_id P>
struct platform_backend;

template<>
struct platform_backend<id_posix>
{
  typedef os_posix_backend_tag os_tag;
  typedef concurrency_ops concurrency;
  typedef posix::clock clock;
  typedef posix::wait_address wait_address;
  enum
  {
    available = 1
  };
};

template<>
struct platform_backend<id_win32>
{
  typedef os_win32_backend_tag os_tag;
  typedef concurrency_ops concurrency;
  typedef win32::clock clock;
  typedef win32::wait_address wait_address;
  enum
  {
    available = 1
  };
};

template<>
struct platform_backend<id_single>
{
  typedef os_single_backend_tag os_tag;
  typedef concurrency_ops concurrency;
  typedef single::clock clock;
  typedef single::wait_address wait_address;
  enum
  {
    available = 1
  };
};

template<platform_id P>
struct platform_os_tag
{
  typedef typename platform_backend<P>::os_tag type;
};

}
}
}

#endif
