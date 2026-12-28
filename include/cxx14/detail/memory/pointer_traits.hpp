// 版权与许可 —— 本文件改造自 GCC 6.4 libstdc++ bits/ptr_traits.h（third_party 只读参考），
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

#ifndef CXX14_DETAIL_MEMORY_POINTER_TRAITS_HPP
#define CXX14_DETAIL_MEMORY_POINTER_TRAITS_HPP 1


#include <cxx14/detail/platform/compiler/noexcept_spec.hpp>

#include <cstddef>

#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/detail/memory/traits_probe.hpp>
#include <cxx14/detail/container/memory.hpp>

namespace cxx14
{
namespace detail
{
namespace memory
{

class __undefined;

template<typename _Tp, bool = __has_element_type<_Tp>::value>
struct __pointer_element
{ typedef __undefined type; };

template<typename _Tp>
struct __pointer_element<_Tp, true>
{ typedef typename _Tp::element_type type; };

template<typename _Tp>
struct __make_not_void
{ typedef typename conditional<is_void<_Tp>::value, __undefined, _Tp>::type type; };

template<typename _Tp, bool = __has_difference_type<_Tp>::value>
struct __pointer_difference
{ typedef ::std::ptrdiff_t type; };

template<typename _Tp>
struct __pointer_difference<_Tp, true>
{ typedef typename _Tp::difference_type type; };

template<typename _Ptr, typename _Up, bool = true>
struct __pointer_rebind
{ };

template<typename _Ptr>
struct pointer_traits
{
  typedef _Ptr pointer;
  typedef typename __pointer_element<_Ptr>::type element_type;
  typedef typename __pointer_difference<_Ptr>::type difference_type;

  template<typename _Up>
  struct rebind
  { typedef typename _Ptr::template rebind<_Up>::other other; };

  static pointer
  pointer_to(typename __make_not_void<element_type>::type& __e)
  { return _Ptr::pointer_to(__e); }
};

template<typename _Tp>
struct pointer_traits<_Tp*>
{
  typedef _Tp* pointer;
  typedef _Tp  element_type;
  typedef ::std::ptrdiff_t difference_type;

  template<typename _Up>
  struct rebind
  { typedef _Up* other; };

  static pointer
  pointer_to(typename __make_not_void<element_type>::type& __r) CXX14_DETAIL_NOEXCEPT
  { return cxx14::addressof(__r); }
};

template<typename _Ptr, typename _Tp>
struct __ptr_rebind
{ typedef typename pointer_traits<_Ptr>::template rebind<_Tp>::other type; };

}
}

using detail::memory::pointer_traits;
using detail::memory::__ptr_rebind;

}

#endif
