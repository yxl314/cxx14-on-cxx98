#ifndef CXX14_MEMORY_ALLOCATOR_HPP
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
//
#define CXX14_MEMORY_ALLOCATOR_HPP 1

// cxx14/memory/allocator.hpp —— <memory>/<allocator> 公开面：allocator 族
//
// 来源：GCC 6.4 libstdc++ `bits/allocator.h`、`bits/alloc_traits.h`、
// `ext/new_allocator.h`、`bits/uses_allocator.h` 的 C++14 分支，纯 C++98 改造。
// 实体复用容器支撑层 `detail/container/allocator.hpp`（allocator/new_allocator/
// __alloc_rebind/__alloc_traits），本头**不重复定义**这些实体，只用 using
// 转发并补齐公共 <memory> 需要的完整 allocator_traits / uses_allocator。
//
// 转发：实体定义在 cxx14::detail::container，公开面经 using-declaration 暴露
// （绑定同一实体，不是复制，ABI/布局不变）；完整版 `cxx14::allocator_traits`
// 在 detail/memory/allocator_traits.hpp，容器继续用 detail 子集，二者互不替换；
// `cxx14::uses_allocator`/`allocator_arg_t`/`allocator_arg` 来自
// detail/memory/uses_allocator.hpp。
//
// 不提供 C++17 的 allocator address/construct/destroy 成员移除、allocator<void>
// 废弃、scoped_allocator_adaptor；本库按 C++11 形态保留 new_allocator 的
// address/construct/destroy 成员，allocator<T> 通过 `__allocator_base` 继承它们。

#include <cstddef>

#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/variadic/variadic.hpp>
#include <cxx14/container/container.hpp>       // GCC await 改造：allocator/new_allocator
#include <cxx14/detail/memory/allocator_traits.hpp>    // 完整版 allocator_traits
#include <cxx14/detail/memory/uses_allocator.hpp>      // uses_allocator/allocator_arg

namespace cxx14
{

// 规范面（不受包含顺序影响）：cxx14::memory::allocator 等始终可用。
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
} // namespace memory

// 顶层转发：与 cxx14::memory 命名空间是同一批实体（同一类型）；无条件暴露，
// 两种 include 顺序下 cxx14::allocator / allocator_traits 都可用。
using ::cxx14::container::allocator;
using ::cxx14::container::new_allocator;
using ::cxx14::container::__alloc_rebind;
using ::cxx14::container::__alloc_traits;
using ::cxx14::container::__alloc_rebind_traits;
using detail::memory::allocator_traits;
using detail::memory::allocator_arg_t;
using detail::memory::allocator_arg;
using detail::memory::uses_allocator;

} // namespace cxx14

#endif // CXX14_MEMORY_ALLOCATOR_HPP
