// 版权与许可 —— 本文件改造自 GCC 6.4 libstdc++ bits/uses_allocator.h（third_party 只读参考），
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

#ifndef CXX14_DETAIL_MEMORY_USES_ALLOCATOR_HPP
#define CXX14_DETAIL_MEMORY_USES_ALLOCATOR_HPP 1


#include <cxx14/detail/platform/compiler/noexcept_spec.hpp>

#include <cstddef>

#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/detail/container/allocator.hpp>
#include <cxx14/detail/container/memory.hpp>

namespace cxx14
{
namespace detail
{
namespace memory
{

struct __erased_type { };

template<typename _Alloc, typename _Tp>
struct __is_erased_or_convertible
  : cxx14::integral_constant<bool,
      cxx14::is_same<_Tp, __erased_type>::value
      || cxx14::is_convertible<_Alloc, _Tp>::value>
{ };

template<typename _Tp>
struct __has_allocator_type
{
  template<typename _U> static char _S_test(typename _U::allocator_type*);
  template<typename _U> static char (&_S_test(...))[2];
  enum { value = sizeof(_S_test<_Tp>(0)) == 1 };
};

template<typename _Tp, typename _Alloc,
	 bool = __has_allocator_type<_Tp>::value>
struct __uses_allocator_helper
  : cxx14::false_type
{ };

template<typename _Tp, typename _Alloc>
struct __uses_allocator_helper<_Tp, _Alloc, true>
  : __is_erased_or_convertible<_Alloc, typename _Tp::allocator_type>
{ };

struct allocator_arg_t
{
#if CXX14_TT_CXX11
  explicit allocator_arg_t() = default;
#else
  explicit CXX14_DETAIL_CONSTEXPR allocator_arg_t() CXX14_DETAIL_NOEXCEPT { }
#endif
};

static CXX14_DETAIL_CONSTEXPR allocator_arg_t allocator_arg = allocator_arg_t();

template<typename _Tp, typename _Alloc>
struct uses_allocator
  : __uses_allocator_helper<_Tp, _Alloc>
{ };

struct __uses_alloc_base { };

struct __uses_alloc0 : __uses_alloc_base
{
  struct _Sink { void operator=(const void*) { } } _M_a;
};

template<typename _Alloc>
struct __uses_alloc1 : __uses_alloc_base { const _Alloc* _M_a; };

template<typename _Alloc>
struct __uses_alloc2 : __uses_alloc_base { const _Alloc* _M_a; };

template<bool _Uses, typename _Tp, typename _Alloc>
struct __uses_alloc : __uses_alloc0
{ };

template<typename _Tp, typename _Alloc>
struct __uses_alloc<true, _Tp, _Alloc>
  : __uses_alloc2<_Alloc>
{ };

template<typename _Tp, typename _Alloc>
struct __uses_alloc_t
  : __uses_alloc<uses_allocator<_Tp, _Alloc>::value, _Tp, _Alloc>
{ typedef __uses_alloc<uses_allocator<_Tp, _Alloc>::value, _Tp, _Alloc> type; };

template<typename _Tp, typename _Alloc>
inline typename __uses_alloc_t<_Tp, _Alloc>::type
__use_alloc(const _Alloc& __a)
{
  typedef typename __uses_alloc_t<_Tp, _Alloc>::type _Ret;
  _Ret __ret;
  __ret._M_a = cxx14::addressof(__a);
  return __ret;
}

}
}

using detail::memory::allocator_arg_t;
using detail::memory::allocator_arg;
using detail::memory::uses_allocator;

}

#endif
