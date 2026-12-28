// 版权与许可 —— 本文件改造自 GCC 6.4 libstdc++ bits/align.h、<memory>（third_party 只读参考），
// 属 GNU ISO C++ Library 的衍生作品，版权与许可随原文件：
//
// Copyright (C) 2001-2016 Free Software Foundation, Inc.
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

#ifndef CXX14_DETAIL_MEMORY_ALIGN_HPP
#define CXX14_DETAIL_MEMORY_ALIGN_HPP 1


#include <cxx14/detail/platform/compiler/noexcept_spec.hpp>

#include <cstddef>

namespace cxx14
{
namespace detail
{
namespace memory
{

inline void*
align(::std::size_t __alignment, ::std::size_t __size,
      void*& __ptr, ::std::size_t& __space) CXX14_DETAIL_NOEXCEPT
{
  if (__alignment == 0 || (__alignment & (__alignment - 1)) != 0)
    return 0;

  const ::std::size_t __uintptr =
    reinterpret_cast< ::std::size_t>(__ptr);
  ::std::size_t __aligned =
    (__uintptr + __alignment - 1) & ~(__alignment - 1);
  if (__aligned < __uintptr)
    return 0;

  const ::std::size_t __diff = __aligned - __uintptr;
  if (__space < __diff || __space - __diff < __size)
    return 0;

  __ptr = reinterpret_cast<void*>(__aligned);
  __space -= __diff;
  return __ptr;
}

}
}

using detail::memory::align;

}

#endif
