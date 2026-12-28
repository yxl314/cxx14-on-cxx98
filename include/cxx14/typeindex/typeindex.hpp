// 版权与许可 —— 本文件改造自 GCC 6.4 libstdc++ <typeindex>（third_party 只读参考），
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

#ifndef CXX14_TYPEINDEX_TYPEINDEX_HPP
#define CXX14_TYPEINDEX_TYPEINDEX_HPP 1


#include <cxx14/detail/platform/compiler/noexcept_spec.hpp>

#include <typeinfo>
#include <cstddef>

#include <cxx14/container/container.hpp>

namespace cxx14
{

  struct type_index
  {
    type_index(const ::std::type_info& __rhs) CXX14_DETAIL_NOEXCEPT
    : _M_target(&__rhs) { }

    bool
    operator==(const type_index& __rhs) const CXX14_DETAIL_NOEXCEPT
    { return *_M_target == *__rhs._M_target; }

    bool
    operator!=(const type_index& __rhs) const CXX14_DETAIL_NOEXCEPT
    { return *_M_target != *__rhs._M_target; }

    bool
    operator<(const type_index& __rhs) const CXX14_DETAIL_NOEXCEPT
    { return _M_target->before(*__rhs._M_target); }

    bool
    operator<=(const type_index& __rhs) const CXX14_DETAIL_NOEXCEPT
    { return !__rhs._M_target->before(*_M_target); }

    bool
    operator>(const type_index& __rhs) const CXX14_DETAIL_NOEXCEPT
    { return __rhs._M_target->before(*_M_target); }

    bool
    operator>=(const type_index& __rhs) const CXX14_DETAIL_NOEXCEPT
    { return !_M_target->before(*__rhs._M_target); }

    ::std::size_t
    hash_code() const CXX14_DETAIL_NOEXCEPT
    {
      const char* __n = _M_target->name();
      ::std::size_t __len = 0;
      while (__n[__len] != '\0')
        ++__len;
      return ::cxx14::container::_Hash_impl::hash(__n, __len);
    }

    const char*
    name() const CXX14_DETAIL_NOEXCEPT
    { return _M_target->name(); }

  private:
    const ::std::type_info* _M_target;
  };

  template<typename _Tp> struct hash;

  template<>
    struct hash<type_index>
    {
      typedef ::std::size_t result_type;
      typedef type_index  argument_type;

      ::std::size_t
      operator()(const type_index& __ti) const CXX14_DETAIL_NOEXCEPT
      { return __ti.hash_code(); }
    };

}

#endif
