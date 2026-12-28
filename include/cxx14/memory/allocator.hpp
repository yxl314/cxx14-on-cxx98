// 版权与许可 —— 本文件改造自 GCC 6.4 libstdc++ bits/{allocator,alloc_traits,uses_allocator}.h、ext/new_allocator.h（third_party 只读参考），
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

#ifndef CXX14_MEMORY_ALLOCATOR_HPP
#define CXX14_MEMORY_ALLOCATOR_HPP 1

#include <cstddef>

#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/variadic/variadic.hpp>
#include <cxx14/container/container.hpp>
#include <cxx14/detail/memory/allocator_traits.hpp>
#include <cxx14/detail/memory/uses_allocator.hpp>

namespace cxx14
{

namespace memory
{
using ::cxx14::container::allocator;
using ::cxx14::container::new_allocator;
using ::cxx14::container::__alloc_rebind;
using ::cxx14::container::__alloc_traits;
using ::cxx14::container::__alloc_rebind_traits;
using detail::memory::allocator_traits;
using detail::memory::allocator_arg_t;
using detail::memory::allocator_arg;
using detail::memory::uses_allocator;
}

using ::cxx14::container::allocator;
using ::cxx14::container::new_allocator;
using ::cxx14::container::__alloc_rebind;
using ::cxx14::container::__alloc_traits;
using ::cxx14::container::__alloc_rebind_traits;
using detail::memory::allocator_traits;
using detail::memory::allocator_arg_t;
using detail::memory::allocator_arg;
using detail::memory::uses_allocator;

}

#endif
