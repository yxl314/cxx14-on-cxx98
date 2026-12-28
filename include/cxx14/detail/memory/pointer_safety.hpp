// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#ifndef CXX14_DETAIL_MEMORY_POINTER_SAFETY_HPP
#define CXX14_DETAIL_MEMORY_POINTER_SAFETY_HPP 1


#include <cxx14/detail/platform/compiler/noexcept_spec.hpp>

#include <cstddef>

namespace cxx14
{
namespace detail
{
namespace memory
{

struct pointer_safety
{
  enum _enum
  {
    relaxed = 0,
    preferred = 1,
    strict = 2
  };

  CXX14_DETAIL_CONSTEXPR pointer_safety(_enum __e = relaxed) CXX14_DETAIL_NOEXCEPT
    : _M_e(__e)
  {
  }
  CXX14_DETAIL_CONSTEXPR operator _enum() const CXX14_DETAIL_NOEXCEPT { return _M_e; }

private:
  _enum _M_e;
};

inline void
declare_reachable(void*)
{
}

template <typename _Tp>
inline _Tp*
undeclare_reachable(_Tp* __p)
{
  return __p;
}

inline void
declare_no_pointers(char*, std::size_t)
{
}

inline void
undeclare_no_pointers(char*, std::size_t)
{
}

inline pointer_safety
get_pointer_safety() CXX14_DETAIL_NOEXCEPT
{
  return pointer_safety::relaxed;
}

}
}
}

#endif
